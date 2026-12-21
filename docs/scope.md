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

- FDM, PETG. About 81 x 28 x 32 mm; the flange makes it 52 mm across.
- Two halves that sandwich the board, split on the plane of the board's RJ45-side surface. The
  board's faces are the "RJ45 side" (RJ45, PoE module, ESP32) and the "USB side" (USB-C, SD
  slot, ACT/LINK LEDs, WS2812); neither is "top".
- Mounted RJ45 side to the wall, so the LEDs face out.
- Back half (against the wall): deep enough for the RJ45 and PoE module. Chamfered wall flange
  with four countersunk holes for 4 mm screws (`ears = false` leaves it off and chamfers the back edge to match the front). A lip around its rim locates the front half.
- Front half: chamfered shell. The board sits on four standoffs, for M1.6 screws, on its inside. Light pipes
  (unprinted 1.75 mm clear filament in 1.95 mm bores) bring the ACT, LINK and WS2812 (status)
  LEDs to the face. Face artwork as on the Plum case: "MuteMe" in Oxanium SemiBold, and icons by the
  LEDs (heartbeat for the status light, as on the Plum; up and down arrows for ACT; "!" for LINK, which the W5500 lights when there is no link), and BOOT and RESET over the button flexures. Each icon sits inboard of its pipe (towards the centreline), so they don't read as part of the button labels. Icons are 4.4 mm and the button labels 3.4 mm (3.4 and 2.6 printed too small). It's
  debossed 0.6 mm, and `part = "inlay"` exports the same shapes to fill it in a second colour.
  `face_labels = false` leaves the face plain for quick test prints.
- Nothing beside the board but wall (0.5 mm clearance), so the case is only as wide as the board.
- Board fixing: into the front half's standoffs. Two M1.6 x 6 at the far end; at the socket end two
  M1.6 x 20 (from the kit) go through the PoE module, the spacer and the board. The standoffs run into the walls, and the
  lip has gaps for them. The back half's walls are cut back
  around the screws, so the screw heads clear them.
- Spacer: printed, U-shaped, 14 mm tall, between the board and the PoE module. The module only has
  holes over the socket-end pair. The cross-piece goes on the far-end side of the PoE header, where
  there's 1.5 to 2 mm before the magnetics.
- Locating the halves lengthways: the long stretches of lip fit between the standoff blocks with 0.1 mm
  to spare at each end.
- Module's antenna end: two posts on the back half's floor, 33 mm from the socket-end holes, each with
  a 1.4 mm peg that goes into the module's hole (M1.6 clearance) as the case closes.
- Case fixing: the back half snaps on. A 0.7 mm bead along the outside of its lip clicks into a
  groove in the front half's wall, along both long sides. It skips the stiff corners and both ends,
  and stops at the second pair of standoffs to leave the walls from there on free for the button
  flexures. The connector end is held by the standoff keys and the board screws. The groove sits slightly high to pull the halves
  together. (First print: a 0.4 mm bead with 0.15 mm fit was far too loose.) The walls bow along the print layers, not
  across them. (Snap arms were tried first: printed upright, they would split between layers.) A
  notch at the far end takes a screwdriver to open it. No case screws.
- BOOT/RESET: the buttons push sideways from the board's long edges (BOOT on the ACT side). With
  `btn_flex` on, each side wall of the front half has a springy arm, 1 mm thick and about 12 mm long, rooted
  near the connector end and free at the standoff block, so it bends along the print layers. A nub
  on its inside sits 0.3 mm off the button at rest; a shallow dimple outside marks where to press. Face
  down, the arm's first layer would hang off its root (a 45-degree slot doesn't help: it either fuses
  or hangs), so a 0.6 mm breakaway tie joins its free end to the wall across a flat 0.8 mm slot, and
  that layer bridges instead. **Cut both ties with a knife after printing.** With `btn_flex` off the
  walls are plain, relieved around the buttons; the back half is the same either way. BOOT is how
  the network reset works in the case, and BOOT plus RESET is the only USB recovery, since the port
  is a USB host.
- Ports: the RJ45 window is in the back half and the USB-C window in the front half; they meet at
  the split line. The USB side is a recess shaped to the plug's moulding, which has to sink into the
  wall to reach the socket, with a 0.8 mm skin at the bottom and a slot in it for the socket. The
  slot is open at the split, so nothing has to bridge when printed. The RJ45's face comes to
  about the end wall's inner face, so it sits in a 0.4 mm pocket there and the window through the
  wall is smaller than its face: 1 mm up from its bottom edge, and across, the same width as the
  USB recess, so the two openings and their chamfers meet flush at the split. You see the
  connector's face, not past it. Both
  openings have a 0.6 mm chamfer on the outside. Printed and checked: no sight line past the
  RJ45, the plug and latch clear, the chamfers meet flush and the 11 mm adapter seats.
- No vents. Heat from the PoE module and ESP32 is around 1 W; revisit if it runs warm.
- `scripts/render.ps1` checks each half is a clean solid with the expected number of
  through-holes, that the halves and PCB don't overlap when assembled, and that the snap bead catches.

### Dimensions: where they come from

| Item | Value | Source |
| --- | --- | --- |
| PCB | 73.0 x 21.0 x 1.6 mm | Measured (drawing says 72.8 long) |
| Hole pattern | 54.15 x 18.25 mm, first column 1.58 mm from the far (antenna) end | Waveshare drawing |
| Hole size | M1.6 | The kit's screws are M1.6; 1.4 mm pilots in the standoffs, 2.3 mm through the spacer |
| PoE module | 18.5 to 19 mm off the board in total, no wider than the PCB | Measured; the cavity allows 20 |
| PoE header pins (USB side) | 14 mm wide, centred, in line with the second hole column | Measured; those standoffs have flats to clear them |
| RJ45 | 16.4 wide x 13.0 high | Measured |
| USB side | tallest part about 3.4 mm | Measured; the case allows 5.6, set by the USB plug |
| USB-C adapter's plug moulding | 11.0 x 6.7 mm | Measured; the recess allows 14 mm wide, for other adapters |
| Ports | centred across the board | Checked |
| ACT/LINK LEDs | 17.78 mm apart, about 72.2 mm from the far edge | Pitch from the drawing, position measured |
| WS2812 | 59.0 mm from the far edge, 6.0 mm from the LINK-side edge | Measured |
| BOOT/RESET buttons | centred 61.7 mm from the far edge, overhang under 0.7 mm | Measured; the actuator's height off the board (1.4) is assumed, but works on the printed case |
| PoE module gap | 14 mm | Measured; sets the spacer's height |
| PoE module's antenna-end holes | 33 mm from the socket-end pair, same 18.25 mm pitch, about 1.8 mm | Measured; M1.6 clearance |
| PoE module PCB thickness | 1.6 mm | Estimated; sets the peg posts' height, with 0.3 mm to spare |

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
  page that flashes the MuteMe and the status light white for 10 s. The status light finds the box
  itself, even without a MuteMe.
- **Name:** set on the page. Shown as the page's heading and sent to Companion as the surface's product
  name, so boxes can be told apart; changing it reconnects to Companion at once. It is also the network
  host name (`muteme-<name>`), from the next restart.
- **Settings:** a web page on the box, for all of the above and the Companion address.
- **Status:** the page shows the network (address and how it was got, mask, gateway, host name, MAC, link
  speed) and Companion and the MuteMe (why Companion isn't connected, how long it has been, reconnects,
  the MuteMe's model, the button live, touches since start, the LED's colour, and the surface ID Companion
  lists), plus uptime, firmware and why the box last started: power on, crash, watchdog, brownout, or a
  restart it made itself (update, address change, network reset, settings reset, the page's Restart button).
  The touch count, set against what Companion saw, shows whether a missed touch was lost before the box.
- **Log:** on the page, with the time of day on each line: from NTP when the box has it (a server DHCP
  names, else `pool.ntp.org`), otherwise from the browser's clock. The box keeps the last 16 KB, about 250
  touches' worth; Save log in the page's menu downloads what the page shows.
- **Brightness:** for a dark room, the status light can be normal, dim (a quarter) or off, and the MuteMe
  normal or dim. Identify is always full brightness. The ACT and LINK LEDs are wired to the W5500 and
  can't be dimmed.
- **Box address:** DHCP or static, chosen on the page; static is used whether or not DHCP is there.
  Changing it restarts the box. With a static gateway, name lookups go to the gateway. In DHCP mode,
  with no answer within 30 s of the cable going in, it gives itself a 169.254.x.x address (checked to
  be free, so several boxes can do it at once), which takes a few seconds more. It keeps that address
  while it goes on asking for DHCP every 4 s, and changes to the DHCP address if one comes. A
  laptop left on DHCP gives itself an address in the same range (Windows takes about a minute), so
  the box opens at its `.local` name with nothing to set. This is lwIP's own DHCP and AutoIP working
  together (`CONFIG_LWIP_AUTOIP`). Tried on two boards: 30.7 s from link to address on a cable straight
  to a PC. One catch on the PC side: if another adapter also has a 169.254.x.x address (an idle
  Tailscale adapter does), Windows may send the traffic there, and the page times out though the name
  resolves. Disable that adapter, or give the PC's network port a fixed 169.254.x.x address.
- **Network reset:** hold the MuteMe for 10 s, starting within 30 s of it appearing after power-up, or
  hold BOOT for 5 s while the box is running. Either sets DHCP, flashes the MuteMe white and restarts; the
  Companion address is kept. The MuteMe hold also presses the Companion button. (BOOT held during
  power-up puts the chip in download mode instead.)
- **Updates:** over the web page. New firmware that restarts before getting a network address is replaced by
  the previous one. Only this project's firmware is accepted: the box reads the chip and project name at the
  start of the upload and refuses anything else (other ESP32-S3 firmware, bootloader.bin) before writing.
  Like the rest of the page there is no password, so anyone on the network can do it.
- **Who the page answers:** only requests addressed to an IP address, the box's host name or its `.local`
  name. Anything else gets a 403, so a web site can't point a name of its own at the box and drive the page
  through someone's browser (DNS rebinding). A name the network's own DNS gives the box is refused too: use
  the address or the `.local` name.
- **Restart:** a button on the page. After any restart it starts (Restart, a rename, Box address, Reset
  all settings, an update), the page waits for the box to go and come back, then reopens where it will
  answer: the new `.local` name or static address, or the same address. Renaming asks to restart, as the
  new host name only takes effect then; nothing else in "This box" needs one.
- **Saving:** a save shows as "Saved ✓" on its button for 2 s; anything more, or an error, is a line under
  the card, so the rows don't reflow.
- **Reset all settings:** in the page's menu, after a confirm. Clears every setting (name, Companion
  address, box address, looks and brightness) and restarts on DHCP. Flashing over USB keeps the settings;
  `pio run -e box -t erase` clears them too.
- **Bonjour:** the page is at `http://muteme-<name>.local`. The box announces itself the way the Companion
  Satellite app does, so it shows in Companion's Surfaces > Discover list, and Setup there sets its
  Companion address (pick the IP: a PC's name may not resolve from the box). The page's Find button lists
  the Companions announcing on the network. Both use the new and the pre-5.2 service names. Two boxes
  with the same name: Bonjour gives the later one `-2` (then `-3`), and its page answers to that name.
  Companion tells them apart by surface ID; give them names.
- **Status light:** white starting, red no cable, amber waiting for an address, blue on the network,
  green when Companion has the surface (so not without a MuteMe), flashing red a part failed. Red, green, blue at power-up is a lamp test.
  Over the network colours: a slow blink (1 s on, 1 s off) with no MuteMe, and off while the MuteMe is
  touched, for at least 150 ms so a tap shows. The page's state dot blinks with no MuteMe too, and a
  "Status light" key under the status card lists every look.

### Stages

1. [x] Board, Ethernet with DHCP, status light, and a web page showing the status and the log.
2. [x] MuteMe over USB: touch and LED. The port is now a USB host, so there are no COM-port logs.
3. [x] Companion: surface, press, colour, identify, reconnect. Its address is set on the web page.
4. [x] Box address (DHCP or static), the self-assigned address without DHCP and the network reset. Static
   and the MuteMe reset are tried on the box. The self-assigned address is tried on a cable straight to a PC. Not yet tried: changing from it to a DHCP address, and
   the BOOT reset (the board is in its case).
5. [x] The other settings: name, LED when Companion doesn't have the surface, identify button on the page.
   Tried on the box.
6. [x] Updates over the network (brought forward, so the MuteMe can stay plugged in during development).
7. [x] Page: restyled, the status card, Restart and brightness. Tried on the box.
8. [x] Bonjour: the `.local` name, Companion's Discover list and Setup, and Find on the page. Tried on the
   box with Companion 5.1.0. Find gets no answer from a Companion on a PC whose Tailscale routes the box's
   subnet; it works with Tailscale off.
9. [x] Page menu (Save log, firmware releases, Reset all settings), touch and no-MuteMe looks on the
   status light, surface ID and touch count, log times from NTP or the browser. Tried on the box: the
   status light, the key, the touch count, Save log, Reset all settings, two boxes with one name and log
   times with NTP. Not yet tried: log times without NTP.

### MuteMe facts (an Original, 20a0:42da, on the box)

- LED: a SET_REPORT control request, output report, ID 0, one byte. The plugin's leading 0x00 is the ID.
  Bits 0 to 2 are red, green and blue; 0x10 dims it (not used by the plugin, seen working).
- From a cold start it showed up after about 6 s, following a failed first attempt at 0.6 s; after a
  restart that keeps it powered, 0.4 s. Possibly its own bootloader waiting. So the network reset's
  "shortly after power-up" has to count from when the MuteMe appears, not from power-up.
- Touch reports: start of touch (0x04, or straight to held), then held (0x01) alternating with idle (0x00)
  about every 40 ms, then released (0x02). Nothing at all while untouched.
- Missed touches: with the page open and fetching the whole 16 KB log every 2 s, about 1 tap in 17 never
  produced a single report from the MuteMe. The same MuteMe on a PC caught 50 of 50. Raising the USB and app
  tasks above the web server didn't help; sending the page only new log lines did (no misses in 50). So
  likely noise on the MuteMe's 5 V or ground from Ethernet traffic bursts upsetting its touch sensing,
  not the firmware. The PoE module also sings (audible whine from its switching supply), which fits a
  supply whose load swings with traffic. Not proven: a powered USB hub between box and MuteMe would settle it.

### Board facts

| Item | Value | Source |
| --- | --- | --- |
| Chip | ESP32-S3 rev 0.2, 16 MB quad flash, 8 MB PSRAM (unused) | Read from the board |
| USB-C | The S3's own USB; shows up as a COM port for flashing and logs | Read from the board |
| W5500 | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Waveshare's wiki |
| ACT/LINK LEDs | W5500 ACTLED and LINKLED, each through 600R to the LED and on to ground, so lit when the pin is high. The W5500 pulls them low for activity and link, so both read backwards: LINK lit means no link, ACT goes dark with traffic | Schematic; seen on the box |
| USB-C VBUS | Wired straight to the PoE module's 5 V (header P2, the net POE_5V/USB VCC), with only 22 uF (C2). The rest of the board takes it through a 1N4148 to VSYS | Schematic |
| RJ45 shell | On its own frame ground (FGND1), joined to the board's ground only through capacitors, about 0.4 uF in all. No DC path. A shielded cable to an earthed switch would hold the box's ground steady for noise | Schematic |
| RGB LED | GPIO21 | Waveshare's demo |

## Steps

1. [x] Pick the board.
2. [x] Repo and scope doc.
3. [x] First enclosure draft from the drawing and estimates.
4. [x] Measure the real board (with PoE module fitted) and update the parameters.
5. [x] Test print, check fit of board, cables and lid.
6. [ ] Firmware: see the stages above.

## Open questions

- Reset/boot: answered with flexure arms in the side walls (see the enclosure section). Printed and
  tried: the bridges print cleanly, the ties cut easily, and both buttons click and release.
- The WS2812 is labelled IO26 on the board, but Waveshare's demo drives it from GPIO21. Confirmed:
  GPIO21 it is.
- PC USB and PoE together: don't. The schematic joins the USB-C port's 5 V straight to the PoE module's 5 V
  output with nothing between them, so the PC's port and the module would drive the same rail. Take the PoE
  module off when flashing over USB. (The module being isolated doesn't change this.)
- PoE module isolation: isolated. Measured on the module's header (pins 1 to 4 are the PoE input, + and - the
  5 V output): open circuit between each output pin and every input pin, both ways. Waveshare publishes no
  datasheet for it. So the box's ground floats relative to earth.
- Missed touches: probably noise on the MuteMe's supply from Ethernet traffic (see MuteMe facts). Try a
  powered USB hub between box and MuteMe; if that cures it, add filtering on the USB 5 V rather than
  relying on keeping traffic low. Easiest: 220 uF low-ESR (10 V or more) across P2, the PoE module's 5 V and
  GND pins, which is the MuteMe's supply directly. USB asks for 120 uF or more on a host port; the board has 22.
  A capacitor only helps if the cause is ripple. With the module isolated, the other candidate is the box's
  ground moving relative to the (earthed) person touching the MuteMe, which no capacitor across 5 V fixes.
  Tell them apart first: tap under heavy traffic with the other hand on the box's ground (the RJ45 or USB-C
  shell). This has to be done where it misses: in the office, on a different PoE switch, the same traffic
  (the 16 KB page every 2 s, status every second) gave 100 of 100 taps. So it depends on the installation,
  most likely the PoE switch or its earthing. It missed on a Ubiquiti US-8-60W (desktop, external 48 V
  brick, so probably floating) and not on a USW-24-POE (rack, internal supply, earthed case). Theory: an
  unearthed PoE source lets the box's ground move against the person touching the MuteMe. To confirm on the
  US-8-60W: hand on the RJ45 shell, then earth the switch's case. If both cure it, the answer is "use an
  earthed PoE source", not a capacitor.
