# Las imágenes del paquete

*(English: [ASSETS.md](ASSETS.md))*

**Aquí no hay nada que tengas que hacer.** Las imágenes que falten se dibujan al empaquetar: un fondo oscuro con una **R**. Las de las
consolas con las que esto se probó llevan arte que no es nuestro, así que no están aquí ([`../NOTICE.es.md`](../NOTICE.es.md)).

## Poner las tuyas

1. Crea la carpeta `C:\rebirth\supermetroid-rebirth-xbox\package\Mosaicos` y copia en ella tus PNG, con los nombres de la tabla. Las que
   no pongas se dibujan.
2. Haz el paquete otra vez, el paso 6 de [INSTALL.es.md](INSTALL.es.md#6-el-paquete), con un `-Version` **más alto**: con el mismo, la
   consola se queda con las imágenes de antes.

| Archivo | Tamaño | Qué hace la consola con él |
|---|---|---|
| `Square150x150Logo.png` | 300×300 | **El cuadro que se ve** en Mis juegos y aplicaciones |
| `SplashScreen.png` | 1240×600 | **La pantalla de carga**, durante unos tres segundos. Después sale el logo de Godot, que es del motor |
| `Square44x44Logo.png` | 88×88 | El icono pequeño, en las listas |
| `StoreLogo.png` | 100×100 | El logo del paquete |
| `Square71x71Logo.png`, `Square310x310Logo.png` y `Wide310x150Logo.png` | 142×142, 620×620 y 620×300 | Los otros tamaños del cuadro |

Las dos primeras son las que importan. Lo que es fácil hacer mal:

- **El doble de lo que dice el nombre.** En un televisor 4K la consola las enseña a ese tamaño, y una del tamaño que dice el nombre la
  tendría que estirar.
- **Lo que rodea a la pantalla de carga** coge el color que más se repite en el borde de arriba de esa imagen, para que no se note el
  recuadro. La que mejor se funde es una con el fondo liso.
- **Sin texto dentro del archivo.** Un PNG que sale de un programa de capturas puede llevar una ruta o el nombre de un equipo, que es algo
  raro que entregar junto con una imagen.

Los tres avisos sobre los recursos, `preparando.png`, `faltan.png` y `fallo.png`, también pueden ser tuyos: de 1920×1080, en la carpeta
`package\Avisos`.

Para volver a las sencillas, borra esas carpetas. Git no hace caso de lo que pongas en ellas, así que actualizar este repositorio no lo
toca.
