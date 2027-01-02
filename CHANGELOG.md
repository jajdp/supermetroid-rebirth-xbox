# Changelog

All notable changes to this recipe. Dates are `YYYY-MM-DD`.

## 1.0.3 — 2027-01-01

Nothing changes in the recipe: only the documentation does. Coming from 1.0.2, there is nothing to do.

### Changed

- **It has been played from beginning to end on a Series S**, with a controller, up to the credits, and it runs very well. The last half hour
  was with the engine of 1.0.2. The documentation used to say that nobody had finished it on a console.
- What is still to be put right, the frame rate with the Speed Booster and the Shinespark, is in
  [issue 4](https://github.com/jajdp/supermetroid-rebirth-xbox/issues/4).

## 1.0.2 — 2027-01-01

Only the engine changes. To have it, pull the recipe and build again, as in
[docs/INSTALL.md](docs/INSTALL.md#10-update-it-or-remove-it): the saves, the settings and the assets stay.

### Fixed

- **After coming back from Home, everything was seen later until the game was closed.** If the console took more than a tenth of a second
  to say that it had shown a picture, the next one went ahead without waiting, and stayed in the queue for good. After going out and coming
  back six times, it took 63 milliseconds from reading the controller to the screen on a Series S, and up to 49 on a Series X. Now a picture
  is not drawn until the console says so, and it takes 33 on both: [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md#one-picture-waiting-and-no-more).

### Changed

- The documentation said that going out to Home always ends the game. It does not, if you come back to it through the console's guide.
- `espera=`, one of the switches for trying things, now says how long it waits before leaving a picture without drawing.

### Verified before release

- The guide, from an empty folder, up to the signed package; and updating a folder that had 1.0.1. The engine that comes out has, function
  by function, the same code as the one that was measured on both consoles.
- On both: opening it eight times, going out to Home and coming back six, and a notice lost and a picture too many, made on purpose. It is
  always back at 33 milliseconds.
- Updating over the version before, on both: the saves and the settings, the same byte for byte.
- **Not verified:** playing it with a controller in someone's hands, and a screen at 120 Hz.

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
