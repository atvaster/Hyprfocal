#include "LuaReader.hpp"

#include <algorithm>
#include <charconv>
#include <format>

extern "C" {
#include <lua.h>
}

namespace Lua {
    CReader::CReader(lua_State* L, std::string_view function) : m_L(L), m_function(function) {
        if (lua_type(L, 1) != LUA_TTABLE) {
            m_errors.emplace_back("expected an options table");
            return;
        }
        lua_pushvalue(L, 1);
        m_scopes.push_back({});
    }

    CReader::~CReader() {
        while (!m_scopes.empty()) {
            m_scopes.pop_back();
            lua_pop(m_L, 1);
        }
    }

    void CReader::fail(std::string_view key, std::string_view message) {
        const auto& path = m_scopes.empty() ? std::string{} : m_scopes.back().path;
        m_errors.push_back(key.empty() ? std::string(message) : std::format("{}{}: {}", path, key, message));
    }

    bool CReader::push(std::string_view key, int type, std::string_view expected) {
        if (m_scopes.empty())
            return false;

        m_scopes.back().known.emplace_back(key);
        lua_pushlstring(m_L, key.data(), key.size());
        lua_rawget(m_L, -2);

        const int actual = lua_type(m_L, -1);
        if (actual == LUA_TNIL) {
            lua_pop(m_L, 1);
            return false;
        }
        if (type != LUA_TNONE && actual != type) {
            fail(key, std::format("expected {}, got {}", expected, lua_typename(m_L, actual)));
            lua_pop(m_L, 1);
            return false;
        }
        return true;
    }

    void CReader::number(std::string_view key, double& out, double min, double max) {
        if (!push(key, LUA_TNUMBER, "a number"))
            return;
        const double value = lua_tonumber(m_L, -1);
        lua_pop(m_L, 1);

        if (value < min || value > max)
            fail(key, std::format("must be between {} and {}, got {}", min, max, value));
        else
            out = value;
    }

    void CReader::number(std::string_view key, float& out, float min, float max) {
        double value = out;
        number(key, value, min, max);
        out = static_cast<float>(value);
    }

    void CReader::boolean(std::string_view key, bool& out) {
        if (!push(key, LUA_TBOOLEAN, "a boolean"))
            return;
        out = lua_toboolean(m_L, -1);
        lua_pop(m_L, 1);
    }

    bool CReader::string(std::string_view key, std::string& out) {
        if (!push(key, LUA_TSTRING, "a string"))
            return false;
        size_t len = 0;
        const char* data = lua_tolstring(m_L, -1, &len);
        out.assign(data, len);
        lua_pop(m_L, 1);
        return true;
    }

    void CReader::table(std::string_view key, const std::function<void()>& read) {
        if (!push(key, LUA_TTABLE, "a table"))
            return;
        m_scopes.push_back({std::format("{}{}.", m_scopes.back().path, key), {}});
        read();
        reportUnknownKeys();
        m_scopes.pop_back();
        lua_pop(m_L, 1);
    }

    void CReader::color(std::string_view key, CHyprColor& out) {
        std::optional<CHyprColor> color;
        this->color(key, color);
        if (color)
            out = *color;
    }

    void CReader::color(std::string_view key, std::optional<CHyprColor>& out) {
        double r = -1, g = -1, b = -1, a = 1;
        bool present = false;
        table(key, [&] {
            present = true;
            number("r", r, 0, 1);
            number("g", g, 0, 1);
            number("b", b, 0, 1);
            number("a", a, 0, 1);
        });
        if (!present)
            return;
        if (r < 0 || g < 0 || b < 0)
            fail(key, "needs r, g and b (0..1); a is optional");
        else
            out = CHyprColor(r, g, b, a);
    }

    void CReader::length(std::string_view key, SLength& out) {
        if (!push(key, LUA_TNONE, ""))
            return;

        if (lua_type(m_L, -1) == LUA_TNUMBER)
            out = {lua_tonumber(m_L, -1), false};
        else if (lua_type(m_L, -1) == LUA_TSTRING) {
            size_t len = 0;
            const char* data = lua_tolstring(m_L, -1, &len);
            std::string_view text(data, len);
            double value = 0;
            const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (ec == std::errc{} && std::string_view(end, text.data() + text.size()) == "%")
                out = {value, true};
            else
                fail(key, std::format("expected pixels or a percentage like \"50%\", got \"{}\"", text));
        } else
            fail(key, "expected pixels or a percentage like \"50%\"");

        lua_pop(m_L, 1);
    }

    void CReader::length2(std::string_view key, SLength2& out) {
        table(key, [&] {
            length("x", out.x);
            length("y", out.y);
        });
    }

    void CReader::reportUnknownKeys() {
        const auto& known = m_scopes.back().known;
        lua_pushnil(m_L);
        while (lua_next(m_L, -2)) {
            lua_pop(m_L, 1);
            if (lua_type(m_L, -1) != LUA_TSTRING) {
                fail("", "option names must be strings");
                continue;
            }
            size_t len = 0;
            const char* data = lua_tolstring(m_L, -1, &len);
            const std::string_view name(data, len);
            if (std::ranges::find(known, name) == known.end())
                fail(name, "unknown option");
        }
    }

    std::optional<std::string> CReader::finish() {
        if (m_scopes.size() == 1) {
            reportUnknownKeys();
            m_scopes.pop_back();
            lua_pop(m_L, 1);
        }
        if (m_errors.empty())
            return std::nullopt;

        std::string message = m_function + ": ";
        for (size_t i = 0; i < m_errors.size(); ++i)
            message += (i ? "; " : "") + m_errors[i];
        return message;
    }

    bool pushError(lua_State* L, std::optional<std::string> (*apply)(lua_State*)) {
        const auto error = apply(L);
        if (!error)
            return false;
        lua_pushlstring(L, error->data(), error->size());
        return true;
    }

    int raise(lua_State* L) {
        return lua_error(L);
    }
}
