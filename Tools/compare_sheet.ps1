# compare_sheet.ps1 — собирает лист «референс | рендер» по ракурсам.
# Запуск: powershell -File Tools\compare_sheet.ps1
Add-Type -AssemblyName System.Drawing
$U = "$env:TEMP\opencode\uploads"
$ref1 = "$U\msg_2ad2cdd3e001GGKIu6d8dXr9bR\pasted-image-1.png"   # четыре лапы, спереди
$ref2 = "$U\msg_2ad2d0454001Kc6djN0rJ6tCto\pasted-image-2.png"   # стойка, сбоку
$R = 'C:\Users\mvdov\OneDrive\Desktop\CheeseRoll\Saved\MeadowArt'
$rows = @(
    @{ label = 'pered (ref: chetyre lapy)';   ref = $ref1; shot = "$R\shot_quad_front.jpg" },
    @{ label = 'side (ref: stoika)';          ref = $ref2; shot = "$R\shot_mouse_side.jpg" },
    @{ label = '3/4 (chetyre lapy)';          ref = $null; shot = "$R\shot_quad_tq.jpg" }
)
$H = 460; $gap = 12; $lab = 26
function LoadScaled($path, $h) {
    if (-not $path -or -not (Test-Path $path)) { return $null }
    $im = [System.Drawing.Image]::FromFile($path)
    $w = [int]($im.Width * $h / $im.Height)
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.DrawImage($im, 0, 0, $w, $h)
    $g.Dispose(); $im.Dispose()
    return $bmp
}
$cols = @(); $maxL = 0; $maxR = 0
foreach ($r in $rows) {
    $L = LoadScaled $r.ref $H; $Rr = LoadScaled $r.shot $H
    if ($L) { $maxL = [Math]::Max($maxL, $L.Width) } else { $L = $null }
    if ($Rr) { $maxR = [Math]::Max($maxR, $Rr.Width) } else { $Rr = $null }
    $cols += ,@($L, $Rr)
}
if ($maxL -eq 0) { $maxL = 300 }
$W = $maxL + $maxR + $gap * 3 + $lab * 2
$Ht = ($H + $lab) * $rows.Count + $gap * ($rows.Count + 1)
$sheet = New-Object System.Drawing.Bitmap $W, $Ht
$g = [System.Drawing.Graphics]::FromImage($sheet)
$g.Clear([System.Drawing.Color]::FromArgb(24, 26, 32))
$font = New-Object System.Drawing.Font('Segoe UI', 12)
$brush = [System.Drawing.Brushes]::White
$y = $gap
for ($i = 0; $i -lt $rows.Count; $i++) {
    $L, $Rr = $cols[$i]
    $g.DrawString($rows[$i].label, $font, $brush, $gap, $y + 4)
    $y += $lab
    $x = $gap + $lab
    if ($L) { $g.DrawImage($L, $x, $y) } else { $g.FillRectangle([System.Drawing.Brushes]::DimGray, $x, $y, $maxL, $H) }
    if ($Rr) { $g.DrawImage($Rr, $x + $maxL + $gap * 2, $y) } else { $g.FillRectangle([System.Drawing.Brushes]::DimGray, $x + $maxL + $gap * 2, $y, $maxR, $H) }
    $y += $H + $gap
}
$g.Dispose()
$out = "$R\compare_sheet.jpg"
$sheet.Save($out, [System.Drawing.Imaging.ImageFormat]::Jpeg)
$sheet.Dispose()
Write-Output "Saved $out"