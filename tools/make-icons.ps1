# Draws the Corners icons at every size and packs them into .ico files (PNG-in-ICO).
# Style: simple, rounded line icons:
#   - tray: line-only, two shades, no background. The screen outline is the secondary shade, the "hot"
#     top-left corner (a bracket plus a dot) is the primary shade.
#       light taskbar: primary #1C1C1E, secondary #8E8E93
#       dark taskbar:  primary #FFFFFF, secondary #98989D
#   - app (exe, Explorer, installer): a grey "mirror glass" circle (#A8ACB3 -> #62676F) with the same
#     symbol in white and light grey.
param([string]$Out = (Join-Path $PSScriptRoot '..\build'))
$ErrorActionPreference = 'Stop'   # a drawing error must fail the build, not ship stale icons
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $Out | Out-Null

function C([int]$a, [int]$r, [int]$g, [int]$b) { [System.Drawing.Color]::FromArgb($a, $r, $g, $b) }

function RoundRect([float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = 2 * $r
    $p.AddArc($x, $y, $d, $d, 180, 90); $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90); $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure(); $p
}

# The symbol, drawn into the square (ox, oy, size): a screen outline with its top-left corner highlighted.
function Symbol($g, [float]$ox, [float]$oy, [float]$size, [System.Drawing.Color]$primary, [System.Drawing.Color]$secondary, [float]$stroke) {
    $w = $size * 0.86; $h = $size * 0.64
    $x = $ox + ($size - $w) / 2; $y = $oy + ($size - $h) / 2
    $r = $size * 0.15
    $pen2 = New-Object System.Drawing.Pen $secondary, $stroke
    $pen2.LineJoin = 'Round'
    $g.DrawPath($pen2, (RoundRect $x $y $w $h $r))
    # hot corner: the top-left arc plus short legs, in the primary shade, a little thicker
    $pen1 = New-Object System.Drawing.Pen $primary, ($stroke * 1.12)
    $pen1.StartCap = 'Round'; $pen1.EndCap = 'Round'; $pen1.LineJoin = 'Round'
    $leg = $size * 0.22
    $bp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $bp.AddLine($x, ($y + $r + $leg), $x, ($y + $r))
    $bp.AddArc($x, $y, 2 * $r, 2 * $r, 180, 90)
    $bp.AddLine(($x + $r), $y, ($x + $r + $leg), $y)
    $g.DrawPath($pen1, $bp)
    # the dot: the pointer resting in that corner
    $dr = $size * 0.085
    $cx = $x + $r + $size * 0.07; $cy = $y + $r + $size * 0.06
    $g.FillEllipse((New-Object System.Drawing.SolidBrush $primary), $cx - $dr, $cy - $dr, 2 * $dr, 2 * $dr)
}

function Draw([int]$s, [string]$kind) {
    $bmp = New-Object System.Drawing.Bitmap $s, $s, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'
    # stroke: thick enough to stay crisp at 16 px, thinner relative to size on big icons
    $stroke = [Math]::Max(1.35, $s * 0.085)
    switch ($kind) {
        'light' { Symbol $g ($s * 0.03) ($s * 0.03) ($s * 0.94) (C 255 28 28 30) (C 255 142 142 147) $stroke }
        'dark'  { Symbol $g ($s * 0.03) ($s * 0.03) ($s * 0.94) (C 255 255 255 255) (C 255 152 152 157) $stroke }
        'app' {
            $m = $s * 0.035; $d = $s - 2 * $m
            # soft drop shadow
            if ($s -ge 32) {
                $g.FillEllipse((New-Object System.Drawing.SolidBrush (C 40 0 0 0)), $m, ($m + $s * 0.02), $d, $d)
            }
            # mirror-glass disc: #A8ACB3 at the top to #62676F at the bottom
            $disc = New-Object System.Drawing.Drawing2D.GraphicsPath
            $disc.AddEllipse($m, $m, $d, $d)
            $lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.PointF 0, $m), (New-Object System.Drawing.PointF 0, ($m + $d)), (C 255 168 172 179), (C 255 98 103 111)
            $g.FillPath($lg, $disc)
            # glossy top highlight
            if ($s -ge 24) {
                $hl = New-Object System.Drawing.Drawing2D.GraphicsPath
                $hl.AddEllipse(($m + $d * 0.12), ($m + $d * 0.04), ($d * 0.76), ($d * 0.5))
                $hb = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.PointF 0, ($m + $d * 0.04)), (New-Object System.Drawing.PointF 0, ($m + $d * 0.54)), (C 90 255 255 255), (C 0 255 255 255)
                $g.FillPath($hb, $hl)
            }
            # light rim
            $rim = New-Object System.Drawing.Pen (C 150 230 232 236), ([Math]::Max(1.0, $s * 0.012))
            $g.DrawEllipse($rim, ($m + 0.5), ($m + 0.5), ($d - 1), ($d - 1))
            $inner = $d * 0.56
            Symbol $g (($s - $inner) / 2) (($s - $inner) / 2 + $s * 0.01) $inner (C 255 255 255 255) (C 215 236 238 242) ([Math]::Max(1.4, $s * 0.05))
        }
    }
    $g.Dispose(); $bmp
}

function Write-Ico([string]$path, [int[]]$sizes, [string]$kind) {
    $pngs = foreach ($s in $sizes) {
        $ms = New-Object System.IO.MemoryStream
        (Draw $s $kind).Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
        , $ms.ToArray()
    }
    $fs = [System.IO.File]::Create($path); $w = New-Object System.IO.BinaryWriter $fs
    $w.Write([UInt16]0); $w.Write([UInt16]1); $w.Write([UInt16]$sizes.Count)
    $off = 6 + 16 * $sizes.Count
    for ($k = 0; $k -lt $sizes.Count; $k++) {
        $s = $sizes[$k]; $b = if ($s -ge 256) { 0 } else { $s }
        $w.Write([byte]$b); $w.Write([byte]$b); $w.Write([byte]0); $w.Write([byte]0)
        $w.Write([UInt16]1); $w.Write([UInt16]32); $w.Write([UInt32]$pngs[$k].Length); $w.Write([UInt32]$off)
        $off += $pngs[$k].Length
    }
    foreach ($p in $pngs) { $w.Write($p) }
    $w.Close()
}

$tray = 16, 20, 24, 32, 40, 48, 64
Write-Ico (Join-Path $Out 'app.ico') (16, 20, 24, 32, 40, 48, 64, 128, 256) 'app'
Write-Ico (Join-Path $Out 'tray_light.ico') $tray 'light'
Write-Ico (Join-Path $Out 'tray_dark.ico') $tray 'dark'
# Installer header picture (Inno Setup WizardSmallImageFile): the app icon at 100 %, 200 % and 300 % scaling
foreach ($px in 55, 110, 165) { (Draw $px 'app').Save((Join-Path $Out "wizard-$px.png"), [System.Drawing.Imaging.ImageFormat]::Png) }
