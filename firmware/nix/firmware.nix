# The firmware image for the Wemos D1 mini, built by PlatformIO offline from the locked packages.
{
  lib,
  stdenv,
  platformio-core,
  platformioCoreDir,
  version,
  # Password for espota and the /update page. It ends up readable in the Nix store; an empty one leaves updates open
  # to everyone in the WiFi.
  otaPassword ? "",
}:
stdenv.mkDerivation {
  pname = "bell-tower-firmware";
  inherit version;

  src = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.unions [
      ../platformio.ini
      ../src
    ];
  };

  nativeBuildInputs = [ platformio-core ];

  env.BELL_TOWER_OTA_PASSWORD = otaPassword;

  buildPhase = ''
    runHook preBuild
    export HOME="$TMPDIR"
    # PlatformIO writes its state next to the packages, so it gets a writable directory that links to them.
    export PLATFORMIO_CORE_DIR="$TMPDIR/platformio"
    mkdir -p "$PLATFORMIO_CORE_DIR/packages" "$PLATFORMIO_CORE_DIR/platforms"
    for dir in ${platformioCoreDir}/packages/* ${platformioCoreDir}/platforms/*; do
      ln -s "$dir" "$PLATFORMIO_CORE_DIR/$(basename "$(dirname "$dir")")/$(basename "$dir")"
    done
    export PLATFORMIO_SETTING_ENABLE_TELEMETRY=false
    export PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL=36500
    # Every package comes from platformio-lock.json. A proxy that does not exist makes any download PlatformIO still
    # tries fail, also where the Nix sandbox is off.
    export http_proxy=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 HTTP_PROXY=http://127.0.0.1:9 HTTPS_PROXY=http://127.0.0.1:9
    pio run --environment d1_mini
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    install -Dm444 .pio/build/d1_mini/firmware.bin "$out/firmware.bin"
    install -Dm444 .pio/build/d1_mini/firmware.elf "$out/firmware.elf"
    runHook postInstall
  '';

  dontFixup = true;

  meta = {
    description = "Bell tower firmware for the Wemos D1 mini (ESP8266)";
    license = lib.licenses.mit;
    platforms = platformioCoreDir.meta.platforms;
  };
}
