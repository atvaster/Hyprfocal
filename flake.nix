{
  description = "Hyprfocal: focus indicator and focus-change effects for Hyprland";

  inputs = {
    hyprland.url = "github:hyprwm/Hyprland/v0.57.2";
    nixpkgs.follows = "hyprland/nixpkgs";
    systems.follows = "hyprland/systems";
  };

  outputs = {
    self,
    hyprland,
    nixpkgs,
    systems,
    ...
  }: let
    inherit (nixpkgs) lib;
    eachSystem = lib.genAttrs (import systems);

    pkgsFor = eachSystem (system:
      import nixpkgs {
        localSystem.system = system;
        overlays = [
          hyprland.overlays.hyprland-packages
          self.overlays.default
        ];
      });
  in {
    packages = eachSystem (system: {
      inherit (pkgsFor.${system}.hyprlandPlugins) hyprfocal;
      default = self.packages.${system}.hyprfocal;
    });

    overlays.default = final: prev: {
      hyprlandPlugins =
        (prev.hyprlandPlugins or {})
        // {
          hyprfocal = final.hyprlandPlugins.mkHyprlandPlugin {
            pluginName = "hyprfocal";
            version = "1.0.0";
            src = self;

            inherit (final.hyprland) nativeBuildInputs;

            meta = {
              homepage = "https://github.com/atvaster/Hyprfocal";
              description = "Focus indicator and focus-change effects for Hyprland";
              license = lib.licenses.mit;
              platforms = lib.platforms.linux;
            };
          };
        };
    };

    checks = eachSystem (system: self.packages.${system});
  };
}
