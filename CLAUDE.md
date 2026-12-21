# MuteMe network box

Hardware for a PoE box that puts a MuteMe on the network for Bitfocus Companion. The Companion
plugin is the sibling repo `companion-surface-muteme`. Scope and decisions: [docs/scope.md](docs/scope.md).

## Enclosure

- OpenSCAD (Nightly at `C:\Program Files\OpenSCAD (Nightly)`). Source: `enclosure/muteme-box.scad`.
- Check: `.\scripts\render.ps1` renders the back and front halves with `--hardwarnings` and fails
  unless each is a clean solid with its expected number of through-holes (listed in the script;
  update it when a feature adds or removes a hole), or the assembled halves and PCB overlap
  (`part="clash"` shows where). STLs go to `out/` (git-ignored).
- Values marked `MEASURE` are estimates; keep the table in docs/scope.md in step with them.
- FDM, PETG. Both halves must print without supports: back flange-down, front face-down.
- The board's faces are the RJ45 side and the USB side. Never call either one "top".

## Firmware

- ESP-IDF through PlatformIO, in `firmware/`; run these from there.
  - Test: `pio test -e native` (Unity, as PlatformIO runs it on the PC without a board). Needs a g++ on PATH.
  - Build: `pio run -e box`. Flash: `pio run -e box -t upload --upload-port COM3` (its port on
    Matt's PC; `pio device list` shows it as USB VID:PID 303A:1001). Once the
    firmware is running it owns the USB port, so hold BOOT and tap RESET first.
  - Update over the network: `curl -H "X-MuteMe-Box: 1" --data-binary "@.pio/build/box/firmware.bin" http://<box>/update`.
  - Log: the box's web page.
- Logic that needs no hardware goes in `firmware/lib/core`, with tests. `firmware/src` is hardware only.
- `sdkconfig.box` is generated. Change `sdkconfig.defaults`, then delete `sdkconfig.box` so it takes effect.
- The Satellite API's source of truth is `satellite-protocol/` in bitfocus/companion.
- Behaviour, stages and board facts: the Firmware section of docs/scope.md.

## Conventions

- UK English. Log strings ASCII-only.
- The box is for technical users. Keep page copy terse: state what happens, don't explain networking.
