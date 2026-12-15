# MuteMe network box: scope

## Objective

A small PoE-powered box that puts a MuteMe button on the network as a Companion surface. It hides
out of sight; the MuteMe sits on the end of its USB cable where the operator needs it. One Ethernet
cable in (power and data), one USB cable out to the MuteMe.

This repo holds the hardware and the firmware: the enclosure, build notes, and the ESP32-S3
firmware that talks to Companion. The Companion side is the `companion-surface-muteme` plugin
(sibling repo).

## Hardware

- **Board:** Waveshare ESP32-S3-ETH with PoE Module (B), sold as ESP32-S3-POE-ETH (Waveshare SKU
  28771/28772). ESP32-S3R8, W5500 Ethernet, 802.3af PoE.
- **MuteMe:** USB-C on the device. Connects to the board's USB-C port (the S3's native USB, used as
  host) via the MuteMe's own C-to-A lead plus a USB-C male to USB-A female adapter.
- **To check on arrival:** with the board on PoE only, measure 5 V between VBUS and GND on the
  USB-C port. That's what powers the MuteMe.

## Enclosure

OpenSCAD, parametric: [enclosure/muteme-box.scad](../enclosure/muteme-box.scad).

- FDM, PETG. About 80 x 28 x 29 mm; the flange makes it 52 mm across.
- Two halves that sandwich the board, split on the plane of the board's RJ45-side surface. The
  board's faces are the "RJ45 side" (RJ45, PoE module, ESP32) and the "USB side" (USB-C, SD
  slot, ACT/LINK LEDs, WS2812); neither is "top".
- Mounted RJ45 side to the wall, so the LEDs face out.
- Back half (against the wall): deep enough for the RJ45 and PoE module. Chamfered wall flange
  with four countersunk holes for 4 mm screws (`ears = false` leaves it off and chamfers the back edge to match the front). A lip around its rim locates the front half.
- Front half: chamfered shell. The board sits on four M2 standoffs on its inside. Light pipes
  (unprinted 1.75 mm clear filament in 1.95 mm bores) bring the ACT, LINK and WS2812 (STATUS)
  LEDs to the face, with debossed labels, plus a debossed name (parameter).
- Nothing beside the board but wall (0.5 mm clearance), so the case is only as wide as the board.
- Board fixing: four M2 x 6 screws into the front half's standoffs, fitted before the PoE module is
  plugged in. The board is held whatever the module's height.
- Case fixing: the back half snaps on. A bead along the outside of its lip clicks into a groove in
  the front half's wall. It runs along both long sides and the middle of the far end, skipping the
  stiff corners, the buttons and the connector end. The walls bow along the print layers, not
  across them. (Snap arms were tried first: printed upright, they would split between layers.) A
  notch at the far end takes a screwdriver to open it. No case screws.
- The BOOT/RESET buttons overhang the board's long edges slightly, so the front half's walls are
  relieved around them.
- Ports: the RJ45 window is in the back half and the USB-C window in the front half; they meet at
  the split line. The USB window is narrower so it clears the light pipes.
- No vents. Heat from the PoE module and ESP32 is around 1 W; revisit if it runs warm.
- `scripts/render.ps1` checks each half is a clean solid with the expected number of
  through-holes, that the halves and PCB don't overlap when assembled, and that the snap bead catches.

### Dimensions: where they come from

| Item | Value | Source |
| --- | --- | --- |
| PCB outline | 72.8 x 21.0 mm | Waveshare drawing |
| Hole pattern | 54.15 x 18.25 mm, first column 1.58 mm from the far (antenna) end | Waveshare drawing |
| Hole size | M2 assumed | Not on the drawing |
| Clear area around the holes | Screw heads up to about 3.6 mm at the connector end, next to the PoE header | Estimated from photos |
| BOOT/RESET buttons | centred about 61.7 mm from the far edge, overhang under 0.7 mm | Scaled from the drawing |
| PoE module height | 11 mm gap to the board, 1.6 mm PCB | Estimated; must fit the cavity depth |
| PCB thickness | 1.6 mm assumed | Not on the drawing |
| RJ45 | about 16 wide x 13.5 high | Estimated from photos |
| USB-C receptacle | 9 wide x 3.3 high, underside | Typical part |
| PoE module | stack height estimated; width no more than the PCB | No drawing; photos only |
| WS2812 | on the USB side, about 59 mm from the far edge, 5.9 mm from the LINK-side edge | Scaled from the drawing |
| ACT/LINK LEDs | 17.78 mm apart, about 71.6 mm from the far edge | Pitch from the drawing, position scaled from it |

**Everything not from the drawing needs measuring with calipers when the board arrives.** All of it is
a named parameter at the top of the .scad file.

## Steps

1. [x] Pick the board.
2. [x] Repo and scope doc.
3. [x] First enclosure draft from the drawing and estimates.
4. [ ] Measure the real board (with PoE module fitted) and update the parameters.
5. [ ] Test print, check fit of board, cables and lid.
6. [ ] Firmware (in this repo, under `firmware/`).

## Open questions

- Reset/boot: the buttons push sideways from the board's long edges, about 7 mm in from the case
  wall, so a pin-hole would need a printed plunger. Worth it, or network updates only?
- The WS2812 is labelled IO26 on the board. Confirm that pin drives it when the firmware starts.
- PoE module isolation: not confirmed from Waveshare's spec.
