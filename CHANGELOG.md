# Changelog

All notable changes to this recipe. Dates are `YYYY-MM-DD`.

## 1.0.1 — 2026-12-27

Nothing changes in the recipe: only the documentation does. Coming from 1.0.0, there is nothing to do.

### Changed

- **It has been played with a controller on a Series X too**, and it runs very well. It was only a minute: opening a save, going into the
  next room, and the pause. The README used to say that it had only been driven there from a computer.
- What is still to be tried is in [issue 2](https://github.com/jajdp/supermetroid-rebirth-xbox/issues/2).

## 1.0.0 — 2026-12-27

First release, for Super Metroid: Rebirth 2.1.8.

### Included

- `patches/01-xbox-support.patch`: the support for the Xbox of sjb9999/xbox-engine-test, moved from Godot 4.7.1 to the 4.7.2 of this
  game's author.
- `patches/02-rebirth.patch` and `src/`: what this game needed on top of it. The assets in a single file, the shaders ready on every
  start, coming back to the room you left, opening again if the console takes the GPU away, the console's keyboard, and a frame counter.
- `tools/`: from an empty folder to a signed package, with no path to edit.
- `package/Package.appxmanifest`, and documentation in English and Spanish.

### Verified before release

- The whole guide, from an empty folder, copying its commands one by one: from the download to a new game on a Series S, with the seed
  and an update on the way. What is done in the console's portal was done with the same requests its page sends, not from a browser.
- The engine that comes out has, function by function, the same code as the one that was played on that console.
- A save brought from the PC, going out to Home and coming back to the same room, and updating without losing the save, the settings or
  the assets.
- **Not verified:** see the list in [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md#how-this-was-verified).
