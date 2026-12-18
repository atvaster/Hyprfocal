#pragma once

#include <hyprland/src/desktop/DesktopTypes.hpp>
#include <hyprland/src/helpers/math/Math.hpp>

namespace Geometry {
    CBox windowBox(const PHLWINDOW& window);

    CBox toMonitor(CBox box, const PHLMONITOR& monitor);
}
