# Dibuja las imágenes que falten en el paquete: los mosaicos, la pantalla de carga y los tres avisos que enseña el motor
# mientras prepara los recursos. Las que ya estén se quedan como están. No se ejecuta solo: lo llama empaquetar.ps1.
param([Parameter(Mandatory)][string]$Paquete)
. (Join-Path $PSScriptRoot 'comun.ps1')
Add-Type -AssemblyName System.Drawing
$fondo    = [Drawing.Color]::FromArgb(22, 27, 40)
$amarillo = [Drawing.Color]::FromArgb(255, 224, 32)
$blanco   = [Drawing.Color]::FromArgb(240, 240, 240)
$gris     = [Drawing.Color]::FromArgb(170, 178, 196)

# Un .png de ese tamaño. $dibuja recibe con qué dibujar en él.
function New-Imagen([string]$ruta, [int]$ancho, [int]$alto, [scriptblock]$dibuja) {
    if (Test-Path -LiteralPath $ruta) { "ya estaba: $ruta"; return }
    $imagen = New-Object Drawing.Bitmap $ancho, $alto
    $lapiz = [Drawing.Graphics]::FromImage($imagen)
    $lapiz.TextRenderingHint = 'AntiAliasGridFit'
    $lapiz.Clear($fondo)
    & $dibuja $lapiz
    $imagen.Save($ruta, [Drawing.Imaging.ImageFormat]::Png)
    $lapiz.Dispose(); $imagen.Dispose()
    "dibujada: $ruta"
}

# Un renglón centrado: su texto, el tamaño de la letra en píxeles, y dónde queda su centro.
function Add-Renglon($lapiz, [string]$texto, [single]$tamano, [string]$estilo, $color, [single]$x, [single]$y) {
    $letra = New-Object Drawing.Font 'Segoe UI', $tamano, $estilo, 'Pixel'
    $tinta = New-Object Drawing.SolidBrush $color
    $centro = New-Object Drawing.StringFormat
    $centro.Alignment = 'Center'; $centro.LineAlignment = 'Center'
    $lapiz.DrawString($texto, $letra, $tinta, $x, $y, $centro)
    $letra.Dispose(); $tinta.Dispose(); $centro.Dispose()
}

# --- los mosaicos y la pantalla de carga -----------------------------------------------------------------------------
# Al doble de lo que dice su nombre: en un televisor de 4K, la consola las enseña a ese tamaño.
$tamanos = [ordered]@{
    'StoreLogo.png' = 100, 100; 'Square44x44Logo.png' = 88, 88; 'Square71x71Logo.png' = 142, 142
    'Square150x150Logo.png' = 300, 300; 'Square310x310Logo.png' = 620, 620; 'Wide310x150Logo.png' = 620, 300
    'SplashScreen.png' = 1240, 600
}
foreach ($cual in $tamanos.Keys) {
    $ancho, $alto = $tamanos[$cual]
    New-Imagen "$Paquete\Mosaicos\$cual" $ancho $alto { param($lapiz) Add-Renglon $lapiz 'R' ($alto * 0.62) 'Bold' $amarillo ($ancho / 2) ($alto / 2) }
}

# El color que más se repite en el borde de arriba de la pantalla de carga: empaquetar.ps1 lo pone alrededor.
$carga = [Drawing.Bitmap]::FromFile("$Paquete\Mosaicos\SplashScreen.png")
$borde = foreach ($i in 0..($carga.Width - 1)) { $punto = $carga.GetPixel($i, 0); '#{0:X2}{1:X2}{2:X2}' -f $punto.R, $punto.G, $punto.B }
$carga.Dispose()
$color = ($borde | Group-Object | Sort-Object Count -Descending | Select-Object -First 1).Name
Set-Content -LiteralPath "$registros\color-de-la-carga.txt" -Value $color -Encoding ascii -NoNewline
"alrededor de la pantalla de carga: $color"

# --- los avisos ------------------------------------------------------------------------------------------------------
# En inglés y en español. El motor los busca por estos nombres.
$avisos = [ordered]@{
    'preparando.png' = @(
        'Getting the game ready', 'The assets made from your ROM are being put in place.', 'It only happens once. The game starts by itself.'
        'Preparando el juego', 'Se están colocando los recursos sacados de tu ROM.', 'Solo pasa una vez. El juego empieza solo.')
    'faltan.png' = @(
        "The game's assets are missing", "Upload assets.zip to this game's LocalState folder, in the Device Portal's File explorer,", 'and press Cancel when it asks to extract it. The game goes on by itself when it arrives.'
        'Faltan los recursos del juego', 'Sube assets.zip a la carpeta LocalState de este juego, en el File explorer del Device Portal,', 'y pulsa Cancel cuando pregunte si lo descomprime. El juego sigue solo cuando llegue.')
    'fallo.png' = @(
        'The assets could not be put in place', 'assets.zip is not whole, or the console has no room left. Upload it again: this screen waits for it.', 'The exact reason is in LocalState, in uwp_boot.log.'
        'No se pudieron colocar los recursos', 'assets.zip no está entero, o no queda sitio en la consola. Vuelve a subirlo: esta pantalla lo espera.', 'El motivo exacto está en LocalState, en uwp_boot.log.')
}
foreach ($cual in $avisos.Keys) {
    $texto = $avisos[$cual]
    New-Imagen "$Paquete\Avisos\$cual" 1920 1080 {
        param($lapiz)
        Add-Renglon $lapiz 'R' 170 'Bold' $amarillo 960 170
        foreach ($i in 0, 1) {
            $arriba = 370 + 330 * $i
            Add-Renglon $lapiz $texto[3 * $i] 60 'Bold' $amarillo 960 $arriba
            Add-Renglon $lapiz $texto[3 * $i + 1] 36 'Regular' $blanco 960 ($arriba + 85)
            Add-Renglon $lapiz $texto[3 * $i + 2] 36 'Regular' $blanco 960 ($arriba + 140)
        }
        Add-Renglon $lapiz 'Super Metroid Rebirth' 28 'Regular' $gris 960 1000
    }
}
