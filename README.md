# MuteMe network box

A PoE-powered box that puts a MuteMe button on the network as a Bitfocus Companion surface.
The box hides out of sight; the MuteMe sits on the end of its USB cable.

Scope, hardware choices and open questions: [docs/scope.md](docs/scope.md).

## Using it

1. Plug in PoE and the MuteMe. A new box asks for DHCP, and falls back to a 169.254.x.x address after
   30 s without an answer.
2. Open `http://muteme-box.local/`.
3. Add it to Companion: Surfaces > Discover, then Setup. Or type Companion's address on the page, or
   press Find. It appears as a one-button surface while the MuteMe is plugged in.
4. Give it a name. That becomes its host name, `http://muteme-<name>.local/`, and its name in Companion.

The status light shows the network state: white starting, red no cable, amber waiting for an address,
blue on the network, green connected to Companion, flashing red a fault. It blinks slowly with no
MuteMe and goes dark while the MuteMe is touched. The page's "Status light" key lists them all.

Network reset to DHCP: hold the MuteMe for 10 s within 30 s of power-up, or hold BOOT for 5 s. Reset
all settings is in the page's menu.

The page has no password: anyone on the network can change the box or update its firmware.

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

- 2x M1.6 x 6 screws: far end of the board to the front half.
- 2x M1.6 x 20 screws (from the Waveshare kit): socket end, through the PoE module, the printed spacer and the board into the front half.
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
flash over USB-C again, hold BOOT and tap RESET first. Flashing keeps the box's settings.

The version on the page is `git describe` at build time: a tag such as `v0.9.0` for a release, with
`-dirty` if the tree had uncommitted changes. Release builds are on the
[releases page](https://github.com/Event-Engineering/muteme-network-box/releases).

The logic tests run on the PC, without a board:

```powershell
pio test -d firmware -e native
```

## Licence

MIT. See [LICENSE](LICENSE).
