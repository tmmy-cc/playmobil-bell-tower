# Playmobil bell tower

A motorised inset for a Playmobil church tower module: an SG90 servo swings the bell on a schedule, driven by a Wemos
D1 mini on four NiMH cells. Everything sits inside the 89.8 mm tower module and stays hidden behind its panels; only
the bell and its yoke show in the arch windows.

| In the tower module | Without the Playmobil panels |
|---|---|
| ![The tower module with the inset: the bell hangs in the arch window](docs/images/tower-with-panels.png) | ![The inset without the panels: battery box, compartment with switch, frame and bell](docs/images/tower-without-panels.png) |

| Directory | Content |
|---|---|
| [`firmware/`](firmware/README.md) | D1 mini firmware (PlatformIO, Nix flake): NTP clock, schedule with quiet times and wake-up alarms, German settings page, deep sleep |
| [`cad/`](cad/) | SolidCraft design of the tower module, the inset and the mechanism, with the printable parts as STL files in print orientation |

## Drive mechanism

![The drive: the SG90 turns the crank, the rod pushes the rocker on the yoke, and the yoke swings the bell on the axle](docs/images/drive-mechanism.png)

The SG90 sits in a bracket of the frame above the bell. A crank of 7 mm on its shaft drives a rod of 16.25 mm, which
turns a rocker of 10.25 mm on the yoke. The yoke turns on the Ø3 mm steel axle and carries the bell on its pin. The
servo sweeps the crank between its two dead points, about 170° apart, and the bell swings to ±44°; at each dead point
the linkage turns the bell sharply and the clapper strikes. The pins snap together with printed C-clips, so the
linkage needs no screws.

## Firmware

The D1 mini rings the schedule, keeps the clock by NTP and sleeps between rings; it is set up from a German settings
page in the browser. Wiring, build, setup, the settings, the flow of a wake-up and the calibration of the crank are in
the [firmware README](firmware/README.md).

## Printed parts

| File | Part | Material |
|---|---|---|
| `InsetBase.stl` | battery box for 4 × AA with contact slots and panel lugs | PLA |
| `BatteryLid.stl` | battery lid with hooks and snap catch | PETG |
| `WindowFloor.stl` | floor at sill height; enclosed compartment for the D1 mini and the switch | PLA |
| `InsetFrame.stl` | corner columns, top ring with axle bearings and servo bracket | PLA |
| `Yoke.stl`, `Crank.stl`, `Rod.stl` | crank-rocker linkage that swings the bell ±44° | PETG |
| `Pin_Crank.stl`, `Pin_Rocker.stl`, `Clip_Crank.stl`, `Clip_Rocker.stl` | solid linkage pins with a groove behind the rod; the C-clip snaps into the groove | PETG, 100 % infill |
| `Spacer_L.stl`, `Spacer_R.stl`, `BellPin.stl` | spacers on the axle, bell pin | PETG |
| `Tower_Fit_Ring.stl` | test ring for the fit between the inset and the panels | PLA |

The design is `cad/playmobil-bell-tower.sc`. Free fits on Ø3 parts are Ø3.2 holes, snug fits Ø3.1.

## Hardware

- SG90 servo (unmodified), Wemos D1 mini, 2N7002 FET, rocker switch with M6 bushing
- 4 × AA NiMH cells and AA contact plates (28 × 12 mm, dimple and spring)
- Ø3 mm steel rod: axle 59.2 mm
- the servo's own mounting screws and horn screw

## Licence

The firmware in [`firmware/`](firmware/) is under the [MIT licence](LICENSE). The design, the STL files in
[`cad/`](cad/), the pictures in [`docs/`](docs/) and the documentation are under
[CC BY 4.0](LICENSE-CC-BY-4.0). Playmobil is a trademark of geobra Brandstätter; this project is not affiliated with it.
