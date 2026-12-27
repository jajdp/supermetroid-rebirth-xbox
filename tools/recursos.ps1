# Saca de tu ROM los recursos del juego —los dibujos, el sonido y los textos— y los deja en paquetes\assets.zip
#   recursos.ps1 -Rom 'D:\roms\Super Metroid (Japan, USA) (En,Ja).sfc'
#
# Los saca el propio juego para Windows, sin abrir su ventana. Vale el .sfc o el .smc, y también dentro de un .zip.
# Solo hace falta una vez, y otra si cambia la versión del juego. ⚠ Salen de tu ROM: ese archivo es tuyo y no se comparte.
param([Parameter(Mandatory)][string]$Rom)
. (Join-Path $PSScriptRoot 'comun.ps1')
Confirm-Ruta "$juego\SuperMetroidRebirth.exe" 'Falta el juego para Windows: ejecuta preparar.ps1.'
Confirm-Ruta $Rom 'Es la ruta que has escrito para tu ROM.'
$Rom = (Get-Item -LiteralPath $Rom).FullName
$python = Find-Python

$dice = Join-Path $registros 'recursos-juego.log'
New-Item -ItemType Directory -Force $registros, $paquetes | Out-Null
Invoke-Paso 'recursos-1-sacar' {
    $proceso = Start-Process -FilePath "$juego\SuperMetroidRebirth.exe" -WorkingDirectory $juego -Wait -PassThru `
        -ArgumentList "--headless -- --prepare `"--source=$Rom`"" -RedirectStandardOutput $dice -RedirectStandardError "$dice.errores"
    # Los avisos de Godot salen siempre, también cuando todo va bien, y taparían lo que dice el juego: se quedan en esos dos.
    Get-Content -LiteralPath $dice, "$dice.errores" -Encoding utf8 | Where-Object { $_ -notmatch '^(ERROR|WARNING): |^\s+at: ' }
    $global:LASTEXITCODE = $proceso.ExitCode
}
Invoke-Paso 'recursos-2-juntar' {
    & $python -X utf8 (Join-Path $PSScriptRoot 'piezas.py') recursos "$juego\assets" "$paquetes\assets.zip"
}
Write-Host ('listo: {0}  ({1:N1} MB)' -f "$paquetes\assets.zip", ((Get-Item -LiteralPath "$paquetes\assets.zip").Length / 1MB)) -ForegroundColor Green
