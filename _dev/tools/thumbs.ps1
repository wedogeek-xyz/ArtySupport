param([string]$Dir)
Add-Type -AssemblyName System.Drawing
function New-Canvas { $b = New-Object System.Drawing.Bitmap 400,300; $g=[System.Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'
  $r = New-Object System.Drawing.Rectangle 0,0,400,300
  $g.FillRectangle((New-Object System.Drawing.Drawing2D.LinearGradientBrush $r,([System.Drawing.Color]::FromArgb(255,46,54,38)),([System.Drawing.Color]::FromArgb(255,18,21,16)),90),$r)
  $p = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(35,200,210,180)),1
  for($x=0;$x -le 400;$x+=25){$g.DrawLine($p,$x,0,$x,300)}; for($y=0;$y -le 300;$y+=25){$g.DrawLine($p,0,$y,400,$y)}
  return @($b,$g) }
$orange=[System.Drawing.Color]::FromArgb(255,235,140,40); $light=[System.Drawing.Color]::FromArgb(255,225,225,210)
$font = New-Object System.Drawing.Font "Arial",26,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)
$fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment='Center'

# --- Batterie de mortier : tente + 3 tubes de mortier ---
$c = New-Canvas; $b=$c[0]; $g=$c[1]
$tent = [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF 70,200),(New-Object System.Drawing.PointF 140,90),(New-Object System.Drawing.PointF 260,90),(New-Object System.Drawing.PointF 330,200))
$g.FillPolygon((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,96,104,72))),$tent)
$g.DrawPolygon((New-Object System.Drawing.Pen $light,3),$tent)
$g.FillRectangle((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,30,34,26))),180,140,40,60)
$tube = New-Object System.Drawing.Pen $orange,9; $tube.StartCap='Round'; $tube.EndCap='Round'
$leg = New-Object System.Drawing.Pen $orange,4
foreach($x in 95,200,305){ $g.DrawLine($tube,$x-18,248,$x+12,206); $g.DrawLine($leg,$x,230,$x-14,252); $g.DrawLine($leg,$x,230,$x+14,252) }
$g.DrawString("BATTERIE DE MORTIER",$font,(New-Object System.Drawing.SolidBrush $light),(New-Object System.Drawing.RectangleF 0,18,400,40),$fmt)
$b.Save((Join-Path $Dir "ARTY_Battery_Preview.png"),[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()

# --- Tablette PC de tir : tablette avec reticule ---
$c = New-Canvas; $b=$c[0]; $g=$c[1]
$g.FillRectangle((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,20,22,20))),110,70,180,200)
$g.DrawRectangle((New-Object System.Drawing.Pen $light,4),110,70,180,200)
$g.FillRectangle((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,40,60,40))),125,85,150,150)
$red = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,220,60,50)),3
$g.DrawEllipse($red,170,130,60,60); $g.DrawLine($red,150,160,250,160); $g.DrawLine($red,200,110,200,210)
$g.FillEllipse((New-Object System.Drawing.SolidBrush $orange),190,243,20,14)
$g.DrawString("TABLETTE PC DE TIR",$font,(New-Object System.Drawing.SolidBrush $light),(New-Object System.Drawing.RectangleF 0,18,400,40),$fmt)
$b.Save((Join-Path $Dir "ARTY_Tablet_Preview.png"),[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()
