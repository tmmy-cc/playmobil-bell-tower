# Programs that put the built firmware on the board: over USB with esptool, or over WiFi with espota.
{
  writeShellApplication,
  esptool,
  python3,
  firmware,
  platformioCoreDir,
}:
{
  usb = writeShellApplication {
    name = "flash-usb";
    runtimeInputs = [ esptool ];
    text = ''
      # Usage: flash-usb [serial port]; without one it takes the only USB serial port there is.
      port="''${1:-}"
      if [ -z "$port" ]; then
        set -- /dev/cu.usbserial-* /dev/ttyUSB*
        for candidate in "$@"; do
          if [ -e "$candidate" ]; then
            if [ -n "$port" ]; then
              echo "several serial ports; name one: flash-usb <port>" >&2
              exit 1
            fi
            port="$candidate"
          fi
        done
      fi
      if [ -z "$port" ]; then
        echo "no USB serial port found; name one: flash-usb <port>" >&2
        exit 1
      fi
      exec esptool --chip esp8266 --port "$port" --baud 115200 --before default-reset --after hard-reset \
        write-flash 0x0 ${firmware}/firmware.bin
    '';
  };

  ota = writeShellApplication {
    name = "flash-ota";
    runtimeInputs = [ python3 ];
    text = ''
      # Usage: flash-ota [host]; the board takes it while awake. BELL_TOWER_OTA_PASSWORD gives the password, if any.
      host="''${1:-bell-tower.local}"
      auth=()
      if [ -n "''${BELL_TOWER_OTA_PASSWORD:-}" ]; then
        auth=(--auth="$BELL_TOWER_OTA_PASSWORD")
      fi
      exec python3 ${platformioCoreDir}/packages/framework-arduinoespressif8266/tools/espota.py \
        --ip="$host" --port=8266 "''${auth[@]}" --file=${firmware}/firmware.bin --progress
    '';
  };
}
