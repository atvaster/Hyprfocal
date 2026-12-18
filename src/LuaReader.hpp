#pragma once

#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <hyprland/src/helpers/Color.hpp>

#include "Length.hpp"

struct lua_State;

namespace Lua {
    // Lua errors longjmp past C++ destructors, so errors are collected here and raised by entry() once nothing is left on the stack.
    class CReader {
    public:
        CReader(lua_State* L, std::string_view function);
        ~CReader();

        CReader(const CReader&) = delete;
        CReader& operator=(const CReader&) = delete;

        void number(std::string_view key, double& out, double min, double max);
        void number(std::string_view key, float& out, float min, float max);
        void boolean(std::string_view key, bool& out);
        void color(std::string_view key, CHyprColor& out);
        void color(std::string_view key, std::optional<CHyprColor>& out);
        void length2(std::string_view key, SLength2& out);
        void table(std::string_view key, const std::function<void()>& read);

        template <typename T>
        void choice(std::string_view key, T& out, std::initializer_list<std::pair<std::string_view, std::type_identity_t<T>>> options) {
            std::string value;
            if (!string(key, value))
                return;
            for (const auto& [name, option] : options) {
                if (name == value) {
                    out = option;
                    return;
                }
            }
            std::string names;
            for (const auto& [name, _] : options)
                names += (names.empty() ? "\"" : ", \"") + std::string(name) + "\"";
            fail(key, "must be one of " + names + ", got \"" + value + "\"");
        }

        std::optional<std::string> finish();

    private:
        struct SScope {
            std::string path;
            std::vector<std::string> known;
        };

        bool push(std::string_view key, int type, std::string_view expected);
        bool string(std::string_view key, std::string& out);
        void length(std::string_view key, SLength& out);
        void reportUnknownKeys();
        void fail(std::string_view key, std::string_view message);

        lua_State* m_L;
        std::string m_function;
        std::vector<SScope> m_scopes;
        std::vector<std::string> m_errors;
    };

    template <std::optional<std::string> (*Apply)(lua_State*)>
    int entry(lua_State* L);

    bool pushError(lua_State* L, std::optional<std::string> (*apply)(lua_State*));
    int raise(lua_State* L);

    template <std::optional<std::string> (*Apply)(lua_State*)>
    int entry(lua_State* L) {
        if (!pushError(L, Apply))
            return 0;
        return raise(L);
    }
}
