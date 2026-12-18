#include "Geometry.hpp"

#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/output/Monitor.hpp>

CBox Geometry::windowBox(const PHLWINDOW& window) {
    if (!window)
        return {};

    CBox box = {window->position(Desktop::View::IGeometric::GEOMETRIC_CURRENT), window->size(Desktop::View::IGeometric::GEOMETRIC_CURRENT)};
    const auto workspace = window->m_workspace;
    if (workspace && !(window->m_state & Desktop::View::WINDOW_STATE_PINNED))
        box.translate(workspace->m_renderOffset->value());
    return box;
}

CBox Geometry::toMonitor(CBox box, const PHLMONITOR& monitor) {
    return box.translate(monitor->m_position * -1).scale(monitor->m_scale).round();
}
