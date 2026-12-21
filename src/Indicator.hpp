#pragma once

#include <hyprland/src/desktop/rule/windowRule/WindowRuleEffectContainer.hpp>
#include <hyprland/src/render/decorations/IHyprWindowDecoration.hpp>

#include "DecorationSlot.hpp"
#include "FrameTimer.hpp"
#include "Length.hpp"
#include "Timing.hpp"

enum class eHideStyle : uint8_t {
    FADE,
    SLIDE,
};

struct SIndicatorConfig {
    bool enabled = false;
    SLength2 size = {{20}, {20}};
    SLength2 offset = {};
    Vector2D anchor = {0, 0};
    CHyprColor color = {0.07, 1.0, 0.2, 0.55};
    float rounding = 2.f;

    struct {
        double delay = 0;
        double duration = 300;
        eHideStyle style = eHideStyle::FADE;
        bool revealOnMouse = false;
    } hide;
};

class CIndicator;

class CIndicatorDecoration : public IHyprWindowDecoration {
public:
    CIndicatorDecoration(PHLWINDOW window, const CIndicator& indicator);

    SDecorationPositioningInfo getPositioningInfo() override;
    void onPositioningReply(const SDecorationPositioningReply&) override {}
    void draw(Render::CRenderContext& ctx, PHLMONITOR monitor, float const& a, const Render::SWindowRenderPresentation& presentation) override;
    eDecorationType getDecorationType() override;
    eDecorationLayer getDecorationLayer() override;
    void updateWindow(PHLWINDOW) override;
    void damageEntire() override;
    uint64_t getDecorationFlags() override;
    std::string getDisplayName() override;

private:
    PHLWINDOWREF m_window;
    const CIndicator& m_indicator;
};

class CIndicator {
public:
    CIndicator();
    ~CIndicator();

    CIndicator(const CIndicator&) = delete;
    CIndicator& operator=(const CIndicator&) = delete;

    const SIndicatorConfig& config() const;
    void setConfig(const SIndicatorConfig& config);

    void onFocus(PHLWINDOW window);
    void onMouseMove();
    void onLayerFocus(bool focused);
    void reattach();

    float hideProgress() const;
    CBox boxOn(const PHLWINDOW& window) const;
    Vector2D slideDirection() const;

private:
    bool disabledByRule(const PHLWINDOW& window) const;
    void restartHideTimer();
    void onTimer();
    void damage();

    SIndicatorConfig m_config;
    Desktop::Rule::CWindowRuleEffectContainer::storageType m_ruleEffect;
    Timing::Clock::time_point m_shownAt = Timing::Clock::now();
    std::optional<Timing::Clock::time_point> m_handedOffAt;
    CDecorationSlot<CIndicatorDecoration> m_slot;
    CFrameTimer m_timer;
};
