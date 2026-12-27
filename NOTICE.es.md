# Aviso

*(English: [NOTICE.md](NOTICE.md))*

## Sin afiliación

Proyecto de aficionados, no oficial y sin ánimo de lucro. **No está afiliado, respaldado ni relacionado con** Nintendo, Microsoft ni los
autores de los proyectos en los que se apoya. *Super Metroid*, *Metroid*, *Super Nintendo*, *Xbox* y los demás nombres y marcas son de
sus respectivos dueños. Aquí no se vende nada.

## Lo que este repositorio no distribuye

Ni ROM. Ni recursos extraídos. Ni programa ni paquete compilados. Ni partidas guardadas. Ni imágenes para el paquete: las que se usan en
las consolas llevan arte que no es nuestro. Ni certificado de firma, ni la huella de ninguno. El `.gitignore` lo bloquea todo
por extensión.

Los guiones descargan los demás proyectos de donde los publican sus autores, en tu PC, cuando los ejecutas. El juego, tal como lo publica
su autor, tampoco trae nada de *Super Metroid*, ni dibujos ni sonido: salen de tu ROM, en tu PC. La ROM es tuya, y nunca pasa por aquí.

## Lo que sí contiene del trabajo de otras personas

| | Líneas | Qué es | Licencia |
|---|---|---|---|
| `patches/01-xbox-support.patch` | 5665 añadidas y 145 quitadas, en 45 archivos, y las 1357 de alrededor | El soporte de Xbox de [sjb9999/xbox-engine-test](https://github.com/sjb9999/xbox-engine-test), que parte de [a-zhirnov/godot-xbox](https://github.com/a-zhirnov/godot-xbox). Las de alrededor son de Godot. Nuestro solo es haberlo pasado de Godot 4.7.1 a 4.7.2 y dejar fuera lo que esta compilación no usa | MIT |
| `patches/02-rebirth.patch` | 14 quitadas, y 478 alrededor de las nuestras | De ese soporte y de Godot. Las 1380 que añade son nuestras | MIT |
| `patches/LICENSE-Godot.txt` | 20 | La licencia de Godot, que es también la de los dos proyectos de arriba | MIT |
| Del juego | **0** | [MrJackSpade/SuperMetroidDecomp](https://github.com/MrJackSpade/SuperMetroidDecomp) no tiene ninguna licencia, así que no se copia nada suyo. `src/uwp_resume.cpp` llama a algunas de sus partes por su nombre | — |

Lo demás es nuestro: `src/`, los guiones, el manifiesto y la documentación.

## El paquete que compilas es tuyo, y solo tuyo

Lleva dentro el juego entero, al que su autor no ha dado licencia para que circule, y piezas de muchas otras personas, cada una con la
suya. No se lo pases a nadie. Tampoco `assets.zip`, que sale de tu ROM.

## Retirada

Escribe a **jajdpmail@gmail.com** y se retira. Sin discusión y sin demora.
