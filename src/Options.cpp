#include "Options.hpp"

#include "LuaReader.hpp"

extern "C" {
#include <lua.h>
}

std::optional<std::string> Options::readIndicator(lua_State* L, SIndicatorConfig& out) {
    SIndicatorConfig cfg;
    if (lua_isboolean(L, 1) && !lua_toboolean(L, 1)) {
        out = cfg;
        return std::nullopt;
    }

    cfg.enabled = true;
    Lua::CReader r(L, "hyprfocal.indicator");

    r.length2("size", cfg.size);
    r.length2("offset", cfg.offset);
    r.choice("anchor", cfg.anchor,
             {
                 {"top-left", {0.0, 0.0}},
                 {"top", {0.5, 0.0}},
                 {"top-right", {1.0, 0.0}},
                 {"left", {0.0, 0.5}},
                 {"center", {0.5, 0.5}},
                 {"right", {1.0, 0.5}},
                 {"bottom-left", {0.0, 1.0}},
                 {"bottom", {0.5, 1.0}},
                 {"bottom-right", {1.0, 1.0}},
             });
    r.color("color", cfg.color);
    r.number("rounding", cfg.rounding, 1, 10);
    r.table("hide", [&] {
        r.number("delay", cfg.hide.delay, 0, 3'600'000);
        r.number("duration", cfg.hide.duration, 0, 60'000);
        r.choice("style", cfg.hide.style, {{"fade", eHideStyle::FADE}, {"slide", eHideStyle::SLIDE}});
        r.boolean("reveal_on_mouse", cfg.hide.revealOnMouse);
    });

    auto error = r.finish();
    if (!error)
        out = cfg;
    return error;
}

std::optional<std::string> Options::readFocusEffects(lua_State* L, SFocusEffectsConfig& out) {
    SFocusEffectsConfig cfg;
    Lua::CReader r(L, "hyprfocal.focus_effect");

    const auto effect = [&](std::string_view key, eFocusEffect& dst) {
        r.choice(key, dst,
                 {
                     {"none", eFocusEffect::NONE},
                     {"flash", eFocusEffect::FLASH},
                     {"shrink", eFocusEffect::SHRINK},
                     {"slide", eFocusEffect::SLIDE},
                     {"border", eFocusEffect::BORDER},
                 });
    };
    effect("keyboard", cfg.keyboard);
    effect("mouse", cfg.mouse);
    effect("group", cfg.group);
    r.boolean("floating", cfg.floating);
    r.boolean("monitor_change_only", cfg.monitorChangeOnly);

    r.table("flash", [&] { r.number("opacity", cfg.flashOpacity, 0, 1); });
    r.table("shrink", [&] { r.number("scale", cfg.shrinkScale, 0.5f, 1); });
    r.table("slide", [&] { r.number("distance", cfg.slideDistance, 0, 150); });
    r.table("border", [&] {
        r.number("size", cfg.border.size, 1, 50);
        r.number("opacity", cfg.border.opacity, 0, 1);
        r.number("duration", cfg.border.duration, 0, 10'000);
        r.choice("side", cfg.border.side, {{"outside", eBorderSide::OUTSIDE}, {"inside", eBorderSide::INSIDE}});
        r.color("color", cfg.border.color);
    });

    auto error = r.finish();
    if (!error)
        out = cfg;
    return error;
}
