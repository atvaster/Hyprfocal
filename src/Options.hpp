#pragma once

#include <optional>
#include <string>

#include "FocusEffects.hpp"
#include "Indicator.hpp"

struct lua_State;

namespace Options {
    std::optional<std::string> readIndicator(lua_State* L, SIndicatorConfig& out);
    std::optional<std::string> readFocusEffects(lua_State* L, SFocusEffectsConfig& out);
}
