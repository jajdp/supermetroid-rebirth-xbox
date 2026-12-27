# Trae el motor, el juego para Windows y lo que hace falta para compilar, en las versiones con las que está probado, y pone
# en el motor los cambios de esta receta. Se puede repetir: lo que ya está se queda como está, y si la receta ha cambiado,
# pone los cambios nuevos. No baja nada de Nintendo.
#
# ⚠ Lo que cambies a mano en motor\ se pierde cuando la receta cambia.
. (Join-Path $PSScriptRoot 'comun.ps1')
if (-not (Get-Command git -EA SilentlyContinue)) { throw 'Falta Git: https://git-scm.com/downloads/win' }
$python = Find-Python
$env:GIT_TERMINAL_PROMPT = '0'             # si una dirección ya no existe, que falle en vez de pedir una contraseña
$descargas = Join-Path $raiz 'descargas'

# Un archivo, comprobado por su SHA-256.
function Get-Archivo([string]$url, [string]$destino, [string]$huella) {
    if (-not (Test-Path -LiteralPath $destino)) {
        New-Item -ItemType Directory -Force (Split-Path -Parent $destino) | Out-Null
        & curl.exe --fail -sSL -o "$destino.parte" $url
        if ($LASTEXITCODE) { throw "No se ha podido bajar $url" }
        Move-Item -LiteralPath "$destino.parte" $destino -Force
    }
    $es = (Get-FileHash -LiteralPath $destino -Algorithm SHA256).Hash
    if ($es -ne $huella) { throw "$destino no es el archivo que se esperaba (SHA-256 $es): apártalo y repite." }
}

# Un .zip, descomprimido en su sitio. Lo que haya que hacerle va en $antes: así, en su sitio solo hay carpetas terminadas.
function Get-Carpeta([string]$nombre, [string]$destino, [string]$url, [string]$huella, [scriptblock]$antes) {
    if (Test-Path -LiteralPath $destino) { Write-Host "== $nombre ya estaba" -ForegroundColor Cyan; return }
    Write-Host "== $nombre" -ForegroundColor Cyan
    Get-Archivo $url "$descargas\$nombre.zip" $huella
    New-Item -ItemType Directory -Force "$descargas\$nombre", (Split-Path -Parent $destino) | Out-Null
    & "$env:SystemRoot\System32\tar.exe" -xf "$descargas\$nombre.zip" -C "$descargas\$nombre"
    if ($LASTEXITCODE) { throw "No se ha podido descomprimir $nombre.zip" }
    if ($antes) { & $antes "$descargas\$nombre" }
    Move-Item -LiteralPath "$descargas\$nombre" $destino
    Write-Host '   bien' -ForegroundColor Green
}

# --- el motor --------------------------------------------------------------------------------------------------------
# Con sus finales de línea tal como los publica su autor: los parches cuentan con ellos.
$version = '81e0a98c51bd5191c924219f525198c53cb583d5'       # Godot 4.7.2, con lo que le ha añadido el autor del juego
$cambios = @('01-xbox-support.patch', '02-rebirth.patch' | ForEach-Object { Join-Path $repo "patches\$_" })
$nuevos = [ordered]@{
    'uwp_resume.cpp' = 'platform\windows'; 'uwp_resume.h' = 'platform\windows'
    'pipeline_recipes.cpp' = 'drivers\d3d12'; 'pipeline_recipes.h' = 'drivers\d3d12'
}
$huellas = @($cambios) + @($nuevos.Keys | ForEach-Object { Join-Path $repo "src\$_" }) |
    ForEach-Object { (Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash }
$receta = @($version) + @($huellas) -join ' '
$marca = Join-Path $motor '.git\receta.txt'                 # lo que lleva puesto; se escribe lo último
if ((Test-Path -LiteralPath $marca) -and (Get-Content -LiteralPath $marca -Raw).Trim() -eq $receta) {
    Write-Host '== el motor ya estaba' -ForegroundColor Cyan
} else {
    Invoke-Paso 'preparar-1-motor' {
        if (-not (Test-Path -LiteralPath "$motor\.git")) { & git init -q $motor }
        & git -C $motor config core.autocrlf false
        & git -C $motor cat-file -e "$version^{commit}"
        if ($LASTEXITCODE) { & git -C $motor fetch -q --depth 1 'https://github.com/MrJackSpade/godot' $version }
    }
    Invoke-Paso 'preparar-2-cambios' {
        & git -C $motor reset -q --hard $version
        foreach ($uno in $cambios) {
            if ($LASTEXITCODE -eq 0) { & git -C $motor apply --index --whitespace=nowarn $uno }
        }
    }
    foreach ($uno in $nuevos.Keys) { Copy-Item -LiteralPath (Join-Path $repo "src\$uno") -Destination (Join-Path $motor $nuevos[$uno]) -Force }
    Set-Content -LiteralPath $marca -Value $receta -Encoding ascii
}

# --- con qué se compila ----------------------------------------------------------------------------------------------
# Mesa traduce los sombreadores de Godot a los de Direct3D 12. Esta es la que Godot publica ya compilada, y lo está para el CRT
# estático; en un programa para la consola va el dinámico, y el soporte de Xbox trae con qué adaptarla.
Get-Carpeta 'mesa' "$deps\mesa-x86_64-msvc" 'https://github.com/godotengine/godot-nir-static/releases/download/25.3.1-3/godot-nir-static-x86_64-msvc-release.zip' `
    'F7796C97657FAB348774906DC938BB46FBFD1E45434244141FC8886E5E4B5530' {
    param($carpeta)
    & $python -X utf8 "$motor\xbox\patch_static_crt_lib.py" "$carpeta\bin\libNIR.windows.x86_64.lib" | Out-Null
    if ($LASTEXITCODE) { throw 'No se ha podido adaptar la biblioteca de Mesa' }
}
# Las cabeceras de Direct3D 12 de Microsoft. Ninguna de sus DLL va en el paquete.
Get-Carpeta 'agility-sdk' "$deps\agility_sdk" 'https://www.nuget.org/api/v2/package/Microsoft.Direct3D.D3D12/1.618.5' `
    '0027FC24F947C48DBDED13ADA7D280BE221EB651644E23A8A476F0F1F0A079DD'
if (Test-Path -LiteralPath "$venv\Lib\site-packages\SCons") { Write-Host '== scons ya estaba' -ForegroundColor Cyan } else {
    Invoke-Paso 'preparar-3-scons' {
        & $python -m venv $venv
        if ($LASTEXITCODE -eq 0) { & "$venv\Scripts\python.exe" -m pip install --quiet --disable-pip-version-check 'scons==4.11.1' }
    }
}

# --- el juego --------------------------------------------------------------------------------------------------------
Get-Carpeta 'juego' $juego 'https://github.com/MrJackSpade/SuperMetroidDecomp/releases/download/v2.1.8/SuperMetroid-Rebirth-windows-x64.zip' `
    '502B4997927BAF7942A7DB6249BD9899472669CDDC82E74F3D8193DBEAA54B34'

Write-Host "todo listo en $raiz. La carpeta «descargas» ya no hace falta." -ForegroundColor Green
