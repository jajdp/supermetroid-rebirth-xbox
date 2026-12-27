# Lo que comparten los demás guiones: las rutas, Visual Studio, Python y cómo se cuenta cada paso. No se ejecuta solo.
#
# Todo va en una misma carpeta, la que contiene a este repositorio:
#
#   <raíz>\supermetroid-rebirth-xbox\   este repositorio
#   <raíz>\motor\       el Godot del autor del juego, con el soporte de Xbox y los cambios de esta receta   \
#   <raíz>\deps\        Mesa y las cabeceras de Direct3D 12 de Microsoft                                     |  los trae
#   <raíz>\venv\        SCons, que es quien compila el motor                                                 |  preparar.ps1
#   <raíz>\juego\       el juego para Windows, tal como lo publica su autor                                 /
#   <raíz>\paquetes\    lo que va a la consola: assets.zip (recursos.ps1) y el paquete (empaquetar.ps1)
#   <raíz>\registros\   todo lo que dice cada paso
$ErrorActionPreference = 'Stop'
(Get-Process -Id $PID).PriorityClass = 'BelowNormal'       # compila con todos los núcleos sin estorbar a lo demás

$repo      = Split-Path -Parent $PSScriptRoot
$raiz      = Split-Path -Parent $repo
$motor     = Join-Path $raiz 'motor'
$deps      = Join-Path $raiz 'deps'
$venv      = Join-Path $raiz 'venv'
$juego     = Join-Path $raiz 'juego'
$paquetes  = Join-Path $raiz 'paquetes'
$registros = Join-Path $raiz 'registros'
$programa  = Join-Path $motor 'bin\godot.windows.template_release.x86_64.mono.exe'       # lo que deja compilar.ps1
if ($raiz -notmatch '^[A-Za-z]:\\[A-Za-z0-9_.\\-]*$') {
    throw "La carpeta «$raiz» lleva espacios, eñes o acentos, y con ellos el motor no se compila: usa otra, como C:\rebirth."
}

function Confirm-Ruta([string]$ruta, [string]$que) {
    if (-not (Test-Path -LiteralPath $ruta)) { throw "No está $ruta`n   $que" }
}

# Trae a esta sesión el entorno de Visual Studio 2022.
function Import-VisualStudio {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    Confirm-Ruta $vswhere 'Falta Visual Studio 2022.'
    $piezas = [ordered]@{
        'Microsoft.VisualStudio.Component.VC.Tools.x86.x64' = 'Desktop development with C++'
        'Microsoft.VisualStudio.ComponentGroup.UWP.Support' = 'Universal Windows Platform tools'
    }
    $vs = & $vswhere -latest -products '*' -version '[17.0,18.0)' -requires @($piezas.Keys) -property installationPath
    if (-not $vs) {
        $faltan = @($piezas.Keys | Where-Object { -not (& $vswhere -products '*' -version '[17.0,18.0)' -requires $_ -property installationPath) })
        throw 'A Visual Studio 2022 le falta: ' + (@($faltan | ForEach-Object { "«$($piezas[$_])»" }) -join ', ') + '. Se añade con su instalador.'
    }
    $bat = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'
    & cmd.exe /c "`"$bat`" x64 >nul 2>&1 && set" | ForEach-Object {
        if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "Env:$($Matches[1])" -Value $Matches[2] -EA SilentlyContinue }
    }
    if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64') { throw 'vcvarsall.bat x64 no ha dejado su entorno.' }
}

# Python 3, sea por su lanzador («py») o por su nombre. El «python» de un Windows sin Python solo abre la Tienda: ese no vale.
function Find-Python {
    $ErrorActionPreference = 'SilentlyContinue'
    foreach ($orden in @('py', '-3'), @('python'), @('python3')) {
        if (-not (Get-Command $orden[0])) { continue }
        $opciones = @($orden | Select-Object -Skip 1)
        $ruta = & $orden[0] @opciones -c 'import sys; print(sys.executable if sys.version_info >= (3, 9) else 0)' 2>$null
        if ($ruta -and (Test-Path -LiteralPath $ruta)) { return $ruta }
    }
    throw 'Falta Python 3.9 o más nuevo: https://www.python.org/downloads/windows/'
}

# Ejecuta un paso guardando todo lo que dice en registros\<nombre>.log. Si falla, enseña lo que importa y se detiene.
# Sus variables empiezan todas por «paso»: la orden que recibe ve las de esta función antes que las de su propio guion.
function Invoke-Paso([string]$pasoNombre, [scriptblock]$pasoOrden) {
    New-Item -ItemType Directory -Force $registros | Out-Null
    $pasoRegistro = Join-Path $registros "$pasoNombre.log"
    Write-Host "== $pasoNombre" -ForegroundColor Cyan
    $pasoReloj = [Diagnostics.Stopwatch]::StartNew()
    $pasoAntes = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'     # para la PowerShell de Windows, un simple aviso por stderr es un error
    $global:LASTEXITCODE = 0
    $pasoSalida = New-Object IO.StreamWriter($pasoRegistro, $false, (New-Object Text.UTF8Encoding $false))
    try {
        & $pasoOrden *>&1 | ForEach-Object { $pasoSalida.WriteLine("$_") }
        $pasoCodigo = $LASTEXITCODE
    } finally { $pasoSalida.Close(); $ErrorActionPreference = $pasoAntes }
    if ($pasoCodigo) {
        $pasoMalas = @(Select-String -LiteralPath $pasoRegistro -Pattern '\berror\b|unresolved external|fatal:' | Select-Object -First 8)
        if ($pasoMalas) { $pasoMalas | ForEach-Object { Write-Host "   $($_.Line)" } }
        else { Get-Content -LiteralPath $pasoRegistro -Encoding utf8 -Tail 12 | ForEach-Object { Write-Host "   $_" } }
        throw "$pasoNombre ha fallado (código $pasoCodigo). Entero, en $pasoRegistro"
    }
    Write-Host ('   bien, {0:N0} s' -f $pasoReloj.Elapsed.TotalSeconds) -ForegroundColor Green
}
