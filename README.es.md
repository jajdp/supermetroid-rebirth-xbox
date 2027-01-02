# Super Metroid: Rebirth en Xbox — el port UWP

Cómo coger [Super Metroid: Rebirth](https://github.com/MrJackSpade/SuperMetroidDecomp), la versión de *Super Metroid* (Super
Nintendo, 1994) que MrJackSpade ha escrito de nuevo en C#, y ejecutarla **en una Xbox Series X o Series S en modo desarrollador**, a
partir de tu propia ROM.

*(English: [README.md](README.md))*

No es un emulador. El juego es el que su autor publica para Windows, sin cambiarle un solo byte; lo que se compila aquí, desde su
código, es el motor con el que funciona, Godot, para que la consola lo pueda abrir. Va a 60 FPS, y si sales a la pantalla de inicio y
vuelves, estás en la sala donde lo dejaste.

**Para compilarlo e instalarlo: [docs/INSTALL.es.md](docs/INSTALL.es.md)**, de una carpeta vacía al juego en la consola.

## En qué consola se probó

**En una Xbox Series S y en una Xbox Series X**, las dos en modo desarrollador, y no igual de a fondo:

- **Series S** — **jugado con mando de principio a fin**, entre el 2026-12-27 y el 2027-01-01, hasta los créditos, y va muy bien. También
  guardar, salir a la pantalla de inicio y volver nueve minutos después, y hacer capturas con el botón Xbox.
- **Series X** — jugado con mando el 2026-12-27, y va muy bien, pero solo un minuto: abrir una partida traída de la Series S, pasar de la
  nave a la sala siguiente, y la pausa.

Con un mando simulado, manejado desde un ordenador, en las dos se le ha hecho pasar por sus menús y por 27 salas de todas las zonas, con
sus jefes. Lo que se sabe que falla está en [las incidencias](https://github.com/jajdp/supermetroid-rebirth-xbox/issues): sobre todo, los FPS
bajan con el Speed Booster y el Shinespark. Si lo juegas, di allí cómo te ha ido.

## Qué hay aquí

| | |
|---|---|
| `tools/` | Cuatro guiones que van de una carpeta vacía a un paquete firmado: descargan, compilan el motor, sacan los recursos de tu ROM y empaquetan, con todo en la versión exacta con la que esto se probó. Y los que usan ellos |
| `patches/` | Lo que cambia en el motor, en dos parches: el soporte de Xbox, que es trabajo de otras personas, y lo nuestro |
| `src/` | Lo que le añadimos al motor en archivos aparte: volver a la sala donde lo dejaste, y tener listos los sombreadores |
| `package/` | El manifiesto. No hay nada que editar en él |
| `docs/` | [El paso a paso](docs/INSTALL.es.md), [cómo funciona](docs/HOW-IT-WORKS.es.md), [las versiones exactas](docs/DEPENDENCIES.es.md) y [las imágenes del paquete](docs/ASSETS.es.md), en inglés y en español |

## Qué **no** hay aquí

Ni ROM, ni nada sacado de una, ni programa compilado, ni paquete, ni arte, ni certificado de firma. Y **nada del juego**: su proyecto
no tiene licencia, así que los guiones lo descargan en tu PC, de donde lo publica su autor. Mira [`NOTICE.es.md`](NOTICE.es.md).

## Lo que hace falta antes

| | |
|---|---|
| Un PC | Con Windows 10 u 11, Git, Python 3 y Visual Studio 2022. [INSTALL.es.md](docs/INSTALL.es.md) dice qué partes de él |
| Tu propia ROM | *Super Metroid* para Super Nintendo, la versión de Japón y Estados Unidos |
| Una Xbox | Series X o Series S, en modo desarrollador |

## Lo que hubo que resolver

Esto es lo que costó tiempo. La receta ya se ocupa de todo:

| | Síntoma | Arreglo |
|---|---|---|
| 1 | La consola solo abre aplicaciones UWP, y Godot no exporta a eso | El soporte de Xbox de [sjb9999](https://github.com/sjb9999/xbox-engine-test), pasado a la versión de Godot que usa este juego y con C# encendido. El C# del juego viene compilado a código nativo por su autor, así que no queda nada que compilar mientras funciona, que es lo que la consola prohíbe |
| 2 | Abrir **CONFIG** en la pausa cierra el juego | Ahí busca su página sobre la ventana, que solo tiene cuando se cree en un PC. El motor contesta que no lo está, salvo a esa única pregunta |
| 3 | Cada vez que se abre, se para hasta 1,9 segundos en cada zona nueva | El controlador de la consola no guarda ningún sombreador compilado, y pedírselo pierde la gráfica. Lo que se guarda es de qué está hecho cada uno, y tres hilos en segundo plano los hacen otra vez en cada arranque |
| 4 | El compilador de sombreadores de la consola se cae con algunos | Le pasa cuando la primera lectura de las constantes del dibujo está dentro de un `if` y hay otra después, fuera. Ahora el motor las lee todas antes que nada |
| 5 | El paquete no cabe, o sus recursos tardan minutos en subir | Son 15 571 archivos pequeños. Van aparte, en uno solo, y el juego lo descomprime la primera vez en 4 segundos |
| 6 | Salir a la pantalla de inicio puede terminar el juego, que solo guarda en las estaciones | La sala donde estás se guarda cada vez que entras en una, y el juego vuelve a ella. Tu partida no se escribe nunca |
| 7 | De vez en cuando, recién abierto, la imagen se congela | La consola le ha quitado la gráfica. Un hilo lo vigila, y el juego se abre otra vez solo |
| 8 | Ninguna tecla hace nada, y un campo de texto no saca el teclado de la consola | La tabla de teclas de Godot no se llegaba a rellenar, y nadie pedía ese teclado |
| 9 | Al volver de la pantalla de inicio, todo se ve 17 ms más tarde, y se va sumando hasta que se cierra el juego | Si la consola tardaba en avisar de que había enseñado una imagen, la siguiente se entregaba sin esperar, y se quedaba en la cola para siempre. Ahora no se dibuja hasta que llega el aviso |

[HOW-IT-WORKS.es.md](docs/HOW-IT-WORKS.es.md) tiene el detalle, y [cómo se comprobó](docs/HOW-IT-WORKS.es.md#cómo-se-verificó).

## Créditos y licencia

**Casi nada de lo que hace que esto funcione es nuestro.** Este repositorio es una receta que junta el trabajo de otras personas; sin
cualquiera de estas piezas no habría port.

| Qué hace | Quién lo hizo | Licencia |
|---|---|---|
| **[Super Metroid: Rebirth](https://github.com/MrJackSpade/SuperMetroidDecomp)** — el juego, entero, y lo que saca los recursos de la ROM | **MrJackSpade** | no declara ninguna |
| **[Su motor](https://github.com/MrJackSpade/godot)** — Godot 4.7.2 con lo que le ha añadido el autor del juego | **MrJackSpade** | MIT |
| **[Godot](https://github.com/godotengine/godot)** — el motor sobre el que se sostiene todo | **Juan Linietsky**, **Ariel Manzur** y los colaboradores de Godot | MIT, y [lo que lleva dentro](https://github.com/godotengine/godot/blob/4.7.2-stable/COPYRIGHT.txt), cada cosa la suya |
| **[xbox-engine-test](https://github.com/sjb9999/xbox-engine-test)** — Godot en la Xbox: Direct3D 12, el sonido, la vigilancia de la gráfica | **sjb9999**, de **Littlehollow Games** | MIT |
| **[godot-xbox](https://github.com/a-zhirnov/godot-xbox)** — el port de Godot a UWP del que parte el anterior | **clemerydesign** y **a-zhirnov** | MIT |
| **[Mesa](https://www.mesa3d.org/)**, en [la compilación que publica Godot](https://github.com/godotengine/godot-nir-static) — pasa los sombreadores de Godot a los de Direct3D 12 | los colaboradores de Mesa | MIT |
| **[.NET](https://github.com/dotnet/runtime)** y **[Luau](https://github.com/luau-lang/luau)** — dentro del juego: sobre lo que se sostiene su C#, y lo que ejecuta sus mods | la .NET Foundation y sus colaboradores; Roblox, y Lua.org, PUC-Rio | MIT |
| También dentro del juego: sus fuentes, sus banderas, sus mapas, su codificador de sonido | **Patrick H. Lauke**, Google, **dude** y **flo**, **Steve Lillis** y otros, como cuentan [los créditos del propio juego](https://github.com/MrJackSpade/SuperMetroidDecomp/blob/v2.1.8/Game/CREDITS.md) | cada cosa la suya: CC BY 3.0, OFL 1.1, MIT, CC BY-SA 4.0 |
| **[SCons](https://scons.org/)** — compila el motor. No va en el paquete | la SCons Foundation | MIT |

**Nuestro parche, los guiones y esta documentación** son de **Recompilaciones**, bajo la [licencia MIT](LICENSE).

Ninguna de estas personas hizo esta versión para la Xbox. Si algo falla en la consola,
[dilo aquí](https://github.com/jajdp/supermetroid-rebirth-xbox/issues), y no a ellas.

*Super Metroid* es © Nintendo. Este proyecto no está afiliado con ellos, ni con Microsoft, ni con los autores de los proyectos de
arriba. No distribuye nada de Nintendo, ni del juego; lo que sí lleva del trabajo de otras personas está medido en
[`NOTICE.es.md`](NOTICE.es.md). Los titulares de derechos pueden escribir a **jajdpmail@gmail.com**.
