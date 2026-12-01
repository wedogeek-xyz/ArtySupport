param([string]$Out)
Add-Type -AssemblyName System.Drawing
$b = New-Object System.Drawing.Bitmap 400,300; $g=[System.Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'
$r = New-Object System.Drawing.Rectangle 0,0,400,300
$g.FillRectangle((New-Object System.Drawing.Drawing2D.LinearGradientBrush $r,([System.Drawing.Color]::FromArgb(255,46,54,38)),([System.Drawing.Color]::FromArgb(255,18,21,16)),90),$r)
$p = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(35,200,210,180)),1
for($x=0;$x -le 400;$x+=25){$g.DrawLine($p,$x,0,$x,300)}; for($y=0;$y -le 300;$y+=25){$g.DrawLine($p,0,$y,400,$y)}
$orange=[System.Drawing.Color]::FromArgb(255,235,140,40); $light=[System.Drawing.Color]::FromArgb(255,225,225,210); $olive=[System.Drawing.Color]::FromArgb(255,110,118,82)
# Obusier : tube long incline, bouclier, affut, 2 roues
$barrel = New-Object System.Drawing.Pen $orange,14; $barrel.StartCap='Round'; $barrel.EndCap='Square'
$g.DrawLine($barrel,170,190,345,95)
$g.FillPolygon((New-Object System.Drawing.SolidBrush $olive),[System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 140,160),(New-Object System.Drawing.PointF 200,150),(New-Object System.Drawing.PointF 205,215),(New-Object System.Drawing.PointF 135,215)))
$trail = New-Object System.Drawing.Pen $olive,10; $g.DrawLine($trail,150,205,45,250); $g.DrawLine($trail,175,205,90,255)
foreach($c in @(@(150,225),@(195,225))){ $g.FillEllipse((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,28,30,26))),$c[0]-26,$c[1]-26,52,52); $g.DrawEllipse((New-Object System.Drawing.Pen $light,3),$c[0]-26,$c[1]-26,52,52) }
$font = New-Object System.Drawing.Font "Arial",26,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)
$fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment='Center'
$g.DrawString("BATTERIE 155 MM",$font,(New-Object System.Drawing.SolidBrush $light),(New-Object System.Drawing.RectangleF 0,18,400,40),$fmt)
$b.Save($Out,[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()
