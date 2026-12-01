param([string]$Out)
Add-Type -AssemblyName System.Drawing
$W=1920; $H=1080
$bmp = New-Object System.Drawing.Bitmap $W,$H
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAliasGridFit'

# Fond : degrade vert olive sombre
$rect = New-Object System.Drawing.Rectangle 0,0,$W,$H
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect,([System.Drawing.Color]::FromArgb(255,28,34,24)),([System.Drawing.Color]::FromArgb(255,12,14,11)),45
$g.FillRectangle($bg,$rect)

# Quadrillage type carte
$gridPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(40,190,200,170)),1
for($x=0;$x -le $W;$x+=96){ $g.DrawLine($gridPen,$x,0,$x,$H) }
for($y=0;$y -le $H;$y+=96){ $g.DrawLine($gridPen,0,$y,$W,$y) }

# Trajectoire en arc (pointilles) de la batterie vers la cible
$orange = [System.Drawing.Color]::FromArgb(255,235,140,40)
$arcPen = New-Object System.Drawing.Pen $orange,6
$arcPen.DashStyle = 'Dash'
$g.DrawBezier($arcPen, 250,900, 600,420, 1150,380, 1480,620)

# Batterie (triangle) au depart
$pts = [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 250,860),(New-Object System.Drawing.PointF 215,925),(New-Object System.Drawing.PointF 285,925))
$g.FillPolygon((New-Object System.Drawing.SolidBrush $orange),$pts)

# Cible : reticule
$tx=1480; $ty=680
$redPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,220,60,50)),6
foreach($r in 60,120,180){ $g.DrawEllipse($redPen,$tx-$r,$ty-$r,2*$r,2*$r) }
$g.DrawLine($redPen,$tx-230,$ty,$tx+230,$ty); $g.DrawLine($redPen,$tx,$ty-230,$tx,$ty+230)
# Impacts
$imp = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(230,255,200,90))
foreach($p in @(@(1440,650),@(1530,720),@(1470,760),@(1560,640),@(1400,710))){ $g.FillEllipse($imp,$p[0]-14,$p[1]-14,28,28) }

# Textes
$white = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,235,235,225))
$fTitle = New-Object System.Drawing.Font "Arial Black",120,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)
$fSub = New-Object System.Drawing.Font "Arial",52,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)
$fVer = New-Object System.Drawing.Font "Consolas",40,([System.Drawing.FontStyle]::Regular),([System.Drawing.GraphicsUnit]::Pixel)
$g.DrawString("ARTY SUPPORT",$fTitle,$white,110,90)
$g.DrawString(("Appui feu simul" + [char]0xE9 + "  -  Coop vs IA"),$fSub,(New-Object System.Drawing.SolidBrush $orange),120,260)
$g.DrawString(("HE  |  FUMIG" + [char]0xC8 + "NE  |  " + [char]0xC9 + "CLAIRANT  |  SOUS-MUNITIONS"),$fVer,$white,124,345)
$g.DrawString("GRID 01438 03102     v0.2.0",$fVer,(New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(200,190,200,170))),1180,980)

$bmp.Save($Out,[System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
