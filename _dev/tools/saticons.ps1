param([string]$Dir)
# Icones de couverture satellite de la tablette (v0.7.1) : antenne + ondes, blanc sur fond transparent
# (teinte appliquee par le script selon le palier). 0 = aucune liaison (barree), 1 a 3 = nombre d'ondes.
Add-Type -AssemblyName System.Drawing
$S = 128
for ($level = 0; $level -le 3; $level++) {
  $b = New-Object System.Drawing.Bitmap $S,$S,([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [System.Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.Clear([System.Drawing.Color]::Transparent)
  $white = [System.Drawing.Color]::White
  $cx = 64; $cy = 46
  # Mat (triangle effile) + tete
  $mast = [System.Drawing.PointF[]]@((New-Object System.Drawing.PointF ($cx-4),$cy), (New-Object System.Drawing.PointF ($cx+4),$cy), (New-Object System.Drawing.PointF ($cx+9),120), (New-Object System.Drawing.PointF ($cx-9),120))
  $g.FillPolygon((New-Object System.Drawing.SolidBrush $white), $mast)
  $g.FillEllipse((New-Object System.Drawing.SolidBrush $white), ($cx-10), ($cy-10), 20, 20)
  # Ondes
  $pen = New-Object System.Drawing.Pen $white,8; $pen.StartCap = 'Round'; $pen.EndCap = 'Round'
  for ($i = 1; $i -le $level; $i++) {
    $r = 10 + $i * 16
    $g.DrawArc($pen, ($cx-$r), ($cy-$r), 2*$r, 2*$r, 140, 80)
    $g.DrawArc($pen, ($cx-$r), ($cy-$r), 2*$r, 2*$r, -40, 80)
  }
  if ($level -eq 0) {
    $cross = New-Object System.Drawing.Pen $white,10; $cross.StartCap = 'Round'; $cross.EndCap = 'Round'
    $g.DrawLine($cross, 18, 18, 110, 110)
  }
  $b.Save((Join-Path $Dir ("ARTY_Sat_" + $level + ".png")), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $b.Dispose()
}
