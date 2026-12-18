#include "FocusBorder.hpp"

#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/window/WindowPresentation.hpp>
#include <hyprland/src/render/Context.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/pass/BorderPassElement.hpp>

#include "Geometry.hpp"

static constexpr float IN_SHARE = 0.2f;
static constexpr float OUT_SHARE = 0.6f;

CFocusBorderDecoration::CFocusBorderDecoration(PHLWINDOW window, const SFocusBorderStyle& style) : IHyprWindowDecoration(window), m_window(window), m_style(style) {}

float CFocusBorderDecoration::strength() const {
    const double elapsed = Timing::msSince(m_start);
    const double d = m_style.duration;
    const float in = Timing::smoothstep(Timing::phase(elapsed, 0, d * IN_SHARE));
    const float out = Timing::smootherstep(1.f - Timing::phase(elapsed, d * (1 - OUT_SHARE), d * OUT_SHARE));
    return std::min(in, out);
}

bool CFocusBorderDecoration::finished() const {
    return Timing::msSince(m_start) >= m_style.duration;
}

CBox CFocusBorderDecoration::edgeBox() const {
    const auto window = m_window.lock();
    if (!window)
        return {};
    CBox box = Geometry::windowBox(window);
    if (m_style.side == eBorderSide::OUTSIDE)
        box.expand(window->presentation().borderSize());
    return box;
}

void CFocusBorderDecoration::draw(Render::CRenderContext& ctx, PHLMONITOR monitor, float const&, const Render::SWindowRenderPresentation&) {
    const auto window = m_window.lock();
    if (!window || !validMapped(window))
        return;
    const float s = strength();
    if (s <= 0.f)
        return;

    const bool inside = m_style.side == eBorderSide::INSIDE;
    const int thickness = std::max(1, (int)std::round(m_style.size * s * monitor->m_scale));
    const float rounding = window->presentation().rounding();
    const int edgeRound = rounding > 0 ? (int)std::round((rounding + (inside ? 0 : window->presentation().borderSize())) * monitor->m_scale) : 0;

    // The pass element draws outward from the box, so move it in for an inside border.
    CBox box = Geometry::toMonitor(edgeBox(), monitor);
    if (inside)
        box.expand(-thickness);
    if (box.width < 1 || box.height < 1)
        return;

    CHyprColor color = m_style.color;
    color.a *= s;

    CBorderPassElement::SBorderData data;
    data.box = box;
    data.grad1 = Config::CGradientValueData(color);
    data.borderSize = thickness;
    data.round = inside ? std::max(0, edgeRound - thickness) : edgeRound;
    data.outerRound = inside || edgeRound == 0 ? edgeRound : edgeRound + thickness;
    data.roundingPower = window->presentation().roundingPower();
    data.window = m_window;
    Render::IHyprRenderer::currentPass(ctx).add(makeUnique<CBorderPassElement>(data));
}

void CFocusBorderDecoration::damageEntire() {
    const double reach = m_style.side == eBorderSide::OUTSIDE ? m_style.size : 0;
    g_pHyprRenderer->damageBox(edgeBox().expand(reach + 2));
}

SDecorationPositioningInfo CFocusBorderDecoration::getPositioningInfo() {
    SDecorationPositioningInfo info;
    info.policy = DECORATION_POSITION_ABSOLUTE;
    info.priority = 9000;
    return info;
}

eDecorationType CFocusBorderDecoration::getDecorationType() {
    return DECORATION_CUSTOM;
}

eDecorationLayer CFocusBorderDecoration::getDecorationLayer() {
    return DECORATION_LAYER_OVER;
}

void CFocusBorderDecoration::updateWindow(PHLWINDOW) {
    damageEntire();
}

uint64_t CFocusBorderDecoration::getDecorationFlags() {
    return DECORATION_PART_OF_MAIN_WINDOW;
}

std::string CFocusBorderDecoration::getDisplayName() {
    return "Hyprfocal focus border";
}
