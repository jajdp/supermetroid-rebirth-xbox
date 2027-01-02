# How it works

*(Español: [HOW-IT-WORKS.es.md](HOW-IT-WORKS.es.md))*

## The path, script by script

| Script | What it does |
|---|---|
| `preparar.ps1` | Fetches the engine at one commit, puts the two patches and our four files in it, and brings Mesa, Microsoft's headers for Direct3D 12, SCons and the game for Windows |
| `compilar.ps1` | Builds the engine for the console with Visual C++: Godot without its editor, which plays the game whose data it finds next to it |
| `recursos.ps1` | Has the game for Windows take its assets out of your ROM, without opening its window, and puts the 15,571 files in one, `assets.zip` |
| `empaquetar.ps1` | Puts the engine and the two pieces of the game together, with your certificate's name and the version in the manifest; draws the images that are missing (`imagenes.ps1`), and packs and signs |

What they share is in `comun.ps1`: where each thing goes, how Visual Studio and Python are found, and how each step leaves its log.

## Three layers, and the game untouched

The package carries the engine, `game.exe`; the game's code, `Engine.dll`; its data, `game.pck`; and the images. The two pieces of the
game come out of its author's release for Windows just as they are.

1. **The game.** It is written in C#, and its author publishes it compiled to native code. That is what makes all this possible: .NET
   usually compiles a program while it runs, the console forbids that, and here there is nothing left to compile. On Windows the data
   travel at the end of the program, and `piezas.py` takes them out.
2. **The engine, with the support for the Xbox**: the Godot 4.7.2 of the game's author, who has made a few changes in it, and
   `patches/01-xbox-support.patch`. That patch gives it the console's window, Direct3D 12 as the console wants it, sound with XAudio2,
   the controller through `Windows.Gaming.Input` and a watch over the GPU. It was made for Godot 4.7.1.
3. **Ours**: `patches/02-rebirth.patch` and `src/`. It is everything that comes below.

**What the game is told as it starts.** Its author foresaw a launcher that would tell the game where to keep the player's things, and that
it need not look for new versions: two environment variables, `RECOMPLAUNCHER_DATA` and `RECOMPLAUNCHER`. Here the engine sets them, and
the first one points to `LocalState`, the app's own folder. It also gives it `--assets=`, with the folder where the assets are: without
that, the game would open another program to make them, and an app cannot do so.

## The assets, apart and in a single file

They are 15,571 very small files. With them inside the package, the console refused it for lack of room (`0x80070070`): so many small
files take up much more than they weigh. Uploaded one by one, the portal takes minutes.

So they go in one, `assets.zip`. The engine looks for it in `LocalState`, and if there are no assets it says so on screen and waits. When it
is there, and whole, four threads unpack it in a folder apart, checking each file, and only when all of them are there does that folder
get its final name. If something fails, it says that too, puts the archive aside as `assets-malo.zip` and waits for another.

⚠ The package's images go in a folder called `Mosaicos` (tiles), and not `Assets`, as is usual. To Windows, `Assets` and `assets` are
the same: the engine would think the assets come inside the package, and the game would close as soon as it is opened.

## “Is this a PC?”

A game asks Godot what it is running on, and Godot for Windows says yes to `pc`. With that answer this game offers to change the window
and the graphics driver, which on the console are not its business. So the engine says no here, as it would on a handheld.

Except once. **CONFIG**, in the pause, looks for the page about the window, and the game ends if there is none; and there is one
only if the game believes it has a window to talk about. The engine recognizes that question, by the order in which the game asks its
own, and says yes to it alone: the page exists, and nothing opens it. ⚠ That order belongs to version 2.1.8. With another one, this is the
first thing to look at.

## The shaders, made again on every start

The game gets its shaders ready once, 669 of them on the console, and counts on the graphics driver to keep what it compiles, as it does on
a PC. **The Xbox's keeps nothing.** Every start compiled them again, just as they were needed, and the game stood still for up to 1.9
seconds on entering a new area. The engine cannot keep them on its own either: asking the driver for what it has compiled loses the GPU
(`0x887a0005`), and the game closes.

What is kept, then, is not the result but what each one is made from: its code, its root signature and its description. They are the
**recipes**, `LocalState\recipes\recipes.bin` (`src/pipeline_recipes.cpp`). On every start, three low-priority threads compile them in the
background, and the game finds them done when it asks for them:

- First go the ones it has already used while being played: they are ready 4 to 7 seconds after opening it. The rest, at 23 or 24.
- If the game needs one that is halfway through, the thread that is making it goes up in priority.
- They belong to one version of the package. With another, they start over and the game gets its shaders ready again, for some 45
  seconds, which is what writes them.
- The file only grows. If the console is turned off in the middle of a write, it is cut at the last whole recipe; and if two starts in a
  row do not get to the end of them, they start over.

Measured on a Series S, leaving the title and its demos running for 112 seconds:

| | With recipes | Without them |
|---|---|---|
| Shaders made while playing, once the first 25 seconds have gone by | 0 to 10 | 65 |
| The longest picture on entering a room for the first time | 0.6 to 0.7 s | 1.9 s |

What is left is not shaders: it is the game itself, loading the room.

## A shader that crashes the console's compiler

The Xbox's own shader compiler, `newbe_xs.dll`, crashes with a certain order of reads: when, in a shader that paints, **the first read of
the draw's constants is inside an `if` and there is another after it, outside**:

```glsl
if (level > UV.x) { uv += texture(TEXTURE, UV + TEXTURE_PIXEL_SIZE).rg; }   // the first read, inside
COLOR = texture(TEXTURE, uv + TEXTURE_PIXEL_SIZE);                          // the second one, outside
```

In rectangles, using `TEXTURE_PIXEL_SIZE` was enough to be refused, and several of the game's shaders use it. The fix is in the engine, in
`canvas.glsl`: they are all read as `main()` begins. With it, the two consoles accept the 35 test cases that were written to find the
rule.

If any other were refused, the game would not close: what that shader draws would be missing, and its text would be in
`LocalState\sombreadores-rechazados`. To try one, put it as a `.gdshader` in `LocalState\sombreadores-a-probar`: the engine draws it as it
starts, in each of the ways Godot draws in 2D, and its log says which were refused.

## When the console takes the GPU away

Now and then, if the game is opened when another copy of it has just been closed —on coming back from Home, or on updating it—, the console
takes the GPU away from it some 5 seconds later. Sometimes the GPU just stops moving on; others, the driver gives it up for lost
(`0x887a0005` or `0x887a0007`). On a Series S it happened in 4 out of 242 openings in a row; on a Series X, in none out of 235.

**What the game does.** A thread watches for it. If the GPU is given up for lost, it knows at once; if nothing moves on, in 12 seconds. It
then opens again by itself, waiting 4 seconds before touching the GPU, and if it was going back to a room it goes on with that. If it
happened twice in a row it would close, so as not to go round in circles.

**What makes it rarer.** Not beginning a picture until the console has shown the one before. On the Series X, updating the game again and
again while it was open, which is the worst case, it lost the GPU 2 times out of 7 without this and 0 out of 20 with it. On the Series S it
makes no difference.

The cause is not known.

## One picture waiting, and no more

The console takes a picture each time the screen changes, and gives a notice when it does. The engine waits for that notice before
beginning the next one, so that there is never more than one waiting: from reading the controller to the screen it takes 33 milliseconds,
two changes of the screen.

**Up to 1.0.1, if the notice took more than 100 milliseconds, the next picture went ahead without it.** The notice came later, and was one
too many: from then on two pictures waited instead of one, and everything was seen 17 milliseconds later, until the game was closed. It
happened above all on coming back from Home, and it added up.

**Now a picture is not drawn without its notice.** If none comes in a whole second, one goes ahead all the same, in case the notice was
lost. And if there is still one too many for twenty pictures in a row, the engine uses up the notice that is left over, and the queue goes
back to one.

Measured on 2027-01-01. What the controller and the television add is not counted:

| From reading the controller to the screen | Series S | Series X |
|---|---|---|
| 1.0.1, just opened | 33 ms; in 2 openings out of 8, 39 and 45 | 33 ms |
| 1.0.1, after going out to Home and coming back six times | 63 ms | 43 to 49 ms |
| 1.0.2, just opened, and after the same | 33 ms | 33 ms |

## Coming back to the room you left

Going out to Home does not always end the game. If you come back to it through the guide —the **Xbox** button, down to the game, and
**A**—, it goes on where it was. But if you open it again from Dev Home, or open another game in between, the console ends it, and the game
only saves at its stations. So the engine has the game itself make one more save, without touching its code (`src/uwp_resume.cpp`):

1. When a room is entered through a door, as soon as Samus is standing in it, the engine asks the game for a save, as a station would.
   It takes some 17 milliseconds, and the picture does not notice.
2. What the game writes is taken at once to `LocalState\resume`. **Your save is never written**: for those milliseconds its file only
   goes by another name, and if the game were cut right there, the next start would put it back.
3. On opening it again, a notice comes up. Behind it, the engine presses the buttons that load what it kept, at four times the normal speed
   and without sound, puts Samus where she was, and gives your save back to its place.

The door you came in by is kept because 64 of the 261 rooms do different things depending on it.

**What you get back** is the room, the place where you came in and what you had on you then. If you have saved at a station since, that
save is the one that is loaded.

**When it does not.** If you closed the game with **QUIT**, if you were on the title, or if you press **B** while it goes back, you are
left on the title. In the two escapes against the clock nothing is kept, because the time that is left is not in a save: you go back
to the last thing before them.

## Keys, controller, counter and renderer

- **The keyboard.** Nobody was filling in Godot's table of keys (`KeyMappingWindows::initialize()`), and without it none is known. Now a
  USB keyboard's reach the game, and a text field brings the console's own keyboard; while it is up, the controller belongs to it.
- **The file you choose in IMPORT** is copied to the app's folder, which is the only one the game can read from.
- **The frame counter** shows pictures per second and the speed of play. **R3** turns it off and on.
- **The renderer** is Godot's *Mobile*, not *Forward+*. This game's flat pictures come out the same with both, and *Mobile* gets fewer
  shaders ready and takes less memory.

## How it runs

Measured on 2026-12-27, at 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| Playing in Ceres | 60 FPS; the longest picture, 17.5 ms | 60 FPS; the longest picture, 17.5 ms |
| From opening it to the title | 4.6 to 7.3 s; 8.6 s after almost two hours closed | 4.9 to 7.4 s |
| Loading the room as a game begins | 0.28 to 0.66 s | 0.26 to 0.61 s |
| Getting the shaders ready, the first time | 44 s | 42 s |
| Putting the assets in place, the first time | 3.7 s | 2.9 s |
| Memory | Up to 957 MB | Up to 779 MB |

On the Series S, in 9 out of 27 openings a picture stood still for half a second, and at times for up to 2.3, between seconds 5 and 12.
On the Series X, never. No way has been found to avoid it. On the Series S it also stands still for half a second the first time the
console's guide is opened over the game with the Xbox button (497 ms), and not the next one (67 ms).

## What it leaves on the console

In `LocalState`, which the portal's **File explorer** shows:

| | |
|---|---|
| `saves\`, `options.json` and `mods\` | Yours: the games you save, the settings and the mods |
| `assets\` | What came in `assets.zip` |
| `resume\` | What it needs to go back to the room you left |
| `recipes\` | The shaders' recipes. They can be removed: the game makes them again |
| `uwp_boot.log` and `uwp_boot.prev.log` | What the engine and the game said in the last start, and in the one before. Every ten seconds, a line that begins with `fps:` |
| `uwp_diag.log` | When the console opened the game and when it put it away |
| `crash_trace.log` | Where the game was if it crashed, or if it stood still for over 3 seconds, which is normal while it gets the shaders ready |

## Switches for trying things

They are words in a text file, `LocalState\options.txt`, with spaces between them. Without it, everything is as it should be:

| Word | What it does |
|---|---|
| `sin-reanudar` | Always opens on the title |
| `sin-recetas` | Makes no use of the shaders' recipes |
| `recetas=5` | How many threads make them. 3, if nothing is said |
| `sin-espera` | Begins each picture without waiting for the one before |
| `espera=50` | How long it waits for it before leaving a picture without drawing, in milliseconds. 100, if nothing is said |
| `stall=stop` or `stall=lost` | Has the GPU stop, or be lost, once, to see that the game opens again |
| `mando-de-prueba` | Presses what `LocalState\mando.txt` says, as on a controller: `menu:120 espera:800 derecha+b:2000 a` |
| Any that begins with `--` | Goes to the game, as an argument |

And `LocalState\renderer.txt`, with the word `forward_plus`, changes the renderer.

⚠ Do not use `keep`, which the support for the Xbox has for keeping what is compiled: here the game no longer opens. `nokeep` undoes it.

## How this was verified

**The recipe.** On 2026-12-27, with 1.0.0, the whole guide was followed from an empty folder, copying its commands one by one, up to a new
game on a Series S: downloading, building, the assets, the package, the seed, installing it, giving it the assets and updating it. What is
done in the portal was done with the same requests its page sends, not from a browser. On 2027-01-01, with 1.0.2, it was followed again from
an empty folder, up to the signed package, and also from one that had 1.0.1.

**The engine is the one that was tried.** The one that came out of the guide has, function by function, the same code as the one that was
measured on both consoles: 175,152 names, all of them in the same place, and not one byte of code that differs.

**On the consoles, 1.0.2.** Its engine only changes in [how a picture waits](#one-picture-waiting-and-no-more), and that is what was tried
again, on both: opening the game eight times, going out to Home and coming back six, and a notice lost and a picture too many, made on
purpose. Also updating it over the version before: the saves and the settings, the same byte for byte.

**With a controller, 1.0.2** has been played on a Series S for half an hour in a row, on 2027-01-01: from the ship, through the Wrecked Ship
and Tourian, to Mother Brain, the escape, the ending and the credits. It ran at 59.4 FPS on average, and the engine never had to let a picture
go ahead without its notice, nor to take one out of the queue. Where it drops most is the escape: between 53 and 58 FPS.

**On the consoles, 1.0.0:**

| What was checked | Series S | Series X |
|---|---|---|
| Played with a controller by a person | All the game but its last half hour, which was with 1.0.2. Also saving, going out to Home and coming back, and screenshots | One minute: opening a save brought from the Series S, the room next to the ship, in Crateria, and the pause |
| With a simulated controller: menus, introduction, playing in Ceres and the map | Yes | Yes |
| Every page of **CONFIG**, in the pause | Yes | Yes |
| Entering 27 rooms of every area, with their bosses, from saves made for it | Yes | Yes |
| Going out to Home and coming back to the room, with the player's save untouched | In 12 rooms | In 14 rooms |
| Cutting it off halfway back, 83 times at different moments: the player's save, the same byte for byte | Yes | Not tried |
| Dying, game over, and going on from the save | Not tried | Yes |
| The GPU stopped and lost, on purpose: it opens again by itself | Yes | Yes |
| Fifteen minutes of title and demos | Yes | Yes |
| The console's keyboard, and playing with the keys of a keyboard sent from the PC | Yes | Not tried |
| **MODS**: the ones there are on the internet | The search | Yes |

**Not tried on either:** a real USB keyboard, installing a mod, importing a file all the way, and whether the controller vibrates.
