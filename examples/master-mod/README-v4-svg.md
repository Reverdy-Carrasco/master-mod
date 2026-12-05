# master mod v5 (ex v4.1) — SHIFT dim of the DRIVE and RELEASE knob labels

`master.svg.make` on this branch already carries the two new top-level groups
that `master_mod_frame` toggles. Nothing to edit by hand before building.

## What the picture now carries

The custom master.svg keeps the stock `textreleaseknob` and `textdriveknob_…`
groups exactly where the stock has them — direct children of `<svg>`, in the
same document order. Two new top-level siblings are added right after them:

| id | kind | strokes |
|---|---|---|
| `textreleaseknob`  | stock (preserved) | `#8A653C` (palette `brown_1_`) |
| `textdriveknob_…`  | stock (preserved) | blue tone matching the stock |
| `shift_muted_ochre` | new sibling, copy of the RELEASE label | `#29221D` (palette `offbrown`) |
| `shift_muted_blue`  | new sibling, copy of the DRIVE label   | `#0E1C26` (palette `offblue`) |

`master_mod_frame` looks all four up through `op1f_node` on the Master page's
document and toggles visibility: when SHIFT is held, the stock vivid pair is
hidden and the new muted pair is shown; released, the other way round.

## Why this is v4.1 / v5 and not just v4

v4 wrapped the stock `textreleaseknob` and `textdriveknob_…` inside new
`shift_vivid_*` groups to pair them neatly with their muted twins. This moved
the two stock knob groups out of the SVG's top level. The firmware appears to
look those ids up with a non-recursive first_node scan on the root, hit a
null return, and crashed in rapidxml (`../te-agg/.../rapidxml.hpp:1413`) as
soon as the Master page loaded for the first time.

v4.1 keeps the stock groups at top level untouched and only adds two new
siblings. The firmware's lookup still finds them where it expects.

## Behaviour

- Master page, SHIFT not held → vivid labels (stock), same as v3.
- Master page, SHIFT held → vivid labels hidden, muted labels shown
  (palette `offblue` / `offbrown`). Same visual grammar as a muted mixer
  track.
- SHIFT+blue, SHIFT+ochre: still inert, as in v3. The dim is the cue for
  that.
- SHIFT+gray, SHIFT+red: still link L and R, as in v3.
- Dynamic DRIVE / RELEASE value digits the firmware draws: unchanged.

## Rebuild on Bootcamp

Same sequence as v3, with the new `.make` already in place and version bumped:

```powershell
python -I tools\table_build.py --profile examples\master-mod\profile.json --all
python -I tools\pack_build.py pictures --recipe examples\master-mod\recipe.json --out examples\master-mod\master-mod_pictures.s
python -I tools\pack_build.py card     --recipe examples\master-mod\recipe.json --out examples\master-mod\master-mod_card.s
if (Test-Path "out\master mod.pack") { Remove-Item "out\master mod.pack" }
python -I tools\pack_build.py build3   --recipe examples\master-mod\recipe.json --profile profiles\op1f-1.7.3.json --out "out\master mod.pack"
python -I tools\pack_build.py check    --pack "out\master mod.pack"
```

Expected `check` output:

- `format: 3`
- `name: master mod`
- `version: 5`
- `stock changes: 14` (same places as v3, unchanged)
- `works with: sidechain (interface 2)`
- `wants: op1f_level_2, op1f_duck_screen (optional)`

## Install and try

Drop the new `out\master mod.pack` into `user/pk/` of the Field, reboot.

If anything looks off visually, delete the pack, drop the v3
`out\master mod.pack` (from `main`, sha256 `421aea3a…`, 3656 bytes) back in
its place, reboot. `main` is intact.

**If the Field crashes again at the same rapidxml spot** — that would mean
the top-level lookup hypothesis is wrong, hold Help at boot to recover, then
tell me and we'll look at a different root cause (possibly the muted twin's
content pattern rather than its position).
