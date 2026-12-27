# Notice

*(Español: [NOTICE.es.md](NOTICE.es.md))*

## Not affiliated

Unofficial, noncommercial fan project. **Not affiliated with, endorsed by or connected to** Nintendo, Microsoft, or the authors of the
projects it builds on. *Super Metroid*, *Metroid*, *Super Nintendo*, *Xbox* and all related names and marks belong to their respective
owners. Nothing here is for sale.

## What this repository does not distribute

No ROM. No extracted assets. No built binary or package. No save data. No package images: the ones used on the consoles show
artwork that is not ours. No signing certificate, and no thumbprint of one. The `.gitignore` blocks all of it by extension.

The scripts download the other projects from where their authors publish them, on your PC, when you run them. The game, as its author
publishes it, brings nothing of *Super Metroid*'s either, no pictures and no sound: they come out of your ROM, on your PC. The ROM is
yours, and never travels through here.

## What it does contain of other people's work

| | Lines | What it is | License |
|---|---|---|---|
| `patches/01-xbox-support.patch` | 5,665 added and 145 taken away, in 45 files, and the 1,357 around them | The support for the Xbox of [sjb9999/xbox-engine-test](https://github.com/sjb9999/xbox-engine-test), which starts from [a-zhirnov/godot-xbox](https://github.com/a-zhirnov/godot-xbox). The lines around are Godot's. Ours is only having moved it from Godot 4.7.1 to 4.7.2, and leaving out what this build does not use | MIT |
| `patches/02-rebirth.patch` | 14 taken away, and 478 around ours | Of that support and of Godot. The 1,380 it adds are ours | MIT |
| `patches/LICENSE-Godot.txt` | 20 | Godot's license, which is also the one of the two projects above | MIT |
| From the game | **0** | [MrJackSpade/SuperMetroidDecomp](https://github.com/MrJackSpade/SuperMetroidDecomp) has no license at all, so nothing of it is copied. `src/uwp_resume.cpp` calls some of its parts by their names | — |

The rest is ours: `src/`, the scripts, the manifest and the documentation.

## The package you build is yours, and only yours

It has the whole game inside, whose author has given it no license to be handed around, and pieces of many others, each with its own. Do
not hand it over to anyone. Nor `assets.zip`, which comes out of your ROM.

## Takedown

Write to **jajdpmail@gmail.com** and it comes down. No argument, no delay.
