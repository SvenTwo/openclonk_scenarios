# Transparent visor material in projected UV space. Successive stages add fractures.
Add-Type -AssemblyName System.Drawing
$dest = Resolve-Path "$PSScriptRoot/../../SpaceExplorers.ocf/AsteroidBelt.ocs/BeltBoss.ocd"
$glass = [Drawing.Bitmap]::new(256,256)
$g = [Drawing.Graphics]::FromImage($glass)
$g.SmoothingMode = 'AntiAlias'
$g.Clear([Drawing.Color]::FromArgb(42,68,195,255))
$g.DrawArc([Drawing.Pen]::new([Drawing.Color]::FromArgb(200,209,255,255),6),18,22,220,212,188,66)
$g.DrawArc([Drawing.Pen]::new([Drawing.Color]::FromArgb(130,203,255,255),4),26,31,204,194,208,31)
$g.DrawArc([Drawing.Pen]::new([Drawing.Color]::FromArgb(156,91,203,255),7),14,19,228,218,33,117)
function Add-Fracture([string[]]$points) {
    $g.DrawLines([Drawing.Pen]::new([Drawing.Color]::FromArgb(219,18,42,65),9),[Drawing.Point[]]$points)
    $g.DrawLines([Drawing.Pen]::new([Drawing.Color]::White,4),[Drawing.Point[]]$points)
}
$glass.Save("$dest/Visor0.png",[Drawing.Imaging.ImageFormat]::Png)
Add-Fracture '78,8','82,46','66,63','94,94','79,129'
Add-Fracture '66,63','41,69','16,111'
Add-Fracture '94,94','124,82','155,91'
$glass.Save("$dest/Visor1.png",[Drawing.Imaging.ImageFormat]::Png)
Add-Fracture '79,129','109,160','86,193','93,245'
Add-Fracture '109,160','152,169','164,139','223,118'
Add-Fracture '86,193','47,184','4,158'
Add-Fracture '152,169','168,207','202,220'
Add-Fracture '155,91','145,62','171,51','176,6'
$glass.Save("$dest/Visor2.png",[Drawing.Imaging.ImageFormat]::Png)
$g.Dispose()
$glass.Dispose()
