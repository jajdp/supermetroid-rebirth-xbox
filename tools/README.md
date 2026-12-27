# tools/

*(Español: [README.es.md](README.es.md))*

Run them in this order, as [`../docs/INSTALL.md`](../docs/INSTALL.md) says:

| | |
|---|---|
| `preparar.ps1` | Downloads the engine, the game for Windows and what the engine is built with, and puts our changes in the engine |
| `compilar.ps1` | Builds the engine. If it is cut, or you change something, it goes on from where it was. `-Hilos 4`, if the PC runs out of memory |
| `recursos.ps1 -Rom <your ROM>` | Has the game take its assets out of your ROM, and leaves them in `assets.zip` |
| `empaquetar.ps1 -Version 1.0.0.0` | Packages it and signs it with your certificate. With `-Semilla`, a minimal package, for a console that says there is no room |

These are the ones they use, and they are not run on their own:

| | |
|---|---|
| `comun.ps1` | What the other four share |
| `piezas.py` | Puts the assets in one file, and takes the game's data out of its Windows program |
| `imagenes.ps1` | Draws the images that are missing from the package |

There is no path to edit: everything goes in the folder that contains this repository. Each step leaves everything it says in
`registros\`, next to it.

`-Version` has to go up with every package. The console will not replace an installed package with
another one carrying the same version, and the failure looks like the new build is broken.
