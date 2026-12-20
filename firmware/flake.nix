{
  description = "Bell tower controller firmware for the Wemos D1 mini";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";
    flake-parts = {
      url = "github:hercules-ci/flake-parts";
      inputs.nixpkgs-lib.follows = "nixpkgs";
    };
    platformio-nix = {
      url = "github:tmmy-cc/platformio-nix";
      inputs.nixpkgs.follows = "nixpkgs";
      inputs.flake-parts.follows = "flake-parts";
    };
  };

  outputs =
    inputs@{ self, flake-parts, ... }:
    flake-parts.lib.mkFlake { inherit inputs; } {
      systems = [
        "aarch64-darwin"
        "aarch64-linux"
        "x86_64-linux"
      ];

      imports = [ inputs.platformio-nix.flakeModules.default ];

      perSystem =
        {
          config,
          lib,
          pkgs,
          ...
        }:
        let
          # The firmware lives in a subdirectory of the repository, so the revision is the repository's.
          version = "0-${self.shortRev or self.dirtyShortRev or "unknown"}";
          firmware = config.packages.firmware;
          frameworkTools = "${firmware.deps.packages."packages/framework-arduinoespressif8266"}/tools";

          # The firmware sources the format check covers.
          cppSources = lib.fileset.toSource {
            root = ./.;
            fileset = lib.fileset.unions [
              ./.clang-format
              ./src
              ./test/host
            ];
          };
        in
        {
          # Built offline from the packages of platformio-lock.json (platformio-nix-lock writes it).
          platformio.firmwares.firmware = {
            src = lib.fileset.toSource {
              root = ./.;
              fileset = lib.fileset.unions [
                ./platformio.ini
                ./src
              ];
            };
            environment = "d1_mini";
            inherit version;
            lockFile = ./platformio-lock.json;
            buildArgs = {
              pname = "bell-tower-firmware";
              # Password for espota and the /update page; it ends up readable in the Nix store, and an empty one
              # leaves updates open to everyone in the WiFi.
              env.BELL_TOWER_OTA_PASSWORD = "";
              meta = {
                description = "Bell tower firmware for the Wemos D1 mini (ESP8266)";
                license = lib.licenses.mit;
              };
            };
          };

          packages = {
            default = firmware;
            host-tests = pkgs.callPackage ./nix/host-tests.nix { inherit version; };
            platformio-nix-lock = config.platformio.lockTool;
          };

          apps = {
            flash-usb = {
              program = lib.getExe (
                config.platformio.lib.writeEsptoolFlash {
                  name = "flash-usb";
                  chip = "esp8266";
                  # The D1 mini's USB serial adapter loses data at esptool's default of 460800 baud.
                  baud = 115200;
                  images = [
                    {
                      offset = "0x0";
                      file = "${firmware}/firmware.bin";
                    }
                  ];
                }
              );
              meta.description = "Flash the firmware over USB";
            };
            flash-ota = {
              program = lib.getExe (
                config.platformio.lib.writeEspotaFlash {
                  name = "flash-ota";
                  espota = "${frameworkTools}/espota.py";
                  file = "${firmware}/firmware.bin";
                  defaultHost = "bell-tower.local";
                  passwordVariable = "BELL_TOWER_OTA_PASSWORD";
                }
              );
              meta.description = "Flash the firmware over WiFi while the board is awake";
            };
          };

          checks = {
            host-tests = config.packages.host-tests;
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
          };

          # For development and debugging only: PlatformIO fetches its packages into .platformio on first use, and the
          # shell has the tools to build and run the host tests by hand. Builds for the board come from `nix build`.
          devShells.default = pkgs.mkShell {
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

          formatter = pkgs.nixfmt-tree;
        };
    };
}
