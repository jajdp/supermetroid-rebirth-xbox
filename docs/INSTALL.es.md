# Compilarlo e instalarlo

*(English: [INSTALL.md](INSTALL.md))*

De una carpeta vacía al juego en la consola. Se siguió así, con las órdenes de esta página, antes de publicarla. Los pasos 2, 3, 4 y
6 tardan unos 18 minutos en un PC de 24 hilos, y casi todo ese rato no hace falta estar delante.

## 1. Lo que necesita el PC

| | |
|---|---|
| **Windows** | 10 u 11, de 64 bits, y unos 4 GB libres en la unidad donde se compila |
| **[Git](https://git-scm.com/downloads/win)** | Cualquier versión reciente |
| **[Python](https://www.python.org/downloads/windows/)** | 3.9 o más nuevo |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Basta el Community, que es gratis. En su instalador: la carga de trabajo **Desarrollo para el escritorio con C++** (*Desktop development with C++*) y, en **Componentes individuales**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), que su buscador encuentra por el nombre |
| **Tu propia ROM** | *Super Metroid* para Super Nintendo, la versión de Japón y Estados Unidos, que es una sola. Como `.sfc` o `.smc`, y también dentro de un `.zip` |

Si falta algo, los guiones se paran enseguida y dicen qué.

**Todas las órdenes de esta página van en el mismo sitio:**

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde la carpeta que se crea para esto, `C:\rebirth`.

## 2. Bajarlo todo

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Estas líneas crean la carpeta, `C:\rebirth`, y entran en ella.

```powershell
mkdir C:\rebirth
cd C:\rebirth
git clone https://github.com/jajdp/supermetroid-rebirth-xbox
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\preparar.ps1
```

La carpeta puede ser otra, siempre que su ruta sea corta y **no lleve espacios, eñes ni acentos**.

`preparar.ps1` trae el motor con el que está hecho el juego, le pone el soporte de Xbox y nuestros cambios, y baja lo que hace falta
para compilarlo y el juego para Windows, tal como lo publica su autor. Tarda unos 3 minutos: son unos 260 MB.

**Ha ido bien si** termina con una línea verde, `todo listo en C:\rebirth`. Si se corta a medias, vuelve a ejecutarlo: lo que ya
está se queda como está.

## 3. Compilar el motor

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\rebirth` (escribe antes `cd C:\rebirth`).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\compilar.ps1
```

Tarda unos 14 minutos en un PC de 24 hilos, y más cuantos menos tenga. Va con prioridad baja, así que el PC se puede seguir
usando. Lo que va compilando se ve en `registros\compilar.log`. Si se corta, vuelve a ejecutarlo: sigue por donde iba.

**Ha ido bien si** la última línea es `listo: C:\rebirth\motor\bin\godot.windows.template_release.x86_64.mono.exe`.

## 4. Sacar los recursos de tu ROM

Los dibujos, el sonido y los textos salen de **tu** ROM, y los saca el propio juego. Pon en la línea su ruta:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\rebirth` (escribe antes `cd C:\rebirth`).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\recursos.ps1 -Rom 'D:\roms\Super Metroid (Japan, USA) (En,Ja).sfc'
```

Tarda uno o dos minutos.

**Ha ido bien si** termina con `listo: C:\rebirth\paquetes\assets.zip`, de unos 88 MB. ⚠ Sale de tu ROM: no lo compartas.

Si dice `This file is not the supported Super Metroid (Japan/USA, NTSC v1.0) ROM`, la tuya es de otra versión, o está
modificada. La que hace falta tiene 3 145 728 bytes y este SHA-256:
`12b77c4bc9c1832cee8881244659065ee1d84c70c3d29e6eaf92e6798cc2ca72`.

## 5. El certificado

Una consola solo instala paquetes firmados, y la firma es tuya. **Una vez y nunca más**, crea un certificado:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde cualquier carpeta.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

Se queda en tu usuario de Windows, y la consola no necesita una copia.

## 6. El paquete

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\rebirth` (escribe antes `cd C:\rebirth`).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**Ha ido bien si** termina con `listo: C:\rebirth\paquetes\SuperMetroidRebirth_1.0.0.0_x64.msix`, de unos 37 MB. Al lado deja
`Microsoft.VCLibs.x64.14.00.appx`, las bibliotecas de C++ de Microsoft, que la consola pide. Si ya tenías otros certificados tuyos,
se para y los enumera: elige uno con `-Certificado 'CN=My Xbox packages'`.

⚠ Ese paquete lleva dentro el juego, y su autor no le ha puesto licencia: es para tus consolas, no para compartirlo.

El paquete sale con unas imágenes sencillas: una R sobre un fondo oscuro. Para poner las tuyas, mira [ASSETS.es.md](ASSETS.es.md).

## 7. Instalarlo

La consola tiene que estar en **modo desarrollador** ([cómo se activa](https://learn.microsoft.com/es-es/windows/uwp/xbox-apps/devkit-activation)),
**con un perfil iniciado** y con su portal encendido: en **Dev Home**, pestaña **Home**, **Remote Access Settings**, marca
**Enable Xbox Device Portal** y pon un usuario y una contraseña. La dirección la enseña ahí el propio Dev Home.

1. En el PC, abre esa dirección en un navegador: `https://`, los números de la consola y `:11443` al final. El navegador avisa de
   que el sitio no es de confianza, porque el certificado es de la propia consola: sigue adelante y escribe ese usuario y esa
   contraseña.
2. En **Home**, dentro de **My games & apps**, pulsa **Add**.
3. Elige `C:\rebirth\paquetes\SuperMetroidRebirth_1.0.0.0_x64.msix` y pulsa **Next**.
4. Como dependencia, elige `C:\rebirth\paquetes\Microsoft.VCLibs.x64.14.00.appx`, y pulsa **Start**.

**Ha ido bien si** **Super Metroid Rebirth** aparece en esa lista. Si la consola dice que no hay sitio, mira
[ese apartado](#si-la-consola-dice-que-no-hay-sitio).

## 8. Darle los recursos

1. En la consola, abre **Super Metroid Rebirth**. Dice que faltan los recursos. Déjalo abierto: abrirlo es lo que crea su carpeta.
2. En el portal, **File explorer** → **LocalAppData** → la carpeta que empieza por `SuperMetroidRebirth` → `LocalState`.
3. Elige ahí `C:\rebirth\paquetes\assets.zip` y pulsa **Upload**. Pregunta `Extract zip file contents to this directory?`:
   pulsa **Cancel**. ⚠ Si lo descomprime la consola, el juego no lo encuentra.

Cuando termina de subir, el juego lo coloca él solo, en unos cuatro segundos, y empieza. La primera vez, y después de cada paquete
nuevo, prepara antes sus sombreadores: una barra que tarda unos 45 segundos.

**Ha ido bien si** sale el título. Los recursos se quedan ahí: al actualizar el juego no hay que volver a subirlos.

## 9. Jugar

Son los botones del cartucho, cada uno en el sitio que tenía en el mando de la Super Nintendo:

| Qué | Mando de Xbox |
|---|---|
| Moverse, agacharse y mirar arriba | La cruceta o la palanca izquierda |
| Saltar | **B** |
| Disparar | **Y** |
| Correr | **A** |
| Elegir objeto, y cancelarlo | **Ver** y **X** |
| Apuntar en diagonal, hacia arriba y hacia abajo | **RB** y **LB** |
| Mapa y pausa | **Menú** |
| En los menús: confirmar, y volver | **A** y **B** |
| En el título: **SETTINGS**, **MODS** y **QUIT** | **Y**, **LB** y **Ver**. El juego los nombra como en la Super Nintendo: X, L y SEL |
| (propio del port) Contador de fotogramas | Pulsar la palanca derecha, **R3**. Empieza encendido, abajo a la izquierda |

- **En español:** en el título, **Y** → **TEXT** → **LANGUAGE**. Hay inglés, español, portugués de Brasil, francés, italiano y
  japonés.
- **Otros botones:** en el título, **Y** → **CONTROLS**.
- **Salir con el botón Xbox:** el juego espera, y si vuelves a él por la guía —otra vez el botón **Xbox**, bajar hasta el juego y **A**—
  sigue donde estaba. Si lo abres otra vez desde Dev Home, o abres otro juego entre medias, la consola lo cierra. Pero entonces sale un
  aviso y, entre 8 y 16 segundos después, estás **en la sala donde lo dejaste, por donde entraste y con lo que llevabas al entrar**. **B**,
  mientras está el aviso, te deja en el título. Lo que recojas en una sala cuenta al pasar a la siguiente, y en las dos huidas
  contrarreloj no se guarda nada.
- **Tu partida** sigue siendo la que guardas en las estaciones, y nada de lo anterior la toca. Las del PC también valen: son los
  archivos de la carpeta `saves` del juego, y van en `LocalState\saves`, con el juego cerrado. Si esa carpeta no está todavía, el
  **File explorer** la crea con **Create New Folder**.

## 10. Actualizarlo o quitarlo

**Un paquete nuevo**, con otras imágenes o porque esta receta ha cambiado: `git -C supermetroid-rebirth-xbox pull`, y después otra
vez los pasos 2 (solo su última línea), 3 y 6, subiendo la versión cada vez: la consola no admite un paquete distinto con el mismo
número, ni uno más bajo. Cierra el juego e instálalo encima, como en el paso 7: las partidas, los ajustes y los recursos se quedan.
El paso 4 solo hace falta otra vez si cambia la versión del juego. La primera vez que se abre prepara otra vez sus sombreadores, que son
unos 45 segundos.

**Quitarlo de la consola**: en Dev Home, sobre el juego, el botón **Ver** y **Uninstall**. ⚠ Se lleva **tus partidas**: están en
`LocalState\saves`, y el **File explorer** del portal deja bajarlas antes, archivo por archivo. Los ajustes son
`LocalState\options.json`.

**Del PC**: borra `C:\rebirth` y la carpeta `%APPDATA%\Godot\app_userdata\Engine`, que es donde el juego para Windows deja lo suyo
—si no lo usas también en el PC—. Y el certificado, si no lo quieres para nada más: en `certmgr.msc`, dentro de **Personal**, y la
copia que Windows deja en **Entidades de certificación intermedias**.

## Si la consola dice que no hay sitio

La primera instalación de un programa pasa por una zona de la consola de solo 5 GB, que comparten todos los que instales. Si está casi
llena contesta `There is not enough space on the disk` (`0x80070070`), aunque quede sitio de sobra en el resto. Las actualizaciones
van a otro lado. Así que se instala primero un paquete mínimo, la **semilla**, y después el de verdad, que ya es una actualización:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\rebirth` (escribe antes `cd C:\rebirth`).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\empaquetar.ps1 -Version 0.9.0.0 -Semilla
```

Instala `C:\rebirth\paquetes\SuperMetroidRebirth_0.9.0.0_x64-semilla.msix` como en el paso 7, no lo abras, y repite el paso 7 con el
paquete de verdad.

## Cuando algo sale mal

| Lo que ves | Lo que es |
|---|---|
| `A Visual Studio 2022 le falta: …` | Ese componente no está instalado: añádelo con el instalador de Visual Studio |
| `Falta Python 3.9 o más nuevo` | No hay Python, o es viejo. Un Windows nuevo trae un `python` que solo abre la Tienda: ese no vale |
| `La carpeta … lleva espacios, eñes o acentos` | El motor no se puede compilar desde una ruta así: usa otra carpeta, como `C:\rebirth` |
| Falla un paso que empieza por `preparar-`, o `No se ha podido bajar …` | No hay conexión, o se ha cortado. Vuelve a ejecutarlo |
| Falla `compilar`, y su registro habla de memoria (`C1060`, `C1002`) | El PC se ha quedado sin ella: repite el paso 3 con `-Hilos 4` al final |
| Falla `recursos-1-sacar`, después de `This file is not the supported Super Metroid …` | La ROM no es la que hace falta (paso 4) |
| La consola rechaza el paquete, o lo instala y sigue siendo el de antes | La versión no ha subido: el paso 6 con un `-Version` más alto |
| El juego está instalado, y al abrirlo no hace nada | No hay ningún perfil iniciado en la consola: pasa después de cada reinicio |
| Sigue diciendo que faltan los recursos | El archivo no se llama `assets.zip`, no está en `LocalState`, o lo descomprimió la consola: súbelo otra vez, con **Cancel** (paso 8) |
| La imagen se congela a los pocos segundos de abrirlo, o el juego se abre dos veces | La consola le ha quitado la gráfica. Espera sin tocar nada: se da cuenta en unos 12 segundos y se abre otra vez solo ([por qué](HOW-IT-WORKS.es.md#cuando-la-consola-le-quita-la-gráfica)) |
| Dice que se cerró la última vez mientras preparaba sus shaders, y pide que se lo cuentes a su autor | Se cayó, o se apagó la consola, a mitad de la barra. Sigue, y los prepara otra vez. ⚠ Su autor no hizo esta versión: si vuelve a pasar, [dilo aquí](https://github.com/jajdp/supermetroid-rebirth-xbox/issues) |

Lo que el juego cuenta de sí mismo está en `LocalState\uwp_boot.log`, y lo de la vez anterior, en `uwp_boot.prev.log`.
