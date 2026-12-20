# The PlatformIO packages the firmware build needs, laid out as a PLATFORMIO_CORE_DIR so `pio run` works offline.
# Versions and hashes come from platformio-lock.json (update-platformio-lock.py writes it).
{
  lib,
  stdenv,
  fetchurl,
  autoPatchelfHook,
  zlib,
}:
let
  lock = lib.importJSON ./platformio-lock.json;
  system = stdenv.hostPlatform.system;

  fetchPackage =
    name: entry:
    fetchurl {
      name = "${name}-${entry.version}.tar.gz";
      inherit (entry.archives.${system}) url sha256;
      # The registry only serves archives to PlatformIO clients.
      curlOptsList = [
        "--user-agent"
        "PlatformIO/6.1.15"
      ];
    };

  # PlatformIO recognises an installed package by the .piopm file next to its contents.
  manifest =
    name: entry:
    builtins.toJSON {
      inherit (entry) type version;
      inherit name;
      spec = {
        owner = "platformio";
        inherit (entry) id;
        inherit name;
        requirements = null;
        uri = null;
      };
    };

  install =
    name: entry:
    let
      dir = if entry.type == "platform" then "platforms" else "packages";
    in
    ''
      mkdir -p "$out/${dir}/${name}"
      tar -xzf ${fetchPackage name entry} -C "$out/${dir}/${name}"
      printf '%s' ${lib.escapeShellArg (manifest name entry)} > "$out/${dir}/${name}/.piopm"
    '';
in
stdenv.mkDerivation {
  pname = "platformio-core-dir";
  version = lock.espressif8266.version;

  dontUnpack = true;

  # The Linux toolchain is a prebuilt binary for a generic distribution.
  nativeBuildInputs = lib.optionals stdenv.hostPlatform.isLinux [ autoPatchelfHook ];
  buildInputs = lib.optionals stdenv.hostPlatform.isLinux [
    stdenv.cc.cc.lib
    zlib
  ];

  installPhase = ''
    runHook preInstall
    ${lib.concatStrings (lib.mapAttrsToList install lock)}
    runHook postInstall
  '';

  meta = {
    description = "PlatformIO platform espressif8266 with the Arduino core and the xtensa toolchain";
    platforms = lib.attrNames lock.espressif8266.archives;
  };
}
