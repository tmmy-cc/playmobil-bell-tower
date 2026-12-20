{
  description = "Bell tower controller firmware for the Wemos D1 mini";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";

  outputs =
    { self, nixpkgs }:
    let
      systems = [
        "aarch64-darwin"
        "aarch64-linux"
        "x86_64-linux"
      ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});

      # The firmware lives in a subdirectory of the repository, so the revision is the repository's.
      version = "0-${self.shortRev or self.dirtyShortRev or "unknown"}";

      firmwarePackages =
        pkgs:
        let
          platformioCoreDir = pkgs.callPackage ./nix/platformio-core-dir.nix { };
          firmware = pkgs.callPackage ./nix/firmware.nix { inherit platformioCoreDir version; };
          hostTests = pkgs.callPackage ./nix/host-tests.nix { inherit version; };
          flash = pkgs.callPackage ./nix/flash.nix { inherit firmware platformioCoreDir; };
        in
        {
          inherit
            platformioCoreDir
            firmware
            hostTests
            flash
            ;
        };

      # The firmware sources the format check covers.
      cppSources = nixpkgs.lib.fileset.toSource {
        root = ./.;
        fileset = nixpkgs.lib.fileset.unions [
          ./.clang-format
          ./src
          ./test/host
        ];
      };
    in
    {
      packages = forAllSystems (
        pkgs:
        let
          built = firmwarePackages pkgs;
        in
        {
          default = built.firmware;
          firmware = built.firmware;
          host-tests = built.hostTests;
          platformio-core-dir = built.platformioCoreDir;
        }
      );

      apps = forAllSystems (
        pkgs:
        let
          built = firmwarePackages pkgs;
        in
        {
          flash-usb = {
            type = "app";
            program = pkgs.lib.getExe built.flash.usb;
            meta.description = "Flash the firmware over USB";
          };
          flash-ota = {
            type = "app";
            program = pkgs.lib.getExe built.flash.ota;
            meta.description = "Flash the firmware over WiFi while the board is awake";
          };
        }
      );

      checks = forAllSystems (
        pkgs:
        let
          built = firmwarePackages pkgs;
        in
        {
          firmware = built.firmware;
          host-tests = built.hostTests;
          clang-format =
            pkgs.runCommand "bell-tower-clang-format" { nativeBuildInputs = [ pkgs.clang-tools ]; }
              ''
                cd ${cppSources}
                clang-format --dry-run --Werror src/*.cpp src/*.h test/host/*.cpp test/host/*.h test/host/stubs/*.h
                touch "$out"
              '';
          nixfmt = pkgs.runCommand "bell-tower-nixfmt" { nativeBuildInputs = [ pkgs.nixfmt ]; } ''
            nixfmt --check ${./flake.nix} ${./nix}/*.nix
            touch "$out"
          '';
        }
      );

      # For development and debugging only: PlatformIO fetches its packages into .platformio on first use, and the
      # shell has the tools to build and run the host tests by hand. Builds for the board come from `nix build`.
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          packages = [
            pkgs.platformio-core
            pkgs.clang-tools
            pkgs.cmake
            pkgs.gtest
            pkgs.nixfmt
          ];
          shellHook = ''
            export PLATFORMIO_CORE_DIR="$PWD/.platformio"
          '';
        };
      });

      formatter = forAllSystems (pkgs: pkgs.nixfmt);
    };
}
