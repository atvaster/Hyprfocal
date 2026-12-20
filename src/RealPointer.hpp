#pragma once

#include <functional>
#include <vector>

#include <hyprland/src/devices/IPointer.hpp>

// Reports input that came from a physical (or virtual) pointer device.
//
// Hyprland's event bus `input.mouse.move` also fires for synthetic moves
// (CInputManager::simulateMouseMovement after focus changes, layer/popup
// changes, etc.), so it can't tell "the user touched the mouse" apart from
// "the compositor re-evaluated the pointer". The per-device signals on IPointer
// only fire for real device events, so we listen on those instead.
//
// There is no bus event for new pointer devices, so call rescan() from any
// frequent pointer-related event; it is cheap when nothing changed.
class CRealPointerInput {
  public:
    enum class eKind {
        MOTION,
        ABSOLUTE,
        BUTTON,
        AXIS,
    };

    using FHandler = std::function<void(eKind, const Vector2D& delta)>;

    explicit CRealPointerInput(FHandler handler);

    void rescan();

  private:
    struct SDevice {
        WP<IPointer>                     device;
        std::vector<CHyprSignalListener> listeners;
    };

    FHandler             m_handler;
    std::vector<SDevice> m_devices;
};
