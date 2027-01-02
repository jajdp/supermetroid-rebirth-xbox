# Super Metroid: Rebirth on Xbox — the UWP port

How to take [Super Metroid: Rebirth](https://github.com/MrJackSpade/SuperMetroidDecomp), MrJackSpade's version of *Super Metroid*
(Super Nintendo, 1994) written anew in C#, and run it **on an Xbox Series X or Series S in Developer Mode**, from your own ROM.

*(Español: [README.es.md](README.es.md))*

It is not an emulator. The game is the one its author publishes for Windows, without a single byte changed; what is built here, from
its source, is the engine it runs on, Godot, so that the console can open it. It runs at 60 FPS, and if you go out to Home and come
back you are in the room you left.

**To build it and install it: [docs/INSTALL.md](docs/INSTALL.md)**, from an empty folder to the game on the console.

## Which console this was tested on

**An Xbox Series S and an Xbox Series X**, both in Developer Mode, and not to the same extent:

- **Series S** — **played with a controller from beginning to end**, between 2026-12-27 and 2027-01-01, up to the credits, and it runs very
  well. Saving, going out to Home and coming back nine minutes later, and taking screenshots with the Xbox button work too.
- **Series X** — played with a controller on 2026-12-27, and it runs very well, but only for a minute: opening a save brought from the
  Series S, going from the ship into the next room, and the pause.

With a simulated controller, driven from a computer, it has been taken on both through its menus and through 27 rooms of every area,
with their bosses. What is known to go wrong is in [the issues](https://github.com/jajdp/supermetroid-rebirth-xbox/issues): above all, the
frame rate drops with the Speed Booster and the Shinespark. If you play it, say there how it went.

## What is here

| | |
|---|---|
| `tools/` | Four scripts that go from an empty folder to a signed package: they download, build the engine, take the assets out of your ROM, and package, with everything in the exact version this was tested with. And the ones they lean on |
| `patches/` | What changes in the engine, in two patches: the support for the Xbox, which is other people's work, and ours |
| `src/` | What we add to the engine in files of its own: going back to the room you left, and having the shaders ready |
| `package/` | The manifest. There is nothing to edit in it |
| `docs/` | [The step-by-step](docs/INSTALL.md), [how it works](docs/HOW-IT-WORKS.md), [the exact versions](docs/DEPENDENCIES.md) and [the package's images](docs/ASSETS.md), in English and Spanish |

## What is **not** here

No ROM, nothing taken out of one, no built program, no package, no artwork and no signing certificate. And **nothing of the game**: its
project has no license, so the scripts download it on your PC, from where its author publishes it. See [`NOTICE.md`](NOTICE.md).

## What you need first

| | |
|---|---|
| A PC | With Windows 10 or 11, Git, Python 3 and Visual Studio 2022. [INSTALL.md](docs/INSTALL.md) says which parts of it |
| Your own ROM | *Super Metroid* for the Super Nintendo, the version for Japan and the United States |
| An Xbox | Series X or Series S, in Developer Mode |

## What it had to solve

These are the things that cost time. The recipe already deals with all of them:

| | Symptom | Fix |
|---|---|---|
| 1 | The console only opens UWP apps, and Godot does not export to that | The support for the Xbox by [sjb9999](https://github.com/sjb9999/xbox-engine-test), moved to the version of Godot this game uses and with C# turned on. The game's C# comes compiled to native code by its author, so nothing is left to be compiled while it runs, which the console forbids |
| 2 | Opening **CONFIG** in the pause closes the game | It looks there for its page about the window, which it only has when it believes it is on a PC. The engine answers that it is not, except to that one question |
| 3 | Every time it is opened, it stops for up to 1.9 seconds at each new area | The console's driver keeps no compiled shader, and asking it for one loses the GPU. What is kept is what each one is made from, and three threads in the background make them again on every start |
| 4 | The console's shader compiler crashes with some of them | It does when the first read of the draw's constants is inside an `if` and another one comes after it, outside. The engine now reads them all before anything else |
| 5 | The package does not fit, or its assets take minutes to upload | They are 15,571 small files. They go apart, in a single one, and the game unpacks it the first time in 4 seconds |
| 6 | Going out to Home can end the game, which only saves at the stations | The room you are in is kept each time you enter one, and the game goes back to it. Your own save is never written |
| 7 | Now and then, just after opening it, the picture freezes | The console has taken the GPU away from it. A thread watches for that, and the game opens again by itself |
| 8 | No key does anything, and a text field does not bring the console's keyboard | Godot's table of keys was not being filled in, and nobody was asking for that keyboard |
| 9 | After coming back from Home everything is seen 17 ms later, and it adds up until the game is closed | If the console took long to say that it had shown a picture, the next one went ahead without waiting, and stayed in the queue for good. Now it is not drawn until the console says so |

[HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) has the detail, and [how it was checked](docs/HOW-IT-WORKS.md#how-this-was-verified).

## Credits and license

**Almost none of what makes this work is ours.** This repository is a recipe that glues together other people's work; without any one
of these pieces there would be no port at all.

| What it does | Who made it | License |
|---|---|---|
| **[Super Metroid: Rebirth](https://github.com/MrJackSpade/SuperMetroidDecomp)** — the game, whole, and what takes the assets out of the ROM | **MrJackSpade** | none declared |
| **[Its engine](https://github.com/MrJackSpade/godot)** — Godot 4.7.2 with what the game's author has added to it | **MrJackSpade** | MIT |
| **[Godot](https://github.com/godotengine/godot)** — the engine all of it stands on | **Juan Linietsky**, **Ariel Manzur** and the Godot contributors | MIT, and [what it carries](https://github.com/godotengine/godot/blob/4.7.2-stable/COPYRIGHT.txt), each with its own |
| **[xbox-engine-test](https://github.com/sjb9999/xbox-engine-test)** — Godot on the Xbox: Direct3D 12, the sound, the watch over the GPU | **sjb9999**, of **Littlehollow Games** | MIT |
| **[godot-xbox](https://github.com/a-zhirnov/godot-xbox)** — the port of Godot to UWP that one starts from | **clemerydesign** and **a-zhirnov** | MIT |
| **[Mesa](https://www.mesa3d.org/)**, in [the build Godot publishes](https://github.com/godotengine/godot-nir-static) — turns Godot's shaders into Direct3D 12's | the Mesa contributors | MIT |
| **[.NET](https://github.com/dotnet/runtime)** and **[Luau](https://github.com/luau-lang/luau)** — inside the game: what its C# stands on, and what runs its mods | the .NET Foundation and contributors; Roblox, and Lua.org, PUC-Rio | MIT |
| Inside the game too: its fonts, its flags, its maps, its sound encoder | **Patrick H. Lauke**, Google, **dude** and **flo**, **Steve Lillis** and others, as [the game's own credits](https://github.com/MrJackSpade/SuperMetroidDecomp/blob/v2.1.8/Game/CREDITS.md) tell | each its own: CC BY 3.0, OFL 1.1, MIT, CC BY-SA 4.0 |
| **[SCons](https://scons.org/)** — builds the engine. It is not in the package | the SCons Foundation | MIT |

**Our patch, the scripts and this documentation** are by **Recompilaciones**, under the [MIT License](LICENSE).

None of these people made this version for the Xbox. If something fails on the console,
[say so here](https://github.com/jajdp/supermetroid-rebirth-xbox/issues), and not to them.

*Super Metroid* is © Nintendo. This project is not affiliated with them, with Microsoft or with the authors of the projects above. It
distributes nothing of Nintendo's, nor of the game's; what it does carry of other people's work is measured in
[`NOTICE.md`](NOTICE.md). Rights holders can write to **jajdpmail@gmail.com**.
