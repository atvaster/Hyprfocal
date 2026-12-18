SRC      := $(wildcard src/*.cpp)
PKGS     := pixman-1 libdrm hyprland libinput libudev wayland-server xkbcommon
CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=c++2b -shared -fPIC --no-gnu-unique -Wall -Wextra $(patsubst -I%,-isystem %,$(shell pkg-config --cflags $(PKGS)))

all: hyprfocal.so

hyprfocal.so: $(SRC) $(wildcard src/*.hpp)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

clean:
	rm -f hyprfocal.so

.PHONY: all clean
