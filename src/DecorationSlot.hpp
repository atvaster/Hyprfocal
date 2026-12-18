#pragma once

#include <hyprland/src/render/decorations/IHyprWindowDecoration.hpp>

#include "Plugin.hpp"

// Hyprland owns the decoration and may destroy it at any time, so only a weak reference is kept.
template <typename T>
class CDecorationSlot {
public:
    CDecorationSlot() = default;
    ~CDecorationSlot() {
        detach();
    }

    CDecorationSlot(const CDecorationSlot&) = delete;
    CDecorationSlot& operator=(const CDecorationSlot&) = delete;

    template <typename... Args>
    SP<T> attach(PHLWINDOW window, Args&&... args) {
        detach();
        auto deco = makeShared<T>(window, std::forward<Args>(args)...);
        if (!HyprlandAPI::addWindowDecoration(PHANDLE, window, SP<IHyprWindowDecoration>(deco)))
            return nullptr;
        m_deco = deco;
        return deco;
    }

    void detach() {
        if (const auto deco = m_deco.lock()) {
            deco->damageEntire();
            HyprlandAPI::removeWindowDecoration(PHANDLE, deco.get());
        }
        m_deco.reset();
    }

    SP<T> get() const {
        return m_deco.lock();
    }

private:
    WP<T> m_deco;
};
