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

Print in PETG: the back half flange-down, the front half face-down.

Each part is written as both STL and 3MF. Prefer the 3MF: it keeps the mesh's shared vertices, so the
slicer doesn't have to weld loose STL triangles back together, which can show up as non-manifold
edges.

The face artwork can be printed as a two-colour inlay: load `muteme-box-front.stl` and
`muteme-box-inlay.stl` together as one object with two parts, and give the inlay the second colour.
They share coordinates, so they line up. Use `muteme-box-front-plain.stl` for quick test prints.
`muteme-box-front-no-flex.stl` has plain side walls instead of the BOOT/RESET flexures
(`btn_flex = false`); it fits the same back half.
Each flexure arm has a thin breakaway tie at its free end (by the standoff) so it prints without
support: cut both with a knife before fitting the board.
The text needs the Oxanium font installed where OpenSCAD runs; without it OpenSCAD quietly uses
another font. The `back`, `front` and
`print` outputs are already oriented.

### Hardware

- 2x M2 x 6 screws: far end of the board to the front half.
- 2x M2 x 20 screws (from the Waveshare kit): socket end, through the PoE module, the printed spacer and the board into the front half.
- The printed spacer (`part = "spacer"`), its cross-piece on the antenna side of the PoE header.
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

## Licence

MIT. See [LICENSE](LICENSE).
