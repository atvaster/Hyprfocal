#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/View.hpp>
#include <hyprland/src/desktop/view/WLSurface.hpp>
#include <hyprland/src/event/EventBus.hpp>

#include "FocusEffects.hpp"
#include "Indicator.hpp"
#include "LuaReader.hpp"
#include "Options.hpp"
#include "Plugin.hpp"
#include "RealPointer.hpp"

namespace {
    // Members are destroyed in reverse order, so listeners go first.
    struct SPlugin {
        CIndicator indicator;
        CFocusEffects effects{indicator};
        // Reveal only on real pointer motion: the bus mouse-move event also
        // fires for Hyprland's synthetic moves after focus changes.
        CRealPointerInput pointers{[this](CRealPointerInput::eKind kind, const Vector2D&) {
            if (kind == CRealPointerInput::eKind::MOTION || kind == CRealPointerInput::eKind::ABSOLUTE)
                indicator.onMouseMove();
        }};
        bool layerFocus = false;
        std::vector<CHyprSignalListener> listeners;
    };

    UP<SPlugin> g_plugin;

    bool isLayer(const SP<CWLSurfaceResource>& surface) {
        const auto s = surface ? Desktop::View::CWLSurface::fromResource(surface) : nullptr;
        return s && s->view() && s->view()->type() == Desktop::View::VIEW_TYPE_LAYER_SURFACE;
    }

    void onKeyboardFocus(SP<CWLSurfaceResource> surface) {
        const bool layer = isLayer(surface);
        const bool wasLayer = g_plugin->layerFocus;
        g_plugin->layerFocus = layer;
        g_plugin->indicator.onLayerFocus(layer);
        if (wasLayer && !layer)
            g_plugin->effects.onReturn(Desktop::focusState()->window());
    }

    std::optional<std::string> setIndicator(lua_State* L) {
        SIndicatorConfig cfg;
        auto error = Options::readIndicator(L, cfg);
        if (!error)
            g_plugin->indicator.setConfig(cfg);
        return error;
    }

    std::optional<std::string> setFocusEffect(lua_State* L) {
        SFocusEffectsConfig cfg;
        auto error = Options::readFocusEffects(L, cfg);
        if (!error)
            g_plugin->effects.setConfig(cfg);
        return error;
    }

    constexpr std::pair<const char*, PLUGIN_LUA_FN> LUA_FUNCTIONS[] = {
        {"indicator", Lua::entry<setIndicator>},
        {"focus_effect", Lua::entry<setFocusEffect>},
    };

    void notify(const std::string& message, const CHyprColor& color) {
        HyprlandAPI::addNotification(PHANDLE, "[hyprfocal] " + message, color, 5000);
    }
}

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    if (std::string(__hyprland_api_get_hash()).find(GIT_COMMIT_HASH) != 0) {
        notify("version mismatch: built against different Hyprland headers", {1.0, 0.2, 0.2, 1.0});
        throw std::runtime_error("[hyprfocal] version mismatch");
    }

    g_plugin = makeUnique<SPlugin>();

    auto& events = Event::bus()->m_events;
    g_plugin->listeners.push_back(events.window.active.listen([](PHLWINDOW window, Desktop::eFocusReason reason) {
        g_plugin->indicator.onFocus(window);
        g_plugin->effects.onFocus(window, reason);
    }));
    g_plugin->listeners.push_back(events.input.mouse.move.listen([](Vector2D, Event::SCallbackInfo&) { g_plugin->pointers.rescan(); }));
    g_plugin->listeners.push_back(events.input.keyboard.focus.listen(onKeyboardFocus));
    g_plugin->listeners.push_back(events.config.reloaded.listen([] { g_plugin->indicator.reattach(); }));

    for (const auto& [name, fn] : LUA_FUNCTIONS) {
        if (!HyprlandAPI::addLuaFunction(PHANDLE, "hyprfocal", name, fn))
            notify(std::string("could not register hl.plugin.hyprfocal.") + name, {1.0, 0.6, 0.0, 1.0});
    }

    return {"hyprfocal", "Focus indicator and focus-change effects", "atvaster", "1.0.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    for (const auto& [name, _] : LUA_FUNCTIONS)
        HyprlandAPI::removeLuaFunction(PHANDLE, "hyprfocal", name);
    g_plugin.reset();
}
