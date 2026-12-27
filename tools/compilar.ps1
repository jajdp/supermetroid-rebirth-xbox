# Compila el motor para la consola: motor\bin\godot.windows.template_release.x86_64.mono.exe
#   compilar.ps1
#   compilar.ps1 -Hilos 4      si el PC se queda sin memoria, o para que estorbe menos
#
# Si se corta, o si cambia algo, se repite y sigue por donde iba: solo compila lo que hace falta.
param([ValidateRange(1, 256)][int]$Hilos)
. (Join-Path $PSScriptRoot 'comun.ps1')
Confirm-Ruta "$motor\.git\receta.txt" 'Falta el motor, o está a medias: ejecuta preparar.ps1.'
Confirm-Ruta "$deps\mesa-x86_64-msvc" 'Falta Mesa: ejecuta preparar.ps1.'
Confirm-Ruta "$deps\agility_sdk" 'Faltan las cabeceras de Direct3D 12: ejecuta preparar.ps1.'
Confirm-Ruta "$venv\Lib\site-packages\SCons" 'Falta SCons: ejecuta preparar.ps1.'
Import-VisualStudio

# Uno por núcleo, salvo que no haya memoria para tantos: se cuenta 1 GB para cada uno, y ninguno pasa de 0,8.
if (-not $Hilos) {
    $memoria = [int]((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
    $Hilos = [Math]::Max(1, [Math]::Min([Environment]::ProcessorCount, $memoria))
}
$d = $deps.Replace('\', '/')
$opciones = @(
    'platform=windows', 'uwp=yes', 'target=template_release', 'arch=x86_64'
    'd3d12=yes', 'vulkan=no', 'opengl3=no', 'angle=no', 'sdl=no', 'xaudio2=yes', 'accesskit=no', 'winrt=no'
    'use_static_cpp=no', 'lto=none', 'debug_symbols=no', 'linkflags=/MAP'
    # Con «yes», el valor de fábrica, lo que dice el compilador pasa por un archivo temporal cuya ruta va sin comillas: si tu
    # usuario de Windows lleva un espacio, todo falla con «Access is denied».
    'silence_msvc=no'
    "mesa_libs=$d/mesa", "agility_sdk_path=$d/agility_sdk", "pix_path=$d/nada"
    # El juego está hecho en C#: sin este módulo no arranca. Los demás no los usa.
    'module_mono_enabled=yes', 'disable_xr=yes'
    'module_camera_enabled=no', 'module_upnp_enabled=no', 'module_webrtc_enabled=no', 'module_openxr_enabled=no'
    'module_mobile_vr_enabled=no', 'module_webxr_enabled=no', 'module_raycast_enabled=no', 'module_objectdb_profiler_enabled=no'
    'module_theora_enabled=no', 'module_enet_enabled=no', 'module_multiplayer_enabled=no', 'module_websocket_enabled=no'
)
Write-Host "compilando con $Hilos a la vez" -ForegroundColor Cyan
Push-Location $motor
try { Invoke-Paso 'compilar' { & "$venv\Scripts\python.exe" -m SCons @opciones "-j$Hilos" } }
finally { Pop-Location }

Confirm-Ruta $programa 'La compilación no ha dejado el programa.'
# Un programa sin esa marca da un paquete que no se instala, y la consola no dice que sea por eso.
if (-not (& dumpbin /HEADERS $programa | Select-String -Pattern 'App Container' -Quiet)) { throw "$programa no es para la consola" }
Write-Host ('listo: {0}  ({1:N1} MB)' -f $programa, ((Get-Item -LiteralPath $programa).Length / 1MB)) -ForegroundColor Green
