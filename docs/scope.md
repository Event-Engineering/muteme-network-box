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
- **Power for the MuteMe:** the USB-C port has power when the board runs from PoE alone (checked on
  the real board), so the MuteMe can run from it.

## Enclosure

OpenSCAD, parametric: [enclosure/muteme-box.scad](../enclosure/muteme-box.scad).

- FDM, PETG. About 80 x 28 x 32 mm; the flange makes it 52 mm across.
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
  plugged in. The board is held whatever the module's height. The back half's walls are cut back
  around the screws, so M2 nuts and ordinary screw heads clear them.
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
| PCB | 73.0 x 21.0 x 1.6 mm | Measured (drawing says 72.8 long) |
| Hole pattern | 54.15 x 18.25 mm, first column 1.58 mm from the far (antenna) end | Waveshare drawing |
| Hole size | M2 | The kit comes with M2 screws |
| PoE module | 18.5 to 19 mm off the board in total, no wider than the PCB | Measured; the cavity allows 20 |
| RJ45 | 16.4 wide x 13.0 high | Measured |
| USB side | tallest part about 3.4 mm | Measured; the case allows 5.6, set by the USB plug |
| USB-C adapter's plug moulding | 11.0 x 6.7 mm | Measured |
| Ports | centred across the board | Checked |
| ACT/LINK LEDs | 17.78 mm apart, about 72.2 mm from the far edge | Pitch from the drawing, position measured |
| WS2812 | 59.0 mm from the far edge, 6.0 mm from the LINK-side edge | Measured |
| BOOT/RESET buttons | centred 61.7 mm from the far edge, overhang under 0.7 mm | Measured |
| PoE module gap and PCB thickness | 11 mm, 1.6 mm | Estimated; only used for the assembly view and a depth check |

All of it is a named parameter at the top of the .scad file.

## Firmware

Under `firmware/`: ESP-IDF, built with PlatformIO. ESP-IDF because Espressif's USB HID host driver is
written for it, and Ethernet, the web server, saved settings and network updates come with it. Logic
that needs no hardware (colours, touch, the Satellite protocol) is in `firmware/lib/core` and is
tested on the PC.

### Behaviour

- **Surface:** registers with Companion's Satellite API (TCP 16622) as a surface with one key. It exists
  in Companion only while a MuteMe is plugged in. Its id comes from the board's MAC address.
- **LED:** follows the key's colour, rounded to the MuteMe's eight colours the same way as the plugin.
- **When Companion doesn't have the surface** (unreachable, not set, or still connecting after power-up):
  the MuteMe is off (default), steady or flashing once a second, in a colour chosen on the page.
- **Identify:** a tick box in the surface's settings in Companion, as in the plugin, and a button on the
  page that flashes the MuteMe and the STATUS light white for 10 s. The STATUS light finds the box
  itself, even without a MuteMe.
- **Name:** set on the page. Shown as the page's heading and sent to Companion as the surface's product
  name, so boxes can be told apart; changing it reconnects to Companion at once. It is also the network
  host name (`muteme-<name>`), from the next restart.
- **Settings:** a web page on the box, for all of the above and the Companion address.
- **Status:** the page shows the network (address and how it was got, mask, gateway, host name, MAC, link
  speed) and Companion and the MuteMe (why Companion isn't connected, how long it has been, reconnects,
  the MuteMe's model, the button live, the LED's colour), plus uptime, firmware and why the box last
  started: power on, crash, watchdog, brownout, or a restart it made itself (update, address change,
  network reset, the page's Restart button).
- **Brightness:** for a dark room, the STATUS light can be normal, dim (a quarter) or off, and the MuteMe
  normal or dim. Identify is always full brightness. The ACT and LINK LEDs are wired to the W5500 and
  can't be dimmed.
- **Box address:** DHCP or static, chosen on the page; static is used whether or not DHCP is there.
  Changing it restarts the box. With a static gateway, name lookups go to the gateway. In DHCP mode,
  with no answer within 30 s of the cable going in, it uses 192.168.0.100/24. On that fallback it looks
  for DHCP again once a minute for up to 15 s, but only while Companion isn't connected and the page
  hasn't been used for 2 minutes, as looking drops the fallback address. Two boxes on the fallback
  would clash, so set those up one at a time.
- **Network reset:** hold the MuteMe for 10 s, starting within 30 s of it appearing after power-up, or
  hold BOOT for 5 s while the box is running. Either sets DHCP, flashes the MuteMe white and restarts; the
  Companion address is kept. The MuteMe hold also presses the Companion button. (BOOT held during
  power-up puts the chip in download mode instead.)
- **Updates:** over the web page. New firmware that restarts before getting a network address is replaced by
  the previous one. Like the rest of the page there is no password, so anyone on the network can do it.
- **Restart:** a button on the page.
- **STATUS light:** white starting, red no cable, amber waiting for an address, blue on the network,
  green when Companion has the surface (so not without a MuteMe), flashing red a part failed. Red, green, blue at power-up is a lamp test.

### Stages

1. [x] Board, Ethernet with DHCP, STATUS light, and a web page showing the status and the log.
2. [x] MuteMe over USB: touch and LED. The port is now a USB host, so there are no COM-port logs.
3. [x] Companion: surface, press, colour, identify, reconnect. Its address is set on the web page.
4. [x] Box address (DHCP or static), the fallback without DHCP and the network reset. Static and the
   MuteMe reset are tried on the box. Not yet tried: the fallback (no network without DHCP to hand) and
   the BOOT reset (the board is in its case).
5. [x] The other settings: name, LED when Companion doesn't have the surface, identify button on the page.
   Tried on the box.
6. [x] Updates over the network (brought forward, so the MuteMe can stay plugged in during development).
7. [x] Page: restyled, the status card, Restart and brightness. Tried on the box.
8. [ ] Bonjour: announce the box so Companion's Discover list can set it up, find Companion, and a
   `.local` name for the page.

### MuteMe facts (an Original, 20a0:42da, on the box)

- LED: a SET_REPORT control request, output report, ID 0, one byte. The plugin's leading 0x00 is the ID.
  Bits 0 to 2 are red, green and blue; 0x10 dims it (not used by the plugin, seen working).
- From a cold start it showed up after about 6 s, following a failed first attempt at 0.6 s; after a
  restart that keeps it powered, 0.4 s. Possibly its own bootloader waiting. So the network reset's
  "shortly after power-up" has to count from when the MuteMe appears, not from power-up.

### Board facts

| Item | Value | Source |
| --- | --- | --- |
| Chip | ESP32-S3 rev 0.2, 16 MB quad flash, 8 MB PSRAM (unused) | Read from the board |
| USB-C | The S3's own USB; shows up as a COM port for flashing and logs | Read from the board |
| W5500 | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Waveshare's wiki |
| ACT/LINK LEDs | W5500 ACTLED and LINKLED, each through 600R to the LED and on to ground, so lit when the pin is high. The W5500 pulls them low for activity and link, so both read backwards: LINK lit means no link, ACT goes dark with traffic | Schematic; seen on the box |
| RGB LED | GPIO21 | Waveshare's demo |

## Steps

1. [x] Pick the board.
2. [x] Repo and scope doc.
3. [x] First enclosure draft from the drawing and estimates.
4. [x] Measure the real board (with PoE module fitted) and update the parameters.
5. [ ] Test print, check fit of board, cables and lid.
6. [ ] Firmware: see the stages above.

## Open questions

- Reset/boot: the buttons push sideways from the board's long edges, about 7 mm in from the case
  wall, so a pin-hole would need a printed plunger. Worth it, or network updates only?
- The WS2812 is labelled IO26 on the board, but Waveshare's demo drives it from GPIO21. Confirmed:
  GPIO21 it is.
- PC USB and PoE together: Waveshare doesn't say whether it's safe. Until that's checked on the
  schematic, take the PoE module off when flashing.
- PoE module isolation: not confirmed from Waveshare's spec.
