# Building and installing it

*(Español: [INSTALL.es.md](INSTALL.es.md))*

From an empty folder to the game on the console. It was followed that way, with the commands on this page, before publishing it.
Steps 2, 3, 4 and 6 take about 18 minutes on a 24-thread PC, and most of that needs nobody in front.

## 1. What the PC needs

| | |
|---|---|
| **Windows** | 10 or 11, 64-bit, and some 4 GB free on the drive you build on |
| **[Git](https://git-scm.com/downloads/win)** | Any recent version |
| **[Python](https://www.python.org/downloads/windows/)** | 3.9 or newer |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Community is enough, and free. In its installer: the **Desktop development with C++** workload, and under **Individual components**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), which its search box finds by name |
| **Your own ROM** | *Super Metroid* for the Super Nintendo, the version for Japan and the United States, which is a single one. As a `.sfc` or `.smc`, and inside a `.zip` too |

If something is missing, the scripts stop at once and say what.

**Every command on this page goes in the same place:**

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From the folder made for this, `C:\rebirth`.

## 2. Download everything

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. These lines make the folder, `C:\rebirth`, and go into it.

```powershell
mkdir C:\rebirth
cd C:\rebirth
git clone https://github.com/jajdp/supermetroid-rebirth-xbox
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\preparar.ps1
```

The folder can be another one, as long as its path is short and **has no spaces or accented letters**.

`preparar.ps1` brings the engine the game is made with, puts the Xbox support and our changes in it, and downloads what it takes to
build it and the game for Windows, just as its author publishes it. It takes about 3 minutes: it is some 260 MB.

**It worked if** it ends with a green line, `todo listo en C:\rebirth`. If it is cut halfway, run it again: what is already there is
left alone.

## 3. Build the engine

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\rebirth` (type `cd C:\rebirth` first).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\compilar.ps1
```

It takes about 14 minutes on a 24-thread PC, and longer the fewer it has. It runs at low priority, so the PC stays usable.
What it is building shows up in `registros\compilar.log`. If it is cut, run it again: it goes on from where it was.

**It worked if** the last line is `listo: C:\rebirth\motor\bin\godot.windows.template_release.x86_64.mono.exe`.

## 4. Take the assets out of your ROM

The pictures, the sound and the texts come out of **your** ROM, and it is the game itself that takes them out. Put its path in the line:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\rebirth` (type `cd C:\rebirth` first).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\recursos.ps1 -Rom 'D:\roms\Super Metroid (Japan, USA) (En,Ja).sfc'
```

It takes a minute or two.

**It worked if** it ends with `listo: C:\rebirth\paquetes\assets.zip`, some 88 MB. ⚠ It comes out of your ROM: do not share it.

If it says `This file is not the supported Super Metroid (Japan/USA, NTSC v1.0) ROM`, yours is another version, or a
modified one. The one it needs is 3,145,728 bytes long and has this SHA-256:
`12b77c4bc9c1832cee8881244659065ee1d84c70c3d29e6eaf92e6798cc2ca72`.

## 5. The certificate

A console only installs signed packages, and the signature is yours. **Once and never again**, create a certificate:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From any folder.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

It stays in your Windows user, and the console does not need a copy.

## 6. The package

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\rebirth` (type `cd C:\rebirth` first).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**It worked if** it ends with `listo: C:\rebirth\paquetes\SuperMetroidRebirth_1.0.0.0_x64.msix`, some 37 MB. Next to it, it
leaves `Microsoft.VCLibs.x64.14.00.appx`, Microsoft's C++ libraries, which the console asks for. If you already had certificates of
your own it stops and lists them: pick one with `-Certificado 'CN=My Xbox packages'`.

⚠ That package has the game inside, and its author has given it no license: it is for your consoles, not for sharing.

The package comes out with plain images: an R on a dark background. To use your own, see [ASSETS.md](ASSETS.md).

## 7. Install it

The console has to be in **Developer Mode** ([how to turn it on](https://learn.microsoft.com/windows/uwp/xbox-apps/devkit-activation)),
**with a profile signed in**, and with its portal enabled: in **Dev Home**, on the **Home** tab, **Remote Access Settings**,
tick **Enable Xbox Device Portal** and set a user name and a password. Dev Home shows the address there.

1. On the PC, open that address in a browser: `https://`, the console's numbers and `:11443` at the end. The browser warns that
   the site is not trusted, because the certificate is the console's own: go on anyway, and type that user name and password.
2. On **Home**, under **My games & apps**, press **Add**.
3. Choose `C:\rebirth\paquetes\SuperMetroidRebirth_1.0.0.0_x64.msix` and press **Next**.
4. As a dependency, choose `C:\rebirth\paquetes\Microsoft.VCLibs.x64.14.00.appx`, and press **Start**.

**It worked if** **Super Metroid Rebirth** shows up in that list. If the console says there is no room, see
[that section](#if-the-console-says-there-is-no-room).

## 8. Give it the assets

1. On the console, open **Super Metroid Rebirth**. It says that its assets are missing. Leave it open: opening it is what creates its
   folder.
2. In the portal, **File explorer** → **LocalAppData** → the folder that starts with `SuperMetroidRebirth` → `LocalState`.
3. Choose `C:\rebirth\paquetes\assets.zip` there and press **Upload**. It asks `Extract zip file contents to this directory?`:
   press **Cancel**. ⚠ If the console unpacks it, the game does not find it.

When it is done uploading, the game puts them in place by itself, in some four seconds, and starts. The first time, and after every
new package, it gets its shaders ready first: a bar that takes about 45 seconds.

**It worked if** the title comes up. The assets stay there: updating the game does not ask for them again.

## 9. Play

They are the cartridge's buttons, each in the place it had on the Super Nintendo's controller:

| What | Xbox controller |
|---|---|
| Move, crouch and look up | The D-pad or the left stick |
| Jump | **B** |
| Shoot | **Y** |
| Run | **A** |
| Choose an item, and put it away | **View** and **X** |
| Aim diagonally, up and down | **RB** and **LB** |
| Map and pause | **Menu** |
| In the menus: accept, and go back | **A** and **B** |
| On the title: **SETTINGS**, **MODS** and **QUIT** | **Y**, **LB** and **View**. The game calls them as on the Super Nintendo: X, L and SEL |
| (the port's own) Frame counter | Click the right stick, **R3**. It starts turned on, at the bottom left |

- **In another language:** on the title, **Y** → **TEXT** → **LANGUAGE**. There are English, Spanish, Brazilian Portuguese, French,
  Italian and Japanese.
- **Other buttons:** on the title, **Y** → **CONTROLS**.
- **Going out with the Xbox button:** the game waits, and if you come back to it through the guide —the **Xbox** button again, down to the
  game, and **A**— it goes on where it was. If you open it again from Dev Home, or open another game in between, the console closes it. But
  then a notice comes up, and between 8 and 16 seconds later you are **in the room you left, where you came in and with what you had on you
  then**. **B**, while the notice is there, leaves you on the title. What you pick up in a room counts once you go on to the next one, and
  in the two escapes against the clock nothing is kept.
- **Your save** is still the one you make at the stations, and nothing of the above touches it. The ones from the PC work here too:
  they are the files in the game's `saves` folder, and they go in `LocalState\saves`, with the game closed. If that folder is not there
  yet, the **File explorer** makes it with **Create New Folder**.

## 10. Update it, or remove it

**A new package**, with new images or because this recipe has changed: `git -C supermetroid-rebirth-xbox pull`, then steps 2 (only its
last line), 3 and 6 again, with the version one higher each time — the console refuses a different package with the same number, and a
lower one. Close the game and install it on top, as in step 7: the saves, the settings and the assets stay. Step 4 is only needed again
if the version of the game changes. The first time it is opened, it gets its shaders ready again, which takes some 45 seconds.

**Remove it from the console**: in Dev Home, on the game, the **View** button and **Uninstall**. ⚠ It takes **your saves** with it:
they are in `LocalState\saves`, and the portal's **File explorer** lets you download them first, one file at a time. The settings are
`LocalState\options.json`.

**From the PC**: delete `C:\rebirth` and the folder `%APPDATA%\Godot\app_userdata\Engine`, which is where the game for Windows leaves
what is its own — unless you use it on the PC too. And the certificate, if you do not want it for anything else: in `certmgr.msc`,
under **Personal**, and the copy Windows leaves under **Intermediate Certification Authorities**.

## If the console says there is no room

A program's first installation goes through a part of the console of only 5 GB, which everything you install shares. When it is almost
full it answers `There is not enough space on the disk` (`0x80070070`), however much is free elsewhere. Updates go somewhere else. So a
minimal package goes in first, the **seed**, and then the real one, which by then is an update:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\rebirth` (type `cd C:\rebirth` first).

```powershell
powershell -ExecutionPolicy Bypass -File supermetroid-rebirth-xbox\tools\empaquetar.ps1 -Version 0.9.0.0 -Semilla
```

Install `C:\rebirth\paquetes\SuperMetroidRebirth_0.9.0.0_x64-semilla.msix` as in step 7, do not open it, and do step 7 again with the
real package.

## When it goes wrong

| What you see | What it is |
|---|---|
| `A Visual Studio 2022 le falta: …` | That component is not installed: add it with the Visual Studio Installer |
| `Falta Python 3.9 o más nuevo` | There is no Python, or it is an old one. A new Windows has a `python` that only opens the Store: that is not it |
| `La carpeta … lleva espacios, eñes o acentos` | The engine cannot be built from such a path, with spaces or accented letters: use another folder, such as `C:\rebirth` |
| A step that starts with `preparar-` fails, or `No se ha podido bajar …` | There is no connection, or it was cut. Run it again |
| `compilar` fails, and its log speaks of memory (`C1060`, `C1002`) | The PC has run out of it: do step 3 again with `-Hilos 4` at the end |
| `recursos-1-sacar` fails, after `This file is not the supported Super Metroid …` | The ROM is not the one it needs (step 4) |
| The console rejects the package, or installs it and it is still the old one | The version did not go up: step 6 with a higher `-Version` |
| The game is installed, and opening it does nothing | Nobody is signed in on the console: it happens after every restart |
| It keeps saying that the assets are missing | The file is not called `assets.zip`, it is not in `LocalState`, or the console unpacked it: upload it again, with **Cancel** (step 8) |
| The picture freezes a few seconds after opening it, or the game opens twice | The console has taken the GPU away from it. Wait without touching anything: it notices in some 12 seconds and opens again by itself ([why](HOW-IT-WORKS.md#when-the-console-takes-the-gpu-away)) |
| It says that it closed last time while it was preparing its shaders, and asks you to tell its author | It crashed, or the console was turned off, halfway through the bar. Go on, and it gets them ready again. ⚠ Its author did not make this version: if it happens again, [say so here](https://github.com/jajdp/supermetroid-rebirth-xbox/issues) |

What the game says about itself is in `LocalState\uwp_boot.log`, and what it said the time before, in `uwp_boot.prev.log`.
