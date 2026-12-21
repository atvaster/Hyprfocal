#include "Indicator.hpp"

#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/render/Context.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/pass/RectPassElement.hpp>

#include "Geometry.hpp"

CIndicatorDecoration::CIndicatorDecoration(PHLWINDOW window, const CIndicator& indicator) : IHyprWindowDecoration(window), m_window(window), m_indicator(indicator) {}

void CIndicatorDecoration::draw(Render::CRenderContext& ctx, PHLMONITOR monitor, float const&, const Render::SWindowRenderPresentation&) {
    const auto window = m_window.lock();
    if (!window || !validMapped(window) || !window->m_ruleApplicator->decorate().valueOrDefault())
        return;
    if (window->sizeAnimation()->isBeingAnimated() || window->positionAnimation()->isBeingAnimated())
        return;

    const float hidden = m_indicator.hideProgress();
    if (hidden >= 1.f)
        return;

    const auto& cfg = m_indicator.config();
    CBox box = m_indicator.boxOn(window);
    CBox clip = box;
    float alpha = 1.f - hidden;

    const Vector2D dir = m_indicator.slideDirection();
    if (cfg.hide.style == eHideStyle::SLIDE && dir != Vector2D{}) {
        const float t = Timing::smoothstep(hidden);
        box.translate({dir.x * box.width * t, dir.y * box.height * t});
        clip = Geometry::windowBox(window);
        alpha = 1.f;
    }

    box = Geometry::toMonitor(box, monitor);
    clip = Geometry::toMonitor(clip, monitor);
    if (box.width < 1 || box.height < 1)
        return;

    CRectPassElement::SRectData rect;
    rect.color = cfg.color;
    rect.color.a *= alpha;
    rect.box = box;
    rect.clipBox = clip;
    rect.round = std::min(box.width, box.height);
    rect.roundingPower = cfg.rounding;
    Render::IHyprRenderer::currentPass(ctx).add(makeUnique<CRectPassElement>(rect));
}

void CIndicatorDecoration::damageEntire() {
    const auto window = m_window.lock();
    if (!window)
        return;
    const CBox box = m_indicator.boxOn(window);
    const Vector2D dir = m_indicator.slideDirection();
    g_pHyprRenderer->damageBox(box);
    g_pHyprRenderer->damageBox(box.copy().translate({dir.x * box.width, dir.y * box.height}));
}

SDecorationPositioningInfo CIndicatorDecoration::getPositioningInfo() {
    SDecorationPositioningInfo info;
    info.policy = DECORATION_POSITION_ABSOLUTE;
    info.edges = DECORATION_EDGE_BOTTOM;
    info.priority = 10000;
    return info;
}

eDecorationType CIndicatorDecoration::getDecorationType() {
    return DECORATION_CUSTOM;
}

eDecorationLayer CIndicatorDecoration::getDecorationLayer() {
    return DECORATION_LAYER_OVER;
}

void CIndicatorDecoration::updateWindow(PHLWINDOW) {
    damageEntire();
}

uint64_t CIndicatorDecoration::getDecorationFlags() {
    return DECORATION_PART_OF_MAIN_WINDOW;
}

std::string CIndicatorDecoration::getDisplayName() {
    return "Hyprfocal indicator";
}

CIndicator::CIndicator() : m_ruleEffect(Desktop::Rule::windowEffects()->registerEffect("plugin:hyprfocal:enabled")), m_timer([this] { onTimer(); }) {
    reattach();
}

CIndicator::~CIndicator() {
    m_slot.detach();
    Desktop::Rule::windowEffects()->unregisterEffect(m_ruleEffect);
}

const SIndicatorConfig& CIndicator::config() const {
    return m_config;
}

void CIndicator::setConfig(const SIndicatorConfig& config) {
    m_slot.detach();
    m_config = config;
    reattach();
}

void CIndicator::reattach() {
    onFocus(Desktop::focusState()->window());
}

void CIndicator::onFocus(PHLWINDOW window) {
    m_slot.detach();
    if (!window || !m_config.enabled || disabledByRule(window)) {
        m_timer.stop();
        return;
    }
    restartHideTimer();
    m_slot.attach(window, *this);
}

void CIndicator::onMouseMove() {
    if (!m_config.hide.revealOnMouse || m_config.hide.delay <= 0 || m_handedOffAt)
        return;
    const bool wasHiding = hideProgress() > 0.f;
    restartHideTimer();
    if (wasHiding)
        damage();
}

// A layer (launcher, picker) holding the keyboard hides the indicator like a lost focus.
void CIndicator::onLayerFocus(bool focused) {
    if (focused == m_handedOffAt.has_value())
        return;
    if (focused) {
        m_handedOffAt = Timing::Clock::now();
        m_timer.fireNextFrame();
    } else {
        m_handedOffAt.reset();
        restartHideTimer();
        damage();
    }
}

float CIndicator::hideProgress() const {
    if (m_handedOffAt)
        return Timing::phase(Timing::msSince(*m_handedOffAt), 0, m_config.hide.duration);
    if (m_config.hide.delay <= 0)
        return 0.f;
    return Timing::phase(Timing::msSince(m_shownAt), m_config.hide.delay, m_config.hide.duration);
}

CBox CIndicator::boxOn(const PHLWINDOW& window) const {
    const CBox win = Geometry::windowBox(window);
    const double width = m_config.size.x.resolve(win.width);
    const double height = std::min(m_config.size.y.resolve(win.height), win.height);
    return {
        win.x + m_config.anchor.x * (win.width - width) + m_config.offset.x.resolve(win.width),
        win.y + m_config.anchor.y * (win.height - height) + m_config.offset.y.resolve(win.height),
        width,
        height,
    };
}

Vector2D CIndicator::slideDirection() const {
    const auto& a = m_config.anchor;
    if (a.x != 0.5)
        return {a.x < 0.5 ? -1.0 : 1.0, 0.0};
    if (a.y != 0.5)
        return {0.0, a.y < 0.5 ? -1.0 : 1.0};
    return {};
}

bool CIndicator::disabledByRule(const PHLWINDOW& window) const {
    const auto& props = window->m_ruleApplicator->m_otherProps.props;
    const auto it = props.find(m_ruleEffect);
    return it != props.end() && it->second && it->second->effect == "0";
}

void CIndicator::restartHideTimer() {
    m_shownAt = Timing::Clock::now();
    if (m_config.hide.delay > 0)
        m_timer.fireIn(m_config.hide.delay);
    else
        m_timer.stop();
}

void CIndicator::onTimer() {
    damage();
    if (hideProgress() < 1.f)
        m_timer.fireNextFrame();
}

void CIndicator::damage() {
    if (const auto deco = m_slot.get())
        deco->damageEntire();
}
