# Bell tower controller

Firmware for a Wemos D1 mini that rings the Playmobil bell tower on a schedule. An unmodified SG90 servo turns the crank
between its middle position and its two dead points (about 170° apart), which swings the bell to ±44°. The crank runs
into each dead point at full speed, so the linkage turns the bell sharply and the clapper strikes the rim there; at rest
it starts and stops evenly, which keeps the clapper quiet between strikes. The time comes from NTP; between rings the
board is in deep sleep and a 2N7002 cuts the servo's power. The settings page is German, in a church look.

## Wiring

| From | To |
|---|---|
| NiMH + (4 cells, via the rocker switch) | SG90 red, D1 mini `5V` |
| NiMH − | D1 mini `G`, 2N7002 source (pin 2) |
| SG90 brown | 2N7002 drain (pin 3) |
| D1 mini `D8` (GPIO15) | 2N7002 gate (pin 1) |
| D1 mini `D5` (GPIO14) | SG90 orange (signal) |
| D1 mini `D0` (GPIO16) | D1 mini `RST` (wakes the board from deep sleep) |

The D1 mini has a 10 kΩ pull-down on `D8`, which holds the FET off during boot and deep sleep. The 2N7002 is a
small-signal FET: at the 3.3 V gate drive it has a few ohms of on-resistance, and the SG90 draws 100–250 mA while
moving. If the servo runs weakly or the board resets on a ring, put a second 2N7002 in parallel.

## Build and flash

The firmware, the host tests and the checks are Nix derivations. The firmware is built with
[platformio-nix](https://github.com/tmmy-cc/platformio-nix): PlatformIO runs offline from the packages pinned in
`platformio-nix.lock`.

```sh
nix build                                    # firmware image: result/firmware.bin and result/firmware.elf
nix flake check                              # firmware, host tests (GoogleTest), clang-format and nixfmt
nix run .#flash-usb                          # flash over USB; esptool finds the port, or name it: -- --port <port>
nix run .#flash-ota -- [host]                # flash over WiFi, default host bell-tower.local
nix run .#host-tests -- page.html            # render the settings page to look at (add `portal` for the setup page)
nix run .#platformio-nix -- lock -e d1_mini  # pin what platformio-nix.lock lacks after a version change
```

On some D1 mini boards the `D0`–`RST` wire stops USB flashing; remove it while flashing.

Over WiFi the board takes an update while it is awake: in the 30 s after a wake-up or while the settings page is
open. In the browser, **Firmware aktualisieren** under **Sakristei** opens `/update`, which takes `result/firmware.bin`.
The image leaves updates open to everyone in the WiFi. For a password, set `env.BELL_TOWER_OTA_PASSWORD` in the
firmware's `buildArgs` in `flake.nix`; the password then stands readable in the Nix store. `flash-ota` and espota take
it from `BELL_TOWER_OTA_PASSWORD`, `/update` asks for user `admin` and the password. The setup hotspot does not offer
updates.

The platform version is pinned in `platformio.ini`; the build fails instead of downloading anything the lock file
lacks.

### Development shell

`nix develop` (or direnv) is for development and debugging: it has PlatformIO, which then fetches its packages into
`.platformio`, and the tools for the host tests.

```sh
pio run                              # build with the packages in .platformio
pio run -e d1_mini -t upload         # flash over USB
pio run -e d1_mini_ota -t upload     # flash over WiFi
pio device monitor                   # serial log at 115200 baud
cmake -S test/host -B .pio/host && cmake --build .pio/host && ctest --test-dir .pio/host
```

The page design is in `mockup/index.html`.

## First setup

1. Switch on. The bell rings the greeting, then the board opens the WiFi `Glockenturm-Einrichtung`.
2. Join it with a phone; the settings page opens (or browse to `http://192.168.4.1`).
3. Enter the WiFi name and password under **WLAN & Uhrzeit** and the schedule, then **Speichern**. The
   board restarts and joins the WiFi.

## Daily operation

Switching on rings the greeting (**Beim Einschalten**, 0 keeps it silent). Each wake-up then runs the same sequence:

1. Join the WiFi and set the clock by NTP.
2. Keep WiFi on for 30 s. The settings page is at `http://bell-tower.local` (or the board's IP). A browser that
   opens the page keeps WiFi on until 2 min after its last request or until **Fertig, jetzt schlafen**.
3. Switch WiFi off, wait for the slot, ring, and deep sleep until shortly before the next slot.

Each slot rings the quarters first: one strike at :15, two at :30, three at :45, four at the full hour. At the full hour
a pause of 1.5 s and one strike per hour of the day (1–12) follow. **Läuten alle** chooses which slots ring. An alarm
rings bursts of four quick strikes, each strike ending with a short stop at rest and each burst with 1 s of quiet. After
switching on, the schedule continues with the next slot or alarm; one that has passed does not ring, so switching off
stops an alarm for good.

The board wakes 60 s plus 1.5 % of the sleep time before each slot. It measures how fast its sleep timer runs against
NTP and corrects later sleeps for it. Without WiFi it continues on its own clock and resynchronises at the next wake.

## Flow

From switching on or waking to deep sleep:

```mermaid
flowchart TD
    start([Switched on or woken by the sleep timer]) --> woke{Woken from deep sleep?}
    woke -- no --> count[Count the power-on] --> fifth{Fifth power-on within 4 s each?}
    fifth -- yes --> erase[Erase the settings] --> restart([Restart])
    fifth -- no --> greet[Ring the greeting]
    greet --> stored
    woke -- yes --> stored{Settings with WiFi stored?}
    stored -- no --> portal[Setup hotspot Glockenturm-Einrichtung until saved] --> restart
    stored -- yes --> wifi[Join the WiFi and set the clock by NTP]
    wifi --> synced{Clock set?}
    synced -- yes --> page[Settings page and updates for 30 s, or 2 min after the last request]
    page --> wifioff[WiFi off]
    synced -- "no, after switching on" --> retry[Setup hotspot for 5 min] --> wifioff
    synced -- "no, after a wake" --> wifioff
    wifioff --> clock{Clock known?}
    clock -- "no" --> short[Deep sleep 15 min] --> start
    clock -- yes --> next[Find the next slot or alarm]
    next --> far{More than 10 min away?}
    far -- yes --> sleep[Deep sleep until 60 s plus 1.5 % before it] --> start
    far -- no --> wait[Wait for its minute] --> kind{Alarm?}
    kind -- yes --> alarm[Ring the alarm bursts] --> next
    kind -- no --> chime[Ring the chime] --> next
```

What a ring does:

```mermaid
flowchart TD
    chime([Timer slot]) --> quarters[Strike the quarters: 1 at :15, 2 at :30, 3 at :45, 4 at :00]
    quarters --> full{Full hour?}
    full -- no --> done([Back at rest, servo off])
    full -- yes --> gap[Pause 1.5 s] --> hours[Strike the hour of the day, 1 to 12] --> done
    alarm([Alarm]) --> burst[Four quick strikes, 100 ms at rest after each] --> quiet[Quiet 1 s]
    quiet --> more{Bursts left, or 0 bursts set?}
    more -- yes --> burst
    more -- no --> done
```

Each strike moves the crank from rest to a side, speeding up so that it runs into the dead point at full speed and the
bell turns sharply, and back to rest, slowing down so that the clapper stays quiet. The sides alternate: Seite A,
Seite B, Seite A. With **Pause in Ruhelage** 0 the bell swings from side to side instead and only starts and ends at
rest.

## Settings

| Section | Setting | Meaning |
|---|---|---|
| Läuteplan | Läuten alle | slots every 15, 30 or 60 min |
| | Von – bis Uhr | ringing hours, e.g. 8 and 21; a window across midnight (20 and 6) works; equal values ring all day |
| | Wochentage | days that ring |
| Schläge | Beim Einschalten | greeting strikes after switching on |
| Ruhezeiten | Ruhezeit 1–3 | from–to times with weekdays in which the timer stays silent; they may cross midnight; no weekdays switches one off |
| Weckglocke | Wecker 1–2 | time, bursts (0–99) and weekdays; rings at its exact minute, also in quiet times, and replaces a timer slot at the same minute. 0 bursts rings until the tower is switched off. **Weckglocke testen** rings three bursts |
| Glockenschwung | Ein Schwung | time for a side-to-side swing (300–4000 ms); shorter strikes harder, 300 ms is about the SG90's top speed |
| | Pause in Ruhelage | hold with the bell hanging straight after each strike (0–2000 ms); each strike then takes one swing time plus the pause. 0 swings the bell from side to side like a church bell, one strike per side |
| | Seite A / Ruhelage / Seite B | servo pulse widths for the crank's two dead points and for the bell hanging straight |
| WLAN & Uhrzeit | | WiFi, NTP server, host name; the clock runs on German time with summer time |

## Calibrating the crank

Fit the crank on the servo spline so that it points straight up (towards the top of the tower) at the servo's middle
position; the bell then hangs straight. Under **Glockenschwung** the buttons **Seite A**, **Ruhelage** and **Seite B**
move the crank to the pulse widths in the fields, also before **Speichern**. **Ruhelage** is right when the bell hangs
straight. For each side, change the pulse width in steps of about 30 µs towards the end of the servo's range: the bell
tilts further with each step until the crank reaches its dead point, then tilts back. Store the value where it tilted
furthest. Short of the dead point the bell stops below the angle at which the clapper reaches the rim and turns softly,
and the clapper stays quiet. **Glocke läuten** tests a sequence.

A servo ignores pulse widths outside its own range: the crank then does not move at all on that button, and during a
ring it stops where the range ends. The range differs from servo to servo; the SG90 in the tower ends at about 500 and
2300 µs.

## Reset

- **Werkseinstellungen** on the settings page, or
- switch the tower on and off five times, each time within 4 s of switching on.

Both erase the settings; the board opens `Glockenturm-Einrichtung` again.
