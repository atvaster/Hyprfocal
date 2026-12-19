# Hyprfocal

A Hyprland plugin that shows which window has focus without heavy borders, dimming or opacity rules.

- **Indicator**: a small bar or dot pinned to the focused window.
- **Focus effects**: a short cue when focus changes, such as a soft border pulse, a flash, a shrink or a slide.

![Hyprfocal demo](assets/demo.gif)

## Install with hyprpm

hyprpm is Hyprland's plugin manager. It fetches, builds and loads plugins for you, and rebuilds them when Hyprland updates.

```bash
hyprpm update
hyprpm add https://github.com/atvaster/Hyprfocal
hyprpm enable hyprfocal
```

Add this to `hyprland.lua` so enabled plugins load at login:

```lua
hl.exec_cmd("hyprpm reload -n")
```

After a Hyprland update, run `hyprpm update` again to rebuild. hyprpm still compiles the plugin on your machine, so it needs the build tools listed below.

## Install on NixOS

hyprpm doesn't work on NixOS, so install the plugin through the flake with Home Manager:

```nix
# flake.nix
inputs.hyprfocal = {
    url = "github:atvaster/Hyprfocal";
    inputs.hyprland.follows = "hyprland";
};
```

```nix
# home.nix
wayland.windowManager.hyprland.plugins = [
    inputs.hyprfocal.packages.${pkgs.stdenv.hostPlatform.system}.hyprfocal
];
```

`follows` builds the plugin against your own Hyprland, which it has to match. Configure it with the same Lua calls as below.

## Build from source

### Requirements

- Hyprland 0.57 or newer, configured with `hyprland.lua`
- Hyprland headers (`hyprland` from pkg-config, included with the package on most distros)
- A C++23 compiler and `make`

### Build

```bash
git clone https://github.com/atvaster/Hyprfocal
cd Hyprfocal
make
hyprctl plugin load "$PWD/hyprfocal.so"
```

To load it at startup, add the load command to your config:

```lua
hl.exec_cmd("hyprctl plugin load /path/to/Hyprfocal/hyprfocal.so")
```

Rebuild after every Hyprland update. If the plugin was built against different headers, it refuses to load and shows a notification.

## Quick start

A thin bar on the right edge that slides away after 3 seconds, plus a faint border pulse on focus change:

```lua
hl.plugin.hyprfocal.indicator({
    anchor = "right",
    size = { x = 4, y = "100%" },
    hide = { delay = 3000, duration = 1000, style = "slide", reveal_on_mouse = true },
})

hl.plugin.hyprfocal.focus_effect({
    keyboard = "border",
    mouse = "border",
    border = { size = 1, opacity = 0.35, duration = 900 },
})
```

The functions only exist once the plugin has loaded. If your config runs before that, call them from a short `hl.timer` that retries until `hl.plugin.hyprfocal` is set.

## Configuration

Each call sets the whole configuration for that feature, so options you leave out go back to their defaults. Unknown options and invalid values show up in `hyprctl configerrors`, and the previous settings stay in place.

- **Lengths** are pixels (`5`) or a percentage of the window (`"50%"`).
- **Colors** are `{ r = 0.9, g = 0.6, b = 0.8, a = 1 }`, each from 0 to 1. `a` is optional.
- **Times** are in milliseconds.

### `indicator`

| Option | Default | Description |
| --- | --- | --- |
| `anchor` | `"top-left"` | Where it sits: `top-left`, `top`, `top-right`, `left`, `center`, `right`, `bottom-left`, `bottom`, `bottom-right`. |
| `size` | `{ x = 20, y = 20 }` | Width and height. |
| `offset` | `{ x = 0, y = 0 }` | Shift from the anchor. |
| `color` | green, 55% | Fill color. |
| `rounding` | `2` | Corner shape, from 1 to 10. 2 is round and higher values are squarer. |
| `hide.delay` | `0` | Time before hiding. 0 keeps it visible. |
| `hide.duration` | `300` | How long the hide animation takes. |
| `hide.style` | `"fade"` | `"fade"`, or `"slide"` out past the anchored edge. |
| `hide.reveal_on_mouse` | `false` | Moving the mouse shows it again. Typing doesn't. |

Calling `indicator` turns it on. To turn it off again, call `hl.plugin.hyprfocal.indicator(false)`.

To turn it off for some windows, add a window rule:

```lua
hl.window_rule({
    name = "no-indicator",
    match = { class = "mpv" },
    ["plugin:hyprfocal:enabled"] = "0",
})
```

### `focus_effect`

| Option | Default | Description |
| --- | --- | --- |
| `keyboard` | `"none"` | Effect for keyboard focus changes: `none`, `flash`, `shrink`, `slide`, `border`. |
| `mouse` | `"none"` | Effect for clicks and focus-follows-mouse. |
| `group` | `"none"` | Effect for switching tabs in a group. |
| `floating` | `true` | Also apply effects to floating windows. |
| `monitor_change_only` | `false` | Only apply effects when focus moves to another monitor. |
| `flash.opacity` | `0.8` | How far the window's opacity dips, as a multiplier. |
| `shrink.scale` | `0.95` | How far the window shrinks, from 0.5 to 1. |
| `slide.distance` | `20` | How far the window rises, in pixels. |
| `border.side` | `"outside"` | `"outside"` the window's own border, or `"inside"` over its content. |
| `border.size` | `1` | Peak thickness in pixels. |
| `border.opacity` | `0.6` | Peak opacity. |
| `border.duration` | `450` | Total time to grow in, hold and fade out. |
| `border.color` | indicator color | Border color. Defaults to the indicator's color, even when the indicator is off. |

`flash`, `shrink` and `slide` use your `windowsIn` and `windowsOut` animation curves.

## License

MIT. See [LICENSE](LICENSE).

---

Inspired by [Hyprfoci](https://github.com/pohlrabi404/Hyprfoci) by Pohlrabi.
