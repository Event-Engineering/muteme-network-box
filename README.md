# MuteMe network box

A PoE-powered box that puts a MuteMe button on the network as a Bitfocus Companion surface.
The box hides out of sight; the MuteMe sits on the end of its USB cable.

Scope, hardware choices and open questions: [docs/scope.md](docs/scope.md).

## Enclosure

The back half screws to the wall and the front half, with the board on it, snaps on. To open it, twist
a flat screwdriver in the notch at the end away from the cables.

Parametric OpenSCAD: [enclosure/muteme-box.scad](enclosure/muteme-box.scad). Open it in OpenSCAD
and use the Customizer to switch `part` between `assembly`, `back`, `front` and `print`
(`explode` pulls the halves apart in the assembly view).

To render both STLs into `out/` and run the checks (warnings, hole counts, overlaps when assembled):

```powershell
.\scripts\render.ps1
```

Print in PETG: the back half flange-down, the front half face-down. The `back`, `front` and
`print` outputs are already oriented.

### Hardware

- 4x M2 x 6 screws, heads no wider than about 3.6 mm at the connector end (the PoE header is close): board to the front half, before the PoE module is plugged in.
- 1.75 mm clear filament, unprinted, three short lengths: light pipes. Push each in until it stops on the LED, then trim flush with the face.
- 4x 4 mm countersunk screws: wall mounting. Or set `ears = false` for a plain back (tape or Velcro).
- USB-C male to USB-A female adapter, plus the MuteMe's own lead.

The dimensions come from the real board and Waveshare's drawing; the scope doc lists which is which.

## Firmware

ESP-IDF, built with PlatformIO, in [firmware/](firmware/). To build and flash over USB-C:

```powershell
pio run -d firmware -e box -t upload
```

Once a box is running, update it from its web page instead with `firmware/.pio/build/box/firmware.bin`. To
flash over USB-C again, hold BOOT and tap RESET first.

The logic tests run on the PC, without a board:

```powershell
pio test -d firmware -e native
```
