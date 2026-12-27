# Arma y firma lo que se instala en la consola: paquetes\SuperMetroidRebirth_<versión>_x64.msix
#   empaquetar.ps1 -Version 1.0.0.0
#   empaquetar.ps1 -Version 0.9.0.0 -Semilla     un paquete mínimo, que solo hace falta si la consola dice que no hay sitio
#                                                la primera vez (docs\INSTALL)
#
# La versión tiene que subir en cada paquete nuevo: la consola no cambia uno por otro que lleve la misma, ni una más baja.
# ⚠ Lleva dentro el juego, que no tiene licencia: el paquete es para tus consolas, y no se comparte.
param(
    [Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+\.\d+$')][string]$Version,
    # El certificado de firma: su asunto («CN=...») o su huella. Si solo tienes uno, no hace falta decirlo.
    [string]$Certificado,
    [switch]$Semilla
)
. (Join-Path $PSScriptRoot 'comun.ps1')
if (-not $Semilla) {
    Confirm-Ruta $programa 'Falta el motor compilado: ejecuta antes compilar.ps1.'
    Confirm-Ruta "$juego\SuperMetroidRebirth.exe" 'Falta el juego para Windows: ejecuta preparar.ps1.'
}
$python = Find-Python
Import-VisualStudio

# --- con qué se firma ------------------------------------------------------------------------------------------------
$mios = @(Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Where-Object { $_.HasPrivateKey -and $_.NotAfter -gt (Get-Date) })
if ($Certificado) { $mios = @($mios | Where-Object { $_.Subject -eq $Certificado -or $_.Thumbprint -eq $Certificado }) }
if ($mios.Count -eq 0) { throw 'No hay ningún certificado con el que firmar. La guía de instalación dice cómo se crea uno.' }
if ($mios.Count -gt 1) {
    $mios | ForEach-Object { Write-Host "   $($_.Subject)   $($_.Thumbprint)" }
    throw 'Hay varios certificados de firma: elige uno con -Certificado «CN=...» o con su huella.'
}
$cert = $mios[0]

# --- el montaje ------------------------------------------------------------------------------------------------------
[xml]$x = Get-Content -LiteralPath "$repo\package\Package.appxmanifest" -Raw -Encoding utf8
$x.Package.Identity.Version = $Version
$x.Package.Identity.Publisher = $cert.Subject
$nombre = "$($x.Package.Identity.Name)_${Version}_x64" + $(if ($Semilla) { '-semilla' })
$montaje = Join-Path $paquetes "montaje\$nombre"
if (Test-Path -LiteralPath $montaje) { Remove-Item -LiteralPath $montaje -Recurse -Force }      # nada de la vez anterior
New-Item -ItemType Directory -Force "$montaje\Mosaicos", "$montaje\Avisos", "$montaje\data_Engine_windows_x86_64" | Out-Null

# Las imágenes: las tuyas, si las hay, y las que falten, dibujadas. ⚠ Su carpeta no puede llamarse «Assets», como es costumbre:
# para Windows es la misma que «assets», y el motor creería que los recursos de tu ROM vienen dentro del paquete.
foreach ($cuales in 'Mosaicos', 'Avisos') {
    if (Test-Path -LiteralPath "$repo\package\$cuales") { Copy-Item -Path "$repo\package\$cuales\*.png" -Destination "$montaje\$cuales" -Force }
}
Invoke-Paso 'empaquetar-1-imagenes' { & (Join-Path $PSScriptRoot 'imagenes.ps1') -Paquete $montaje }
# Alrededor de la pantalla de carga, su mismo color: así no se nota dónde acaba la imagen.
$x.Package.Applications.Application.VisualElements.SplashScreen.BackgroundColor = [IO.File]::ReadAllText("$registros\color-de-la-carga.txt").Trim()
$x.Save("$montaje\AppxManifest.xml")

if ($Semilla) {
    Invoke-Paso 'empaquetar-2-semilla' {
        & cl /nologo /O1 /GS- /Zl "$repo\src\semilla.c" "/Fo$montaje.obj" /link /NODEFAULTLIB /ENTRY:wWinMain `
            /SUBSYSTEM:WINDOWS /APPCONTAINER "/OUT:$montaje\game.exe"
    }
} else {
    Copy-Item -LiteralPath $programa -Destination "$montaje\game.exe" -Force
    Copy-Item -LiteralPath "$juego\data_Engine_windows_x86_64\Engine.dll" -Destination "$montaje\data_Engine_windows_x86_64" -Force
    Invoke-Paso 'empaquetar-2-juego' {
        & $python -X utf8 (Join-Path $PSScriptRoot 'piezas.py') pck "$juego\SuperMetroidRebirth.exe" "$montaje\game.pck"
    }
}

# --- empaquetar y firmar ---------------------------------------------------------------------------------------------
$msix = Join-Path $paquetes "$nombre.msix"
Invoke-Paso 'empaquetar-3-paquete' { & makeappx pack /o /d $montaje /p $msix }
Invoke-Paso 'empaquetar-4-firma' { & signtool sign /fd SHA256 /sha1 $cert.Thumbprint $msix }
# Las bibliotecas de C++ de Microsoft, que el paquete pide aparte: vienen con Visual Studio.
$vclibs = Join-Path $env:ExtensionSdkDir 'Microsoft.VCLibs\14.0\Appx\Retail\x64\Microsoft.VCLibs.x64.14.00.appx'
Confirm-Ruta $vclibs 'Es la biblioteca que el paquete necesita, y tendría que venir con Visual Studio.'
Copy-Item -LiteralPath $vclibs -Destination $paquetes -Force
Write-Host ('listo: {0}  ({1:N1} MB), firmado por {2}' -f $msix, ((Get-Item -LiteralPath $msix).Length / 1MB), $cert.Subject) -ForegroundColor Green
Write-Host "       con lo que necesita al lado: $(Split-Path -Leaf $vclibs)" -ForegroundColor Green
