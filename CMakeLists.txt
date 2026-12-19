cmake_minimum_required(VERSION 3.27)

project(hyprfocal
    DESCRIPTION "Focus indicator and focus-change effects for Hyprland"
    VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 23)

file(GLOB SRC CONFIGURE_DEPENDS "src/*.cpp")

add_library(hyprfocal SHARED ${SRC})

find_package(PkgConfig REQUIRED)
pkg_check_modules(deps REQUIRED IMPORTED_TARGET
    hyprland
    libdrm
    libinput
    libudev
    pixman-1
    wayland-server
    xkbcommon
)
target_link_libraries(hyprfocal PRIVATE rt PkgConfig::deps)

install(TARGETS hyprfocal)
