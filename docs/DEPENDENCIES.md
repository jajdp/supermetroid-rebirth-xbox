# Dependencies

*(Español: [DEPENDENCIES.es.md](DEPENDENCIES.es.md))*

## What the scripts bring, and in which version

`preparar.ps1` fetches the engine at that exact commit, and checks every other file by its SHA-256.

| | Version |
|---|---|
| [MrJackSpade/godot](https://github.com/MrJackSpade/godot), the engine: Godot 4.7.2 with what the game's author has added to it | commit `81e0a98c`, of 2026-12-20. MIT |
| [Super Metroid: Rebirth](https://github.com/MrJackSpade/SuperMetroidDecomp/releases/tag/v2.1.8), the game, for Windows | 2.1.8, of 2026-12-23. **No license** |
| [Mesa](https://github.com/godotengine/godot-nir-static/releases/tag/25.3.1-3), already built by Godot. It is inside the engine | 25.3.1-3. MIT. It comes for the static C library, and an app has the dynamic one: `preparar.ps1` adapts it with a script of the Xbox support's |
| [Agility SDK](https://www.nuget.org/packages/Microsoft.Direct3D.D3D12/1.618.5), Microsoft's headers for Direct3D 12 | 1.618.5. None of its libraries goes in the package: the console has its own |
| [SCons](https://scons.org/), what builds the engine | 4.11.1, in a folder of its own: your Python is not touched. MIT |

And what is already here, in [`patches/`](../patches):

| | From |
|---|---|
| The support for the Xbox | [sjb9999/xbox-engine-test](https://github.com/sjb9999/xbox-engine-test), commit `b28d7768`, of 2026-12-27, which starts from [a-zhirnov/godot-xbox](https://github.com/a-zhirnov/godot-xbox), commit `f4da627c`. MIT |

**With another version of the game**, the patches may still apply, if its author has not changed the engine, but nobody has tried it here.
The first thing to look at would be **CONFIG**, in the pause ([why](HOW-IT-WORKS.md#is-this-a-pc)).

## What you put

| | |
|---|---|
| Visual Studio 2022 | With **Desktop development with C++** and **Universal Windows Platform tools**. From it come the compiler, the console's libraries, and `makeappx` and `signtool` |
| Git | Any recent version |
| Python | 3.9 or newer. Nothing is installed in it |
| PowerShell | The **5.1** that Windows ships. The commands carry `-ExecutionPolicy Bypass` because a Windows as it comes does not run scripts |
| Your own ROM | *Super Metroid*, the version for Japan and the United States: 3,145,728 bytes, SHA-1 `da957f0d63d14cb441d215462904c4fa8519c613`, SHA-256 `12b77c4bc9c1832cee8881244659065ee1d84c70c3d29e6eaf92e6798cc2ca72`. With or without the 512-byte header some copiers put in front |
| An Xbox | In **Developer Mode**, with a user signed in |

.NET is not needed: the game's C# comes compiled.
