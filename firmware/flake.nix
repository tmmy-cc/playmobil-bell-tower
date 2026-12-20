{
  description = "Bell tower controller firmware for the Wemos D1 mini";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";

  outputs =
    { nixpkgs, ... }:
    let
      systems = [
        "aarch64-darwin"
        "aarch64-linux"
        "x86_64-linux"
      ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          packages = [
            pkgs.platformio-core
            pkgs.clang-tools
            pkgs.cmake
            pkgs.gtest
          ];
          # PlatformIO fetches the ESP8266 toolchain and Arduino core on first use; keep them in the project.
          shellHook = ''
            export PLATFORMIO_CORE_DIR="$PWD/.platformio"
          '';
        };
      });

      formatter = forAllSystems (pkgs: pkgs.nixfmt);
    };
}
