# master mod v4 — SHIFT dim of the DRIVE and RELEASE labels

`master.svg.make` on this branch already carries the four SVG groups that the
v4 frame function toggles. Nothing to edit by hand before building.

## What the picture now carries

Two parallel pairs of SVG groups, in document order (muted first so the vivid
paths draw on top for the one frame before `master_mod_frame` runs for the
first time):

| id | role | strokes |
|---|---|---|
| `shift_muted_ochre` | copy of the RELEASE label | `#29221D` (palette `offbrown`) |
| `shift_vivid_ochre` | the original `textreleaseknob` group | `#8A653C` (palette `brown_1_`) |
| `shift_muted_blue`  | copy of the DRIVE label   | `#0E1C26` (palette `offblue`) |
| `shift_vivid_blue`  | the original `textdriveknob_…` group | `#4878A8` (palette blue tone) |

The four groups wrap only the `textdriveknob_…` and `textreleaseknob` label
glyphs — they are the only places where the DRIVE / RELEASE colours appear in
master-custom.svg, so wrapping them is the full scope of the dim. The dynamic
value digits that the firmware draws on the Master page stay untouched and
keep updating; what dims under SHIFT is the knob-side label (the small "3"
and "2" glyphs next to each knob), which is exactly the visual grammar the
stock firmware uses on the mixer page for muted tracks.

## Behaviour

- Master page, SHIFT not held → the DRIVE and RELEASE labels are vivid, same
  colours as v3.
- Master page, SHIFT held → the two labels drop to the palette's `offblue` /
  `offbrown` stroke. The L and R labels (gray and red in our remap) stay
  bright, because SHIFT+gray and SHIFT+red still do something (link L and R).
- SHIFT+blue and SHIFT+ochre: still inert, as in v3. The dim is the visual
  cue for that.
- Dynamic DRIVE / RELEASE value digits: unchanged. They keep tracking the
  value as the encoder turns, whatever the SHIFT state. Since turning blue /
  ochre with SHIFT does nothing, the live value doesn't drift away from what
  the muted-label area shows.

## Rebuild on Bootcamp

Same sequence as v3, with the new `.make` already in place:

```powershell
python -I tools\table_build.py --profile examples\master-mod\profile.json --all
python -I tools\pack_build.py pictures --recipe examples\master-mod\recipe.json --out examples\master-mod\master-mod_pictures.s
python -I tools\pack_build.py card     --recipe examples\master-mod\recipe.json --out examples\master-mod\master-mod_card.s
del "out\master mod.pack"
python -I tools\pack_build.py build3   --recipe examples\master-mod\recipe.json --profile profiles\op1f-1.7.3.json --out "out\master mod.pack"
python -I tools\pack_build.py check    --pack "out\master mod.pack"
```

Expected `check` output:

- `format: 3`
- `name: master mod`
- `version: 4`
- `stock changes: 14` (same places as v3, unchanged)
- `works with: sidechain (interface 2)`
- `wants: op1f_level_2, op1f_duck_screen (optional)`

## How `master.svg.make` was built

The custom SVG was produced by the Python script `svg-kit/make_builder.py`
from the master-mod repo (same approach as v3): `difflib.SequenceMatcher` over
stock vs custom, writing a P2 `.make` with `c` (copy from stock) and `a`
(literal bytes of ours) commands. Validated with open-field's own
`tools/picture_make.py check` — exit 0 — and by round-tripping through
`tools/picture_make.py make` against the stock `master.svg` to confirm the
reconstructed picture matches the custom SVG byte-for-byte.

If you ever need to regenerate from a modified custom SVG, the same logic
runs here:

```powershell
python svg-kit\make_builder.py svg-kit\master-stock.svg svg-kit\master-custom.svg master.svg examples\master-mod\master.svg.make
```

## Install and try

Drop the new `out\master mod.pack` into `user/pk/` of the Field, reboot.

If anything looks off visually (double labels drawn, dim not showing, flash
on page open), delete the pack, drop the v3 `out\master mod.pack` (from
`main`, sha256 `421aea3a…`, 3656 bytes) back in its place, reboot. `main`
is intact.
