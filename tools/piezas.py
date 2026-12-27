"""Las dos piezas del juego que no se copian tal cual. No se ejecuta solo: lo llaman recursos.ps1 y empaquetar.ps1.

  piezas.py recursos <carpeta assets> <assets.zip>   los recursos sacados de la ROM, en un solo archivo
  piezas.py pck <programa.exe> <game.pck>            los datos del juego, que en Windows van al final de su programa
"""
import os
import struct
import sys
import zipfile

sys.stdout.reconfigure(encoding="utf-8")


def recursos(raiz, salida):
    # Un solo archivo, porque son quince mil y el portal de la consola los sube de uno en uno. Los .json se comprimen; los
    # .png y los .ogg ya vienen comprimidos y van tal cual.
    cuantos = tamano = 0
    parte = salida + ".parte"
    with zipfile.ZipFile(parte, "w") as z:
        for carpeta, hijas, archivos in os.walk(raiz):
            hijas.sort()
            for nombre in sorted(archivos):
                if nombre == ".gdignore":  # solo le sirve al editor de Godot
                    continue
                ruta = os.path.join(carpeta, nombre)
                dentro = os.path.relpath(ruta, raiz).replace(os.sep, "/")
                z.write(ruta, dentro, zipfile.ZIP_DEFLATED if nombre.endswith(".json") else zipfile.ZIP_STORED, 9)
                cuantos, tamano = cuantos + 1, tamano + os.path.getsize(ruta)
    with zipfile.ZipFile(parte) as z:  # se relee entero
        malo = z.testzip()
        dentro = sum(uno.file_size for uno in z.infolist())
    if malo or dentro != tamano or cuantos < 10000:
        sys.exit(f"error: los recursos no están enteros: {cuantos} archivos, {tamano} bytes, {dentro} dentro. {malo or ''}")
    os.replace(parte, salida)
    print(f"{salida}: {cuantos} archivos, {tamano} bytes")


def pck(programa, salida):
    # Al final del programa: los datos, su tamaño en 8 bytes y la palabra GDPC.
    with open(programa, "rb") as f:
        f.seek(-12, os.SEEK_END)
        tamano, palabra = struct.unpack("<Q4s", f.read(12))
        if palabra != b"GDPC":
            sys.exit(f"error: {programa} no lleva los datos del juego al final")
        f.seek(-12 - tamano, os.SEEK_END)
        datos = f.read(tamano)
    if datos[:4] != b"GDPC":
        sys.exit(f"error: los datos del juego no empiezan donde deberían en {programa}")
    with open(salida, "wb") as f:
        f.write(datos)
    print(f"{salida}: {tamano} bytes")


if __name__ == "__main__":
    tareas = {"recursos": recursos, "pck": pck}
    if len(sys.argv) != 4 or sys.argv[1] not in tareas:
        sys.exit(__doc__)
    tareas[sys.argv[1]](sys.argv[2], sys.argv[3])
