# Dependencias

*(English: [DEPENDENCIES.md](DEPENDENCIES.md))*

## Lo que traen los guiones, y en qué versión

`preparar.ps1` baja el motor en ese commit exacto, y comprueba cada uno de los demás archivos por su SHA-256.

| | Versión |
|---|---|
| [MrJackSpade/godot](https://github.com/MrJackSpade/godot), el motor: Godot 4.7.2 con lo que le ha añadido el autor del juego | commit `81e0a98c`, del 2026-12-20. MIT |
| [Super Metroid: Rebirth](https://github.com/MrJackSpade/SuperMetroidDecomp/releases/tag/v2.1.8), el juego, para Windows | 2.1.8, del 2026-12-23. **Sin licencia** |
| [Mesa](https://github.com/godotengine/godot-nir-static/releases/tag/25.3.1-3), ya compilada por Godot. Va dentro del motor | 25.3.1-3. MIT. Viene para la biblioteca de C estática, y una aplicación lleva la dinámica: `preparar.ps1` la adapta con un guion del soporte de Xbox |
| [Agility SDK](https://www.nuget.org/packages/Microsoft.Direct3D.D3D12/1.618.5), las cabeceras de Microsoft para Direct3D 12 | 1.618.5. Ninguna de sus bibliotecas va en el paquete: la consola tiene las suyas |
| [SCons](https://scons.org/), que compila el motor | 4.11.1, en una carpeta propia: tu Python no se toca. MIT |

Y lo que ya está aquí, en [`patches/`](../patches):

| | De dónde |
|---|---|
| El soporte de Xbox | [sjb9999/xbox-engine-test](https://github.com/sjb9999/xbox-engine-test), commit `b28d7768`, del 2026-12-27, que parte de [a-zhirnov/godot-xbox](https://github.com/a-zhirnov/godot-xbox), commit `f4da627c`. MIT |

**Con otra versión del juego**, puede que los parches sigan entrando, si su autor no ha cambiado el motor, pero aquí no lo ha probado
nadie. Lo primero que habría que mirar es **CONFIG**, en la pausa ([por qué](HOW-IT-WORKS.es.md#esto-es-un-pc)).

## Lo que pones tú

| | |
|---|---|
| Visual Studio 2022 | Con **Desktop development with C++** y **Universal Windows Platform tools**. De ahí salen el compilador, las bibliotecas de la consola, y `makeappx` y `signtool` |
| Git | Cualquier versión reciente |
| Python | 3.9 o más nuevo. No se instala nada en él |
| PowerShell | La **5.1** que trae Windows. Las órdenes llevan `-ExecutionPolicy Bypass` porque un Windows recién puesto no ejecuta guiones |
| Tu propia ROM | *Super Metroid*, la versión de Japón y Estados Unidos: 3 145 728 bytes, SHA-1 `da957f0d63d14cb441d215462904c4fa8519c613`, SHA-256 `12b77c4bc9c1832cee8881244659065ee1d84c70c3d29e6eaf92e6798cc2ca72`. Con o sin la cabecera de 512 bytes que ponen delante algunos copiadores |
| Una Xbox | En **modo desarrollador**, con un usuario iniciado |

.NET no hace falta: el C# del juego viene compilado.
