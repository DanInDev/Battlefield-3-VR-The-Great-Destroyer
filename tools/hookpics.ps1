# The SCAR-H's charging handle hooked by the index finger (weapon.txt "scarhhook 1"; src/leverhook.h, src/scarhhook.h; docs/research/scar-h.md
# section 13): the sheets for the owner's yes before it goes in. tools/hookfit.cpp --pics draws each hook from four sides as .bmp (the shooter's eye top
# left, the gun's left top right, from above bottom left, from below in front of the knob bottom right; the index orange, anything of the glove inside the
# gun, its ACOG or its magazine magenta); this lays them out beside the owner's two photos of 2026-12-09. The photos are private: read where they are,
# never copied anywhere but into these sheets, which go only to a folder git ignores (the worktree's build\hookpics\ by default).
#   hook_over.png                photo 1 | the left hand over the top | the right's, at rest
#   hook_under.png               photo 2 | the left hand from below | the right's, at rest
#   hook_pull.png                each of the four drawn back half and all of the 14.1 cm, on the let-go's frame (slid 2.5 cm off the post), and at its
#                                roll's two edges
#   hook_left_under_choice.png   the left hand from below three ways: held upright and turned out off the handguard (the design's two, each into the
#                                magazine by 14 cm back), and as fitted; at rest and 14 cm back
#   tools\hookpics.ps1 [-Pics <hookfit --pics folder>] [-Photos <the photos' folder>] [-Out <folder>]
# Reads only -Pics and -Photos; writes only the four sheets into -Out (by default -Pics).
param([string]$Pics = '', [string]$Photos = '', [string]$Out = '')
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot
if (-not $Pics) { $Pics = Join-Path $root 'build\hookpics' }
if (-not $Photos) { $Photos = Join-Path $root 'build\designs\scarh_lever_hook_photos' }
if (-not $Out) { $Out = $Pics }
if (-not (Test-Path $Pics)) { Write-Output ("no pictures in " + $Pics + ": run hookfit <dumps> --pics <that folder> first"); exit 1 }
New-Item -ItemType Directory -Force $Out | Out-Null

$bg = [System.Drawing.Color]::FromArgb(24, 24, 26)
$panel = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(48, 48, 52))
$white = [System.Drawing.Brushes]::White
$dim = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(190, 190, 196))
$titleFont = New-Object System.Drawing.Font('Segoe UI', 20, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$font = New-Object System.Drawing.Font('Segoe UI', 17, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$small = New-Object System.Drawing.Font('Segoe UI', 15, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$legend = "Each hold from four sides: the shooter's eye (top left), the gun's left (top right), from above (bottom left), from below in front of the knob " +
          "(bottom right). Orange: the index finger. Magenta: any of the glove inside the gun, its ACOG or its magazine. The game's own meshes: the SCAR-H, " +
          "Guillotine's ACOG at its socket, the gloves as drawn."
$images = @{}
function Img([string]$path) {
    if (-not $images.ContainsKey($path)) { $images[$path] = if (Test-Path $path) { [System.Drawing.Image]::FromFile($path) } else { $null } }
    return $images[$path]
}
function Pic([string]$name) { return Img (Join-Path $Pics "$name.bmp") }
function Photo([string]$name) { return Img (Join-Path $Photos $name) }
# An image fitted into the box (its shape kept, centred); none: a grey box saying what's missing.
function Fit($g, $img, [int]$x, [int]$y, [int]$w, [int]$h, [string]$missing) {
    if ($img) {
        $scale = [Math]::Min($w / $img.Width, $h / $img.Height)
        $dw = [int]($img.Width * $scale); $dh = [int]($img.Height * $scale)
        $g.DrawImage($img, $x + [int](($w - $dw) / 2), $y + [int](($h - $dh) / 2), $dw, $dh)
    } else {
        $g.FillRectangle($panel, $x, $y, $w, $h)
        $g.DrawString($missing, $small, $dim, (New-Object System.Drawing.RectangleF ($x + 16), ($y + 16), ($w - 32), ($h - 32)))
    }
}
function Say($g, [string]$text, $f, $brush, [int]$x, [int]$y, [int]$w, [int]$h) {
    $g.DrawString($text, $f, $brush, (New-Object System.Drawing.RectangleF $x, $y, $w, $h))
}
$made = New-Object System.Collections.Generic.List[string]
# (Its own names unlike the sheets' blocks': PowerShell's names are case-blind and a block sees its caller's.)
function Sheet([int]$sheetWide, [int]$sheetHigh, [string]$sheetName, [scriptblock]$draw) {
    $bmp = New-Object System.Drawing.Bitmap $sheetWide, $sheetHigh
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    try {
        $g.Clear($bg)
        $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        & $draw $g
    } finally { $g.Dispose() }
    $sheetPath = Join-Path $Out $sheetName
    $bmp.Save($sheetPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    $made.Add($sheetPath)
}
$noPhoto = "The photo isn't in $Photos (private: it is read there, never copied)."

try {
    # hook_over.png and hook_under.png: the photo, then each hand's hold at rest.
    $m = 24; $ph = 720; $pw = 960; $hw = 720; $top = 64; $labelH = 86; $footH = 70
    $W = $m + $pw + $m + $hw + $m + $hw + $m; $H = $top + $ph + $labelH + $footH
    foreach ($s in @(
            @{ file = 'hook_over.png'; photo = 'hook_01_back_of_hand.jpg'; kind = 'over'
               title = 'The SCAR-H''s handle hooked by the index from over the top (weapon.txt "scarhhook 1")'
               photoSay = 'Photo 1: from over the top, the back of the hand up, the index hooked down in front of the knob'
               left = 'The left hand: from above the gun''s left side, the back of the hand up; photo 1''s index (fitted 25/55/62 degrees at its three joints, the photo read 5 to 25, 45 to 62, 38 to 62), at rest'
               right = 'The right hand: from above the gun''s left side too; photo 2''s straighter index (-15/5/35), a fallback: no right hand from above with photo 1''s deep hook cleared the receiver and the ACOG' },
            @{ file = 'hook_under.png'; photo = 'hook_02_palm_side.jpg'; kind = 'under'
               title = 'The SCAR-H''s handle hooked by the index from below (weapon.txt "scarhhook 1")'
               photoSay = 'Photo 2: from below, a fist, the index raised and curled, the palm toward the knob'
               left = 'The left hand: the fist out to the gun''s left, below and behind the knob, the index raised to it; photo 2''s index (fitted -15/-5/28 degrees, the photo read -15 to 15, -5 to 20, 20 to 35), at rest'
               right = 'The right hand: the fist outside the gun''s left below the knob, the fingers up, the palm toward the shooter; photo 2''s index (fitted -5/-5/20), at rest' })) {
        $k = $s.kind
        Sheet $W $H $s.file {
            param($g)
            Say $g $s.title $titleFont $white $m 18 ($W - 2 * $m) 40
            $x = $m
            Fit $g (Photo $s.photo) $x $top $pw $ph $noPhoto
            Say $g $s.photoSay $font $white $x ($top + $ph + 8) $pw $labelH
            $x += $pw + $m
            Fit $g (Pic "left_$k`_rest") $x $top $hw $ph "left_$k`_rest.bmp missing"
            Say $g $s.left $font $white $x ($top + $ph + 8) $hw $labelH
            $x += $hw + $m
            Fit $g (Pic "right_$k`_rest") $x $top $hw $ph "right_$k`_rest.bmp missing"
            Say $g $s.right $font $white $x ($top + $ph + 8) $hw $labelH
            Say $g $legend $small $dim $m ($top + $ph + $labelH) ($W - 2 * $m) $footH
        }
    }

    # hook_pull.png: the four holds (rows) at rest, 7 and 14.1 cm back, the let-go, and the roll's two edges of each box (columns).
    $c = 400; $m = 16; $top = 64; $rowLabel = 230; $colH = 30; $footH = 70
    $cols = @(@{ tag = 'rest'; say = 'at rest' }, @{ tag = 'back7'; say = 'drawn back 7.05 cm (it chambers)' }, @{ tag = 'back14'; say = 'drawn back all 14.1 cm' },
        @{ tag = 'letgo'; say = 'let go at 7 cm: slid 2.5 cm off the post' }, @{ tag = 'rolllo'; say = 'its box''s roll, one edge' }, @{ tag = 'rollhi'; say = 'its box''s roll, the other edge' })
    $rows = @(@{ name = 'left_over'; say = "The left hand over the top`n(its box: roll 0, tilt -5..0, yaw 0)" },
        @{ name = 'left_under'; say = "The left hand from below`n(its box: roll 0, tilt 0..20, yaw 0)" },
        @{ name = 'right_over'; say = "The right hand over the top`n(its box: roll -5..0, tilt -20..0, yaw 0)" },
        @{ name = 'right_under'; say = "The right hand from below`n(its box: roll -5..0, tilt 0..5, yaw 0..5)" })
    $W = $m + $rowLabel + $cols.Count * ($c + $m); $H = $top + $colH + $rows.Count * ($c + $m) + $footH
    Sheet $W $H 'hook_pull.png' {
        param($g)
        Say $g 'The pull: each hook drawn back with the knob, let go of, and turned to its box''s edges (the wrist followed only inside its box)' $titleFont $white $m 18 ($W - 2 * $m) 40
        for ($j = 0; $j -lt $cols.Count; $j++) { Say $g $cols[$j].say $small $white ($m + $rowLabel + $j * ($c + $m)) $top $c $colH }
        for ($i = 0; $i -lt $rows.Count; $i++) {
            $y = $top + $colH + $i * ($c + $m)
            Say $g $rows[$i].say $font $white $m ($y + 8) ($rowLabel - $m) ($c - 16)
            for ($j = 0; $j -lt $cols.Count; $j++) {
                Fit $g (Pic ($rows[$i].name + '_' + $cols[$j].tag)) ($m + $rowLabel + $j * ($c + $m)) $y $c $c ($rows[$i].name + '_' + $cols[$j].tag + '.bmp missing')
            }
        }
        Say $g ($legend + ' A box of roll 0 has both edges at rest.') $small $dim $m ($top + $colH + $rows.Count * ($c + $m)) ($W - 2 * $m) $footH
    }

    # hook_left_under_choice.png: the left hand from below, the design's two and the fit, at rest and 14 cm back.
    $c = 560; $m = 20; $top = 64; $colH = 92; $rowLabel = 150; $footH = 110
    $cols = @(@{ name = 'left_under_upright'; say = 'Held upright (photo 2 as it is): its other fingers go into the magazine as the handle comes back' },
        @{ name = 'left_under_turnedout'; say = 'Turned out 50 degrees off the handguard (the design''s): its little finger into the magazine from 9 cm back' },
        @{ name = 'left_under'; say = 'As fitted and built: the fist out to the gun''s left, below and behind the knob, clear (0.5 mm in at worst) the whole way' })
    $rows = @(@{ tag = 'rest'; say = 'At rest' }, @{ tag = 'back14'; say = '14 cm back' })
    $W = $m + $rowLabel + $cols.Count * ($c + $m); $H = $top + $colH + $rows.Count * ($c + $m) + $footH
    Sheet $W $H 'hook_left_under_choice.png' {
        param($g)
        Say $g 'The left hand from below: three ways (magenta: the glove inside the gun, its ACOG or its magazine)' $titleFont $white $m 18 ($W - 2 * $m) 40
        for ($j = 0; $j -lt $cols.Count; $j++) { Say $g $cols[$j].say $font $white ($m + $rowLabel + $j * ($c + $m)) $top $c $colH }
        for ($i = 0; $i -lt $rows.Count; $i++) {
            $y = $top + $colH + $i * ($c + $m)
            Say $g $rows[$i].say $font $white $m ($y + 8) ($rowLabel - $m) 60
            for ($j = 0; $j -lt $cols.Count; $j++) {
                Fit $g (Pic ($cols[$j].name + '_' + $rows[$i].tag)) ($m + $rowLabel + $j * ($c + $m)) $y $c $c ($cols[$j].name + '_' + $rows[$i].tag + '.bmp missing')
            }
        }
        Say $g ($legend + ' The fitted hand is the one built; the other two are the design''s, measured by tools\hookfit.cpp with the magazine and the ACOG.') $small $dim $m ($top + $colH + $rows.Count * ($c + $m)) ($W - 2 * $m) $footH
    }
} finally {
    foreach ($img in $images.Values) { if ($img) { $img.Dispose() } }
}
$made | ForEach-Object { Write-Output $_ }
