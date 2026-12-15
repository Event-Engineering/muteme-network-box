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

## Conventions

- UK English. Log strings ASCII-only.
