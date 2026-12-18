#pragma once

#include <hyprland/src/render/decorations/IHyprWindowDecoration.hpp>

#include "Timing.hpp"

enum class eBorderSide : uint8_t {
    OUTSIDE,
    INSIDE,
};

struct SFocusBorderStyle {
    CHyprColor color;
    float size;
    double duration;
    eBorderSide side;
};

class CFocusBorderDecoration : public IHyprWindowDecoration {
public:
    CFocusBorderDecoration(PHLWINDOW window, const SFocusBorderStyle& style);

    SDecorationPositioningInfo getPositioningInfo() override;
    void onPositioningReply(const SDecorationPositioningReply&) override {}
    void draw(Render::CRenderContext& ctx, PHLMONITOR monitor, float const& a, const Render::SWindowRenderPresentation& presentation) override;
    eDecorationType getDecorationType() override;
    eDecorationLayer getDecorationLayer() override;
    void updateWindow(PHLWINDOW) override;
    void damageEntire() override;
    uint64_t getDecorationFlags() override;
    std::string getDisplayName() override;

    bool finished() const;

private:
    float strength() const;
    CBox edgeBox() const;

    PHLWINDOWREF m_window;
    SFocusBorderStyle m_style;
    Timing::Clock::time_point m_start = Timing::Clock::now();
};
