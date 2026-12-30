# Pack the six transparent atlas cells at native scale and 4x for zoomed views.
Add-Type -AssemblyName System.Drawing
$atlas = [Drawing.Bitmap]::new("$PSScriptRoot/DustWreck.png")
$root = "$PSScriptRoot/../../SpaceExplorers.ocf/Dust.ocs"
function Export-WreckSprite($target, $variant, $w, $h, $x, $y, $sw, $sh) {
    foreach ($scale in 1, 4) {
        $sprite = [Drawing.Bitmap]::new(($w*$scale), ($h*$scale))
        $g = [Drawing.Graphics]::FromImage($sprite)
        $g.InterpolationMode = 'HighQualityBicubic'
        $g.PixelOffsetMode = 'HighQuality'
        $g.DrawImage($atlas, [Drawing.Rectangle]::new(0,0,$sprite.Width,$sprite.Height), $x,$y,$sw,$sh,[Drawing.GraphicsUnit]::Pixel)
        $suffix = if ($scale -eq 1) {''} else {'.4'}
        $sprite.Save("$root/$target.ocd/Graphics$variant$suffix.png", [Drawing.Imaging.ImageFormat]::Png)
        $g.Dispose()
        $sprite.Dispose()
    }
}
Export-WreckSprite Wreck ''     34 22  56 161 416 262
Export-WreckSprite Wreck Engine 34 22 549 163 436 272
Export-WreckSprite Wreck Tank   34 22 1036 633 458 256
Export-WreckSprite Panel ''     16 12  55 633 419 266
Export-WreckSprite Panel Wires  16 12 545 610 430 322
Export-WreckSprite Panel Strut  16 12 1075 120 396 338
$atlas.Dispose()
