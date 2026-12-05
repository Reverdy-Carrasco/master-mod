# master mod v4 — SVG update for the SHIFT dim

Short, concrete: what to add to `svg-kit/master-custom.svg`, how to regenerate
`master.svg.make`, how to rebuild the pack on Bootcamp.

## Why

v4 wakes `master_mod_frame` and drives the following mechanism:

- when SHIFT is held on the Master page, the DRIVE and RELEASE visuals look
  muted (dim stroke instead of vivid stroke);
- when SHIFT is released, they go back to vivid.

The dim colours come straight from the unit's `content/display/palette.svg`:

| What | Vivid stroke | Muted stroke |
|---|---|---|
| Blue encoder (DRIVE value) | `darkblue`   `#2B4261` | `offblue`  `#0E1C26` |
| Ochre encoder (RELEASE value) | `brown_1_` `#8A653C` | `offbrown` `#29221D` |

These are the exact two pairs the stock firmware swaps between on the mixer
page when a track is muted with SHIFT+T1 / SHIFT+T2. No colour of our own, no
reverse: we copy-paste the palette names.

The mechanism uses `op1f_show` (the only runtime visibility control the base
exposes — it has no runtime fill setter, which is why we need two
pre-baked variants). The frame function toggles two parallel groups per
encoder, by id.

## What to add to `svg-kit/master-custom.svg`

Four groups, by id, that the frame function will toggle:

- `shift_vivid_blue`  — everything that should be visible on the blue encoder side (DRIVE) while SHIFT is **not** held. Contains the vivid-stroke paths.
- `shift_muted_blue`  — the same visual, same geometry, with dim stroke. Visible while SHIFT **is** held.
- `shift_vivid_ochre` — same for the ochre encoder (RELEASE), vivid.
- `shift_muted_ochre` — same for the ochre encoder (RELEASE), dim.

Practical structure, kept identical on both sides of a pair:

```xml
<!-- Blue encoder (DRIVE) -->
<g id="shift_vivid_blue">
  <!-- every vivid-stroke element you want to dim on SHIFT: label, decoration,
       any stroked path tied to the DRIVE value's identity. Use stroke="#2B4261"
       (darkblue) throughout. -->
</g>
<g id="shift_muted_blue">
  <!-- bit-for-bit copies of the same shapes at the same coordinates, but with
       stroke="#0E1C26" (offblue). -->
</g>

<!-- Ochre encoder (RELEASE) -->
<g id="shift_vivid_ochre">
  <!-- stroke="#8A653C" (brown_1_) throughout. -->
</g>
<g id="shift_muted_ochre">
  <!-- stroke="#29221D" (offbrown) throughout. -->
</g>
```

Three practical points:

1. **Document order**: put the vivid groups **after** the muted groups so that,
   while the frame function hasn't run yet (the very first frame after the page
   opens), the vivid version wins visually and nothing flashes dim on load.
2. **What to put inside each pair**: the simplest and safest is to dim things
   the firmware does **not** rewrite each frame — the DRIVE / RELEASE labels
   (the words, not the live numbers), the little colour bar under the knob if
   you have one, any decorative stroke that carries the identity colour. Adding
   the dynamic numeric digits to the pair is possible but needs care (the base
   has no API to read back what text the firmware wrote into a placeholder, so
   you'd have to mirror the value yourself); leave it out for v4 if the goal is
   just the SHIFT cue.
3. **Don't move / rename** any node id that already exists in the current
   master-custom.svg. The firmware looks the encoder-value placeholders up by
   the stock names, and master mod's whole picture mechanism relies on that.

## Regenerate the picture `.make` on Bootcamp

In your `open-field` checkout at the release that targets firmware 1.7.3:

```powershell
python svg-kit\make_builder.py svg-kit\master-stock.svg svg-kit\master-custom.svg master.svg examples\master-mod\master.svg.make
```

(`signalflow.svg.make` is unchanged in v4 — don't regenerate it.)

## Rebuild the pack

Same recipe as v3, with the version bumped (already done in `recipe.json`):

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

## Install and try

Drop the new `out/master mod.pack` into `user/pk/` of the Field, reboot.

- Master page, SHIFT **not** held → vivid DRIVE and RELEASE visuals, exactly like v3.
- Master page, SHIFT held → DRIVE and RELEASE visuals go to the palette's
  muted tone (same visual grammar as a muted mixer track).
- SHIFT+blue, SHIFT+ochre: still do nothing, as in v3 (the dim is the cue).
- SHIFT+grey, SHIFT+red: still link L and R, as in v3.
- Any other page / screen: unchanged, strictly stock.

## If the dim doesn't show up

Three honest failure modes to check:

1. The pack loads but nothing dims on SHIFT → the frame-function symbols are
   there but the picture doesn't carry the four groups yet (or they're named
   differently). `op1f_node` returns 0 on each lookup and `master_mod_frame`
   silently does nothing. Check the ids in `svg-kit/master-custom.svg` and
   regenerate `master.svg.make`.
2. The pack is rejected at boot → check the log for `wants:
   op1f_level_2 not found` or similar. If so the build3 step was against the
   wrong toolchain; rebuild against the same open-field release as v3.
3. The pack loads, dim fires, but the vivid version keeps showing underneath →
   the two groups aren't at the same geometry, or the vivid group is drawn
   **before** the muted one (fix document order as described above).

## v3 fallback

If anything goes wrong in testing, delete `out/master mod.pack` from `user/pk/`,
drop the v3 `out/master mod.pack` (`sha256 421aea3a…`, 3656 bytes, from
`main`) in its place, reboot. Nothing was pushed to `main`; the v4 branch stays
private to your checkout and GitHub until you say otherwise.
