# Playmobil bell tower

A motorised inset for a Playmobil church tower module: an SG90 servo swings the bell on a schedule, driven by a Wemos
D1 mini on four NiMH cells. Everything sits inside the 89.8 mm tower module and stays hidden behind its panels; only
the bell and its yoke show in the arch windows.

| Directory | Content |
|---|---|
| [`firmware/`](firmware/README.md) | D1 mini firmware (PlatformIO, Nix flake): NTP clock, schedule with quiet times and wake-up alarms, German settings page, deep sleep |
| [`cad/`](cad/) | SolidCraft design of the tower module, the inset and the mechanism, with the printable parts as STL files in print orientation |

## Printed parts

| File | Part | Material |
|---|---|---|
| `InsetBase.stl` | battery box for 4 × AA with contact slots and panel lugs | PLA |
| `BatteryLid.stl` | battery lid with hooks and snap catch | PETG |
| `WindowFloor.stl` | floor at sill height; enclosed compartment for the D1 mini and the switch | PLA |
| `InsetFrame.stl` | corner columns, top ring with axle bearings and servo bracket | PLA |
| `Yoke.stl`, `Crank.stl`, `Rod.stl` | crank-rocker linkage that swings the bell ±30° | PETG |
| `Pin_Crank.stl`, `Pin_Rocker.stl` | split snap pins for the linkage; the barb springs open behind the rod, the crank pin head is keyed against the crank hub | PETG, 100 % infill |
| `Spacer_L.stl`, `Spacer_R.stl`, `BellPin.stl` | spacers on the axle, bell pin | PETG |
| `Tower_Fit_Ring.stl` | test ring for the fit between the inset and the panels | PLA |

The design is `cad/playmobil-bell-tower.sc`. Free fits on Ø3 parts are Ø3.2 holes, snug fits Ø3.1.

## Hardware

- SG90 servo (unmodified), Wemos D1 mini, 2N7002 FET, rocker switch with M6 bushing
- 4 × AA NiMH cells and AA contact plates (28 × 12 mm, dimple and spring)
- Ø3 mm steel rod: axle 59.2 mm
- the servo's own mounting screws and horn screw
