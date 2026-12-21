#pragma once

#include <functional>
#include <optional>
#include <unordered_set>
#include <vector>

#include <hyprland/src/desktop/state/FocusState.hpp>

#include "DecorationSlot.hpp"
#include "FocusBorder.hpp"
#include "FrameTimer.hpp"

class CIndicator;

enum class eFocusEffect : uint8_t {
    NONE,
    FLASH,
    SHRINK,
    SLIDE,
    BORDER,
};

struct SFocusEffectsConfig {
    eFocusEffect keyboard = eFocusEffect::NONE;
    eFocusEffect mouse = eFocusEffect::NONE;
    eFocusEffect group = eFocusEffect::NONE;
    bool floating = true;
    bool monitorChangeOnly = false;

    float flashOpacity = 0.8f;
    float shrinkScale = 0.95f;
    float slideDistance = 20.f;

    struct {
        float size = 1.f;
        float opacity = 0.6f;
        double duration = 450;
        eBorderSide side = eBorderSide::OUTSIDE;
        std::optional<CHyprColor> color;
    } border;
};

class CFocusEffects {
public:
    explicit CFocusEffects(const CIndicator& indicator);
    ~CFocusEffects();

    CFocusEffects(const CFocusEffects&) = delete;
    CFocusEffects& operator=(const CFocusEffects&) = delete;

    void setConfig(const SFocusEffectsConfig& config);
    void onFocus(PHLWINDOW window, Desktop::eFocusReason reason);
    void onReturn(PHLWINDOW window);

private:
    struct SActive {
        PHLWINDOWREF window;
        std::function<void()> restore;
    };

    eFocusEffect effectFor(Desktop::eFocusReason reason) const;
    void play(PHLWINDOW window, eFocusEffect effect);
    void flash(PHLWINDOW window);
    void animateGeometry(PHLWINDOW window, std::function<CBox(const CBox&)> target);
    void border(PHLWINDOW window);
    void onBorderTimer();

    bool isActive(const PHLWINDOWREF& window) const;
    void finish(PHLWINDOWREF window);
    void later(std::function<void()> fn);

    const CIndicator& m_indicator;
    SFocusEffectsConfig m_config;
    PHLWINDOWREF m_lastFocus;
    std::vector<SActive> m_active;
    std::unordered_set<uint64_t> m_pendingLater;
    CDecorationSlot<CFocusBorderDecoration> m_border;
    CFrameTimer m_borderTimer;
};
