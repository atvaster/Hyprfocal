#include "RealPointer.hpp"

#include <algorithm>

#include <hyprland/src/managers/input/InputManager.hpp>

CRealPointerInput::CRealPointerInput(FHandler handler) : m_handler(std::move(handler)) {
    rescan();
}

void CRealPointerInput::rescan() {
    if (!g_pInputManager)
        return;

    std::erase_if(m_devices, [](const SDevice& d) { return d.device.expired(); });

    const auto& pointers = g_pInputManager->m_pointers;
    if (pointers.size() == m_devices.size())
        return;

    for (const auto& pointer : pointers) {
        if (!pointer)
            continue;
        const bool known = std::ranges::any_of(m_devices, [&](const SDevice& d) { return d.device.lock() == pointer; });
        if (known)
            continue;

        auto&      events = pointer->m_pointerEvents;
        SDevice    dev{.device = pointer, .listeners = {}};
        const auto emit   = [this](eKind kind, const Vector2D& delta) { m_handler(kind, delta); };

        dev.listeners.push_back(events.motion.listen([emit](const IPointer::SMotionEvent& e) { emit(eKind::MOTION, e.delta); }));
        dev.listeners.push_back(events.motionAbsolute.listen([emit](const IPointer::SMotionAbsoluteEvent&) { emit(eKind::ABSOLUTE, {}); }));
        dev.listeners.push_back(events.button.listen([emit](const IPointer::SButtonEvent&) { emit(eKind::BUTTON, {}); }));
        dev.listeners.push_back(events.axis.listen([emit](const IPointer::SAxisEvent&) { emit(eKind::AXIS, {}); }));

        m_devices.push_back(std::move(dev));
    }
}
