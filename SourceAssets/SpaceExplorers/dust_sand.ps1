# Generate a periodic grain field in the palette of OpenClonk sand.
# Run with pwsh from any directory on Windows.
Add-Type -AssemblyName System.Drawing
$tile = [Drawing.Bitmap]::new(256, 256, [Drawing.Imaging.PixelFormat]::Format24bppRgb)
$random = [Random]::new(4709)
for ($y = 0; $y -lt 256; ++$y) {
    $v = $y * [Math]::PI / 128
    for ($x = 0; $x -lt 256; ++$x) {
        $u = $x * [Math]::PI / 128
        $ripple = [Math]::Sin(13*$v + 1.6*[Math]::Sin(2*$u + $v)) + [Math]::Sin(3*$u - 5*$v)
        $grain = $random.Next(-8,9) + $random.Next(-6,7)
        $value = [int](2*$ripple + $grain)
        $tile.SetPixel($x, $y, [Drawing.Color]::FromArgb((225+$value), (199+$value), (161+$value)))
    }
}
$tile.Save("$PSScriptRoot/../../SpaceExplorers.ocf/Dust.ocs/Material.ocg/dune.png", [Drawing.Imaging.ImageFormat]::Png)
$tile.Dispose()
