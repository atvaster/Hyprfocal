#include "FocusEffects.hpp"

#include <hyprland/src/config/shared/animation/AnimationTree.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/helpers/AnimatedVariable.hpp>
#include <hyprland/src/layout/LayoutManager.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>
#include <hyprland/src/managers/fullscreen/FullscreenController.hpp>

#include "Indicator.hpp"

using AnimVarRef = WP<Hyprutils::Animation::CBaseAnimatedVariable>;

namespace {
    auto curveIn() {
        return Config::animationTree()->getAnimationPropertyConfig("windowsIn");
    }

    auto curveOut() {
        return Config::animationTree()->getAnimationPropertyConfig("windowsOut");
    }

    auto& activeAlpha(const PHLWINDOWREF& window) {
        return window->alpha()[Desktop::View::WINDOW_ALPHA_ACTIVE];
    }

    void restoreGeometry(const PHLWINDOWREF& window, const CBox& original) {
        if (window->isFloating() || Fullscreen::controller()->isFullscreen(window.lock())) {
            *window->positionAnimation() = original.pos();
            *window->sizeAnimation() = original.size();
        } else
            window->layoutTarget()->recalc();
    }
}

CFocusEffects::CFocusEffects(const CIndicator& indicator) : m_indicator(indicator), m_borderTimer([this] { onBorderTimer(); }) {}

CFocusEffects::~CFocusEffects() {
    for (const auto seq : m_pendingLater)
        g_pEventLoopManager->removeDoLater(seq);

    for (auto& active : std::exchange(m_active, {}))
        active.restore();
}

void CFocusEffects::setConfig(const SFocusEffectsConfig& config) {
    m_config = config;
}

eFocusEffect CFocusEffects::effectFor(Desktop::eFocusReason reason) const {
    if (reason == Desktop::FOCUS_REASON_GROUP_CURRENT_WINDOW_CHANGE)
        return m_config.group;
    if (reason == Desktop::FOCUS_REASON_FFM || (reason & Desktop::FOCUS_REASON_CLICK))
        return m_config.mouse;
    return m_config.keyboard;
}

void CFocusEffects::onFocus(PHLWINDOW window, Desktop::eFocusReason reason) {
    if (!window || m_lastFocus == window)
        return;
    std::erase_if(m_active, [](const SActive& a) { return !a.window; });

    const bool sameMonitor = m_lastFocus && m_lastFocus->m_monitor == window->m_monitor;
    m_lastFocus = window;

    if (m_config.monitorChangeOnly && sameMonitor)
        return;
    play(window, effectFor(reason));
}

// Keyboard focus came back from a layer; skipped if another window took focus meanwhile.
void CFocusEffects::onReturn(PHLWINDOW window) {
    const PHLWINDOWREF ref{window};
    later([this, ref] {
        if (ref && ref == m_lastFocus && validMapped(ref.lock()))
            play(ref.lock(), m_config.keyboard);
    });
}

void CFocusEffects::play(PHLWINDOW window, eFocusEffect effect) {
    if (!m_config.floating && window->isFloating())
        return;

    switch (effect) {
    case eFocusEffect::NONE: break;
    case eFocusEffect::FLASH: flash(window); break;
    case eFocusEffect::SHRINK: {
        const float scale = m_config.shrinkScale;
        animateGeometry(window, [scale](const CBox& box) { return box.copy().scaleFromCenter(scale); });
        break;
    }
    case eFocusEffect::SLIDE: {
        const float distance = m_config.slideDistance;
        animateGeometry(window, [distance](const CBox& box) { return box.copy().translate({0.0, -distance}); });
        break;
    }
    case eFocusEffect::BORDER: border(window); break;
    }
}

void CFocusEffects::flash(PHLWINDOW window) {
    const PHLWINDOWREF ref{window};
    if (isActive(ref) || m_config.flashOpacity >= 1.f)
        return;

    auto& alpha = activeAlpha(ref);
    const float original = alpha->goal();
    auto restore = [ref, original] {
        if (!ref)
            return;
        auto& a = activeAlpha(ref);
        a->setCallbackOnEnd(nullptr);
        a->setConfig(curveOut());
        *a = original;
    };
    m_active.push_back({ref, std::move(restore)});

    alpha->setConfig(curveIn());
    *alpha = original * m_config.flashOpacity;
    alpha->setCallbackOnEnd([this, ref](AnimVarRef) { finish(ref); });
}

// Wait a tick so the layout has placed the window.
void CFocusEffects::animateGeometry(PHLWINDOW window, std::function<CBox(const CBox&)> target) {
    const PHLWINDOWREF ref{window};
    if (isActive(ref))
        return;

    later([this, ref, target = std::move(target)] {
        if (!ref || !validMapped(ref.lock()) || isActive(ref))
            return;

        const CBox original = {ref->positionAnimation()->goal(), ref->sizeAnimation()->goal()};
        const CBox goal = target(original);
        if (goal == original)
            return;

        auto restore = [ref, original] {
            if (!ref)
                return;
            ref->positionAnimation()->setCallbackOnEnd(nullptr);
            ref->positionAnimation()->setConfig(curveOut());
            ref->sizeAnimation()->setConfig(curveOut());
            restoreGeometry(ref, original);
        };
        m_active.push_back({ref, std::move(restore)});

        ref->positionAnimation()->setConfig(curveIn());
        ref->sizeAnimation()->setConfig(curveIn());
        *ref->positionAnimation() = goal.pos();
        *ref->sizeAnimation() = goal.size();
        ref->positionAnimation()->setCallbackOnEnd([this, ref](AnimVarRef) { finish(ref); });
    });
}

void CFocusEffects::border(PHLWINDOW window) {
    const auto& cfg = m_config.border;
    CHyprColor color = cfg.color.value_or(m_indicator.config().color);
    color.a *= cfg.opacity;

    if (m_border.attach(window, SFocusBorderStyle{color, cfg.size, cfg.duration, cfg.side}))
        m_borderTimer.fireNextFrame();
}

void CFocusEffects::onBorderTimer() {
    const auto deco = m_border.get();
    if (!deco)
        return;
    if (deco->finished()) {
        m_border.detach();
        return;
    }
    deco->damageEntire();
    m_borderTimer.fireNextFrame();
}

bool CFocusEffects::isActive(const PHLWINDOWREF& window) const {
    return std::ranges::any_of(m_active, [&](const SActive& a) { return a.window == window; });
}

// By value: restore() can destroy the callback that holds the caller's copy.
void CFocusEffects::finish(PHLWINDOWREF window) {
    const auto it = std::ranges::find_if(m_active, [&](const SActive& a) { return a.window == window; });
    if (it == m_active.end())
        return;
    const auto restore = std::move(it->restore);
    m_active.erase(it);
    restore();
}

void CFocusEffects::later(std::function<void()> fn) {
    auto seq = std::make_shared<uint64_t>(0);
    *seq = g_pEventLoopManager->doLater([this, seq, fn = std::move(fn)] {
        m_pendingLater.erase(*seq);
        fn();
    });
    m_pendingLater.insert(*seq);
}
