# Cómo funciona

*(English: [HOW-IT-WORKS.md](HOW-IT-WORKS.md))*

## El camino, guion por guion

| Guion | Qué hace |
|---|---|
| `preparar.ps1` | Baja el motor en un commit, le pone los dos parches y nuestros cuatro archivos, y trae Mesa, las cabeceras de Microsoft para Direct3D 12, SCons y el juego para Windows |
| `compilar.ps1` | Compila el motor para la consola con Visual C++: Godot sin su editor, que ejecuta el juego cuyos datos encuentra a su lado |
| `recursos.ps1` | Hace que el juego para Windows saque sus recursos de tu ROM, sin abrir su ventana, y junta los 15 571 archivos en uno, `assets.zip` |
| `empaquetar.ps1` | Junta el motor y las dos piezas del juego, con el nombre de tu certificado y la versión en el manifiesto; dibuja las imágenes que falten (`imagenes.ps1`), y empaqueta y firma |

Lo que comparten está en `comun.ps1`: dónde va cada cosa, cómo se encuentran Visual Studio y Python, y cómo deja cada paso su registro.

## Tres capas, y el juego sin tocar

El paquete lleva el motor, `game.exe`; el código del juego, `Engine.dll`; sus datos, `game.pck`; y las imágenes. Las dos piezas del juego
salen de lo que su autor publica para Windows, tal como están.

1. **El juego.** Está escrito en C#, y su autor lo publica compilado a código nativo. Eso es lo que hace posible todo lo demás: .NET suele
   compilar un programa mientras funciona, la consola lo prohíbe, y aquí ya no queda nada que compilar. En Windows los datos viajan al
   final del programa, y `piezas.py` los saca.
2. **El motor, con el soporte de Xbox**: el Godot 4.7.2 del autor del juego, que le ha hecho unos cuantos cambios, y
   `patches/01-xbox-support.patch`. Ese parche le da la ventana de la consola, Direct3D 12 como ella lo quiere, el sonido con XAudio2, el
   mando a través de `Windows.Gaming.Input` y una vigilancia de la gráfica. Se hizo para Godot 4.7.1.
3. **Lo nuestro**: `patches/02-rebirth.patch` y `src/`. Es todo lo que viene debajo.

**Lo que se le dice al juego cuando arranca.** Su autor previó un lanzador que le dijera al juego dónde guardar lo del jugador, y que no
hace falta que busque versiones nuevas: dos variables de entorno, `RECOMPLAUNCHER_DATA` y `RECOMPLAUNCHER`. Aquí las pone el motor, y la
primera apunta a `LocalState`, la carpeta propia de la aplicación. También le da `--assets=`, con la carpeta donde están los recursos: sin
eso, el juego abriría otro programa para hacerlos, y una aplicación no puede.

## Los recursos, aparte y en un solo archivo

Son 15 571 archivos muy pequeños. Con ellos dentro del paquete, la consola lo rechazó por falta de sitio (`0x80070070`): tantos archivos
pequeños ocupan mucho más de lo que pesan. Subidos de uno en uno, el portal tarda minutos.

Así que van en uno, `assets.zip`. El motor lo busca en `LocalState`, y si no hay recursos lo dice en pantalla y espera. Cuando está, y está
entero, cuatro hilos lo descomprimen en una carpeta aparte, comprobando cada archivo, y solo cuando están todos recibe esa carpeta su
nombre definitivo. Si algo falla, también lo dice, aparta el archivo como `assets-malo.zip` y espera otro.

⚠ Las imágenes del paquete van en una carpeta que se llama `Mosaicos`, y no `Assets`, que es la costumbre. Para Windows, `Assets` y
`assets` son la misma: el motor creería que los recursos vienen dentro del paquete, y el juego se cerraría nada más abrirlo.

## «¿Esto es un PC?»

Un juego le pregunta a Godot en qué está funcionando, y el Godot de Windows contesta que sí a `pc`. Con esa respuesta, este juego ofrece
cambiar la ventana y el controlador gráfico, que en la consola no son cosa suya. Así que aquí el motor dice que no, como haría en una
portátil.

Salvo una vez. **CONFIG**, en la pausa, busca la página de la ventana, y el juego se cierra si no la hay; y solo la hay si el juego
cree que tiene una ventana de la que hablar. El motor reconoce esa pregunta, por el orden en que el juego hace las suyas, y contesta que
sí a esa y a ninguna más: la página existe, y nada la abre. ⚠ Ese orden es el de la versión 2.1.8. Con otra, esto es lo primero que hay
que mirar.

## Los sombreadores, hechos otra vez en cada arranque

El juego prepara una vez sus sombreadores, 669 en la consola, y cuenta con que el controlador gráfico guarde lo que compila, como hace en
un PC. **El de la Xbox no guarda nada.** Cada arranque los compilaba otra vez, según hacían falta, y el juego se quedaba parado hasta 1,9
segundos al entrar en una zona nueva. El motor tampoco los puede guardar por su cuenta: pedirle al controlador lo que ha compilado pierde
la gráfica (`0x887a0005`), y el juego se cierra.

Lo que se guarda, entonces, no es el resultado sino de qué está hecho cada uno: su código, su firma y su descripción. Son las
**recetas**, `LocalState\recipes\recipes.bin` (`src/pipeline_recipes.cpp`). En cada arranque, tres hilos de poca prioridad las compilan en
segundo plano, y el juego se los encuentra hechos cuando los pide:

- Primero van los que ya ha usado mientras se jugaba: están listos entre 4 y 7 segundos después de abrirlo. Los demás, a los 23 o 24.
- Si el juego necesita uno que está a medias, el hilo que lo está haciendo sube de prioridad.
- Son de una versión del paquete. Con otra, empiezan de cero y el juego vuelve a preparar sus sombreadores, durante unos 45 segundos,
  que es lo que las escribe.
- El archivo solo crece. Si la consola se apaga a mitad de una escritura, se corta por la última receta entera; y si dos arranques seguidos
  no llegan hasta el final, empiezan de cero.

Medido en una Series S, dejando el título y sus demostraciones 112 segundos:

| | Con recetas | Sin ellas |
|---|---|---|
| Sombreadores que se hicieron mientras se jugaba, pasados los primeros 25 segundos | De 0 a 10 | 65 |
| La imagen más larga al entrar en una sala por primera vez | De 0,6 a 0,7 s | 1,9 s |

Lo que queda no son sombreadores: es el propio juego, cargando la sala.

## Un sombreador que tumba al compilador de la consola

El compilador de sombreadores de la Xbox, `newbe_xs.dll`, se cae con cierto orden de lecturas: cuando, en un sombreador que pinta, **la
primera lectura de las constantes del dibujo está dentro de un `if` y hay otra después, fuera**:

```glsl
if (nivel > UV.x) { uv += texture(TEXTURE, UV + TEXTURE_PIXEL_SIZE).rg; }   // la primera lectura, dentro
COLOR = texture(TEXTURE, uv + TEXTURE_PIXEL_SIZE);                          // la segunda, fuera
```

En los rectángulos bastaba con usar `TEXTURE_PIXEL_SIZE` para que lo rechazara, y varios sombreadores del juego lo usan. El arreglo está en
el motor, en `canvas.glsl`: se leen todas cuando empieza `main()`. Con él, las dos consolas aceptan los 35 casos de prueba que se escribieron
para dar con la regla.

Si rechazara algún otro, el juego no se cerraría: faltaría lo que dibuja ese sombreador, y su texto estaría en
`LocalState\sombreadores-rechazados`. Para probar uno, ponlo como `.gdshader` en `LocalState\sombreadores-a-probar`: el motor lo dibuja al
arrancar, de cada una de las formas en que Godot dibuja en 2D, y su registro dice cuáles se rechazaron.

## Cuando la consola le quita la gráfica

De vez en cuando, si el juego se abre cuando se acaba de cerrar otro ejemplar suyo —al volver de la pantalla de inicio, o al actualizarlo—, la
consola le quita la gráfica unos 5 segundos después. Unas veces deja de avanzar sin más; otras, el controlador la da por perdida
(`0x887a0005` o `0x887a0007`). En una Series S pasó en 4 de 242 aperturas seguidas; en una Series X, en ninguna de 235.

**Qué hace el juego.** Un hilo lo vigila. Si la gráfica se da por perdida, lo sabe al momento; si no avanza nada, en 12 segundos. Entonces se
abre otra vez solo, esperando 4 segundos antes de tocarla, y si estaba volviendo a una sala, sigue con eso. Si pasara dos veces seguidas se
cerraría, para no quedarse dando vueltas.

**Qué lo hace más raro.** No empezar una imagen hasta que la consola ha enseñado la anterior. En la Series X, actualizando el juego una y
otra vez mientras estaba abierto, que es lo peor, perdió la gráfica 2 veces de 7 sin esto y 0 de 20 con ello. En la Series S no se nota.

No se sabe la causa.

## Una imagen esperando, y ninguna más

La consola toma una imagen cada vez que cambia la pantalla, y avisa cuando lo hace. El motor espera ese aviso antes de empezar la siguiente,
para que nunca haya más de una esperando: desde que se lee el mando hasta que se ve en la pantalla pasan 33 milisegundos, dos cambios de la
pantalla.

**Hasta la 1.0.1, si el aviso tardaba más de 100 milisegundos, la imagen siguiente se entregaba sin él.** El aviso llegaba después, y
sobraba: desde entonces esperaban dos imágenes en vez de una, y todo se veía 17 milisegundos más tarde, hasta que se cerraba el juego.
Pasaba sobre todo al volver de la pantalla de inicio, y se iba sumando.

**Ahora una imagen no se dibuja sin su aviso.** Si en un segundo entero no llega ninguno, se entrega una de todos modos, por si el aviso se
ha perdido. Y si durante veinte imágenes seguidas sigue habiendo una de más, el motor gasta el aviso que sobra, y la cola vuelve a ser de
una.

Medido el 2027-01-01. Lo que añaden el mando y el televisor no está contado:

| Desde que se lee el mando hasta que se ve | Series S | Series X |
|---|---|---|
| La 1.0.1, recién abierta | 33 ms; en 2 aperturas de 8, 39 y 45 | 33 ms |
| La 1.0.1, después de salir a la pantalla de inicio y volver seis veces | 63 ms | De 43 a 49 ms |
| La 1.0.2, recién abierta, y después de lo mismo | 33 ms | 33 ms |

## Volver a la sala donde lo dejaste

Salir a la pantalla de inicio no siempre termina el juego. Si vuelves a él por la guía —el botón **Xbox**, bajar hasta el juego y **A**—,
sigue donde estaba. Pero si lo abres otra vez desde Dev Home, o abres otro juego entre medias, la consola lo termina, y el juego solo guarda
en sus estaciones. Así que el motor hace que el propio juego guarde una partida más, sin tocar su código (`src/uwp_resume.cpp`):

1. Cuando se entra en una sala por una puerta, en cuanto Samus está de pie en ella, el motor le pide al juego que guarde, como haría una
   estación. Tarda unos 17 milisegundos, y la imagen no lo nota.
2. Lo que escribe el juego se lleva al momento a `LocalState\resume`. **Tu partida no se escribe nunca**: durante esos milisegundos su
   archivo solo se llama de otra manera, y si el juego se cortara justo ahí, el arranque siguiente lo pondría en su sitio.
3. Al abrirlo otra vez sale un aviso. Detrás, el motor pulsa los botones que cargan lo que guardó, a cuatro veces la velocidad normal y sin
   sonido, pone a Samus donde estaba y devuelve tu partida a su sitio.

La puerta por la que entraste se conserva porque 64 de las 261 salas hacen cosas distintas según cuál sea.

**Lo que recuperas** es la sala, el sitio por el que entraste y lo que llevabas entonces. Si después has guardado en una estación, se carga
esa partida.

**Cuándo no.** Si cerraste el juego con **SALIR**, si estabas en el título o si pulsas **B** mientras vuelve, te quedas en el título. En
las dos huidas contrarreloj no se guarda nada, porque el tiempo que queda no va en una partida: se vuelve a lo último de antes.

## Teclas, mando, contador y renderizador

- **El teclado.** Nadie rellenaba la tabla de teclas de Godot (`KeyMappingWindows::initialize()`), y sin ella no se conoce ninguna. Ahora
  las de un teclado USB llegan al juego, y un campo de texto saca el teclado de la propia consola; mientras está puesto, el mando es suyo.
- **El archivo que eliges en IMPORTAR** se copia a la carpeta de la aplicación, que es la única de la que el juego puede leer.
- **El contador de fotogramas** enseña las imágenes por segundo y la velocidad del juego. **R3** lo quita y lo pone.
- **El renderizador** es el *Mobile* de Godot, y no *Forward+*. Los dibujos planos de este juego salen igual con los dos, y *Mobile*
  prepara menos sombreadores y gasta menos memoria.

## Cómo va

Medido el 2026-12-27, a 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| Jugando en Ceres | 60 FPS; la imagen más larga, 17,5 ms | 60 FPS; la imagen más larga, 17,5 ms |
| Desde que se abre hasta el título | De 4,6 a 7,3 s; 8,6 s después de casi dos horas cerrado | De 4,9 a 7,4 s |
| Cargar la sala al empezar una partida | De 0,28 a 0,66 s | De 0,26 a 0,61 s |
| Preparar los sombreadores, la primera vez | 44 s | 42 s |
| Colocar los recursos, la primera vez | 3,7 s | 2,9 s |
| Memoria | Hasta 957 MB | Hasta 779 MB |

En la Series S, en 9 de 27 aperturas una imagen se quedó quieta medio segundo, y alguna vez hasta 2,3, entre los segundos 5 y 12. En la
Series X, nunca. No se ha encontrado cómo evitarlo. En la Series S también se queda quieta medio segundo la primera vez que se abre la
guía de la consola encima del juego, con el botón Xbox (497 ms), y a la siguiente ya no (67 ms).

## Lo que deja en la consola

En `LocalState`, que enseña el **File explorer** del portal:

| | |
|---|---|
| `saves\`, `options.json` y `mods\` | Lo tuyo: las partidas que guardas, los ajustes y los mods |
| `assets\` | Lo que venía en `assets.zip` |
| `resume\` | Lo que necesita para volver a la sala donde lo dejaste |
| `recipes\` | Las recetas de los sombreadores. Se pueden quitar: el juego las hace otra vez |
| `uwp_boot.log` y `uwp_boot.prev.log` | Lo que dijeron el motor y el juego en el último arranque, y en el anterior. Cada diez segundos, una línea que empieza por `fps:` |
| `uwp_diag.log` | Cuándo abrió la consola el juego y cuándo lo apartó |
| `crash_trace.log` | Dónde estaba el juego si se cayó, o si se quedó parado más de 3 segundos, que es normal mientras prepara los sombreadores |

## Interruptores para hacer pruebas

Son palabras en un archivo de texto, `LocalState\options.txt`, separadas por espacios. Sin él, todo está como tiene que estar:

| Palabra | Qué hace |
|---|---|
| `sin-reanudar` | Se abre siempre en el título |
| `sin-recetas` | No usa las recetas de los sombreadores |
| `recetas=5` | Cuántos hilos las hacen. 3, si no se dice nada |
| `sin-espera` | Empieza cada imagen sin esperar a la anterior |
| `espera=50` | Cuánto la espera antes de dejar una imagen sin dibujar, en milisegundos. 100, si no se dice nada |
| `stall=stop` o `stall=lost` | Hace que la gráfica se pare, o se pierda, una vez, para ver que el juego se abre otra vez |
| `mando-de-prueba` | Pulsa lo que diga `LocalState\mando.txt`, como en un mando: `menu:120 espera:800 derecha+b:2000 a` |
| Cualquiera que empiece por `--` | Se le pasa al juego, como argumento |

Y `LocalState\renderer.txt`, con la palabra `forward_plus`, cambia el renderizador.

⚠ No uses `keep`, que el soporte de Xbox tiene para guardar lo compilado: aquí el juego deja de abrirse. `nokeep` lo deshace.

## Cómo se verificó

**La receta.** El 2026-12-27, con la 1.0.0, se siguió la guía entera desde una carpeta vacía, copiando sus órdenes una a una, hasta empezar
una partida en una Series S: bajar, compilar, los recursos, el paquete, la semilla, instalarlo, darle los recursos y actualizarlo. Lo que se
hace en el portal se hizo con las mismas peticiones que manda su página, no desde un navegador. El 2027-01-01, con la 1.0.2, se siguió otra
vez desde una carpeta vacía, hasta el paquete firmado, y también desde una que tenía la 1.0.1.

**El motor es el que se probó.** El que salió de la guía tiene, función por función, el mismo código que el que se midió en las dos consolas:
175 152 nombres, todos en el mismo sitio, y ni un byte de código distinto.

**En las consolas, la 1.0.2.** En su motor solo cambia [cómo espera una imagen](#una-imagen-esperando-y-ninguna-más), y eso es lo que se ha
vuelto a probar, en las dos: abrir el juego ocho veces, salir a la pantalla de inicio y volver seis, y un aviso perdido y una imagen de más,
hechos a propósito. También actualizarlo sobre la versión anterior: las partidas y los ajustes, iguales byte a byte.

**Con un mando, la 1.0.2** se ha jugado en una Series S media hora seguida, el 2027-01-01: de la nave, por el Wrecked Ship y Tourian, a Mother
Brain, la huida, el final y los créditos. Fue a 59,4 FPS de media, y el motor no tuvo que entregar ninguna imagen sin su aviso, ni sacar ninguna
de la cola. Donde más baja es en la huida: entre 53 y 58 FPS.

**En las consolas, la 1.0.0:**

| Qué se comprobó | Series S | Series X |
|---|---|---|
| Jugado con mando por una persona | El juego entero menos la última media hora, que fue con la 1.0.2. También guardar, salir a la pantalla de inicio y volver, y capturas | Un minuto: abrir una partida traída de la Series S, la sala de al lado de la nave, en Crateria, y la pausa |
| Con un mando simulado: menús, introducción, jugar en Ceres y el mapa | Sí | Sí |
| Todas las páginas de **CONFIG**, en la pausa | Sí | Sí |
| Entrar en 27 salas de todas las zonas, con sus jefes, desde partidas hechas para eso | Sí | Sí |
| Salir a la pantalla de inicio y volver a la sala, con la partida del jugador intacta | En 12 salas | En 14 salas |
| Cortarlo a mitad de la vuelta, 83 veces en momentos distintos: la partida del jugador, igual byte a byte | Sí | Sin probar |
| Morir, el fin del juego, y seguir desde la partida guardada | Sin probar | Sí |
| La gráfica parada y perdida, a propósito: se abre otra vez solo | Sí | Sí |
| Quince minutos de título y demostraciones | Sí | Sí |
| El teclado de la consola, y jugar con las teclas de un teclado enviadas desde el PC | Sí | Sin probar |
| **MODS**: ver los que hay en internet | La búsqueda | Sí |

**Sin probar en ninguna:** un teclado USB de verdad, instalar un mod, importar un archivo hasta el final, y si el mando vibra.
