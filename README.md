# master mod

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3). It puts the master's **L and R faders after the compressor**, and rearranges the Master page to match.

## Without and with the pack

| | Without | With `master mod` |
|---|---|---|
| **Master page** | ![Stock Master page: faders on the left in blue and ochre, DRIVE and RELEASE on the right](docs/images/master-stock.png) | ![Master page with the pack: DRIVE in blue and RELEASE in ochre on the left, faders on the right in grey and red](docs/images/master-pack.png) |
| **SHIFT held** | ![Stock Master page with SHIFT held: only SHIFT LOCK lights up](docs/images/shift-stock.png) | ![Master page with the pack and SHIFT held: the DRIVE and RELEASE digits are dimmed](docs/images/shift-pack.png) |
| **Signal flow** (SHIFT + mixer) | ![Stock signal flow: master faders in blue and ochre](docs/images/signal-flow-stock.png) | ![Signal flow with the pack: master faders in grey and red](docs/images/signal-flow-pack.png) |

*Version 8, captured in the op1emu emulator. The captures with the pack also have sidechain installed.*

## What it changes

**Sound.** L and R set the level of each side after the master compressor, instead of before it. Threshold, ratio, attack and release stay as stock.

**Encoders, on the Master page**

| Encoder | Without | With | Click |
|---|---|---|---|
| Blue | L | **DRIVE** | DRIVE to its default, and back |
| Ochre | R | **RELEASE** | L, R and DRIVE to their defaults, and back |
| Grey | DRIVE | **L** | L to its default, and back |
| Red | RELEASE | **R** | R to its default, and back |

**Clicks.** Without the pack, clicking an encoder does nothing on the Master page. With it, a click works as on the EQ page: the value goes to its default, and a second click brings it back. One encoder does it for several values at once: red on the EQ page, ochre here.

**With SHIFT held**

- **Grey or red**, turn or click: L and R together. On the EQ page, clicks with SHIFT do nothing: this one is an addition.
- **Blue or ochre**, turn or click: nothing, which is why DRIVE and RELEASE dim while SHIFT is held.

The other mixer pages work as stock.

## Install

1. Install [open-field](https://lap0573.github.io/open-field) on your Field.
2. Copy [`out/master mod.pack`](out/master%20mod.pack) into `user/pk/`.
3. Restart.

To remove it, delete the file and restart. If the unit does not start, hold **Help** at start-up: it starts without any pack.

## With other packs

It works beside **sidechain** and **8 tracks**, alone or together: their signal-flow page stays, with the colours of `master mod` on the master's faders.

## Build

In a clone of open-field with its [toolchain](https://github.com/LaP0573/open-field/blob/main/docs/build.md), copy `examples/master-mod` into `examples/`, then:

```
python3 -I tools/table_build.py --profile examples/master-mod/profile.json --all
python3 -I tools/pack_build.py card     --recipe examples/master-mod/recipe.json --out examples/master-mod/master-mod_card.s
python3 -I tools/pack_build.py pictures --recipe examples/master-mod/recipe.json --out examples/master-mod/master-mod_pictures.s
python3 -I tools/pack_build.py build3   --recipe examples/master-mod/recipe.json --profile examples/master-mod/profile.json --out "out/master mod.pack"
```

Keep the `.make` files with LF line endings. With CRLF (the Windows default in Git), the pack builds but the unit crashes at start-up.

## Versions

- **8**: DRIVE and RELEASE dim while SHIFT is held. The signal-flow colours now work with sidechain and 8 tracks.
- **3**: encoder clicks on the Master page.
- **1**: first release.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field) by LaP0573.
