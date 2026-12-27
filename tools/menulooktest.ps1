# The test scripts that press the pause menu's keys by what they see (build\guntools\gunswitch*.ps1, restartmission.ps1: LOAD LAST CHECKPOINT, with RESTART
# MISSION right under it), offline: what each says of a picture of that menu. Its own functions (Lit, Dim, Sig, Look, its boxes) are read out of it and run on
# pictures drawn here; no game, no key, nothing else of the script runs, nothing is written. Each check prints PASS, FAIL, OWED or SKIP; the exit code is the
# number failed.
# The menu stands at one of two places (src\overlay.cpp, "hudeye"): over the whole window, its list at the left eye's right end, or whole in each eye's own
# square, at half its column: with weapon.txt "hudeye 1", and without it where the game's own last viewport was an eye's. A script that knows the first
# alone judges nothing at the second, or takes it for the game in play when the mission's picture in it is bright: it stops, the menu left open and the game
# paused (the review of 2026-12-16). It isn't rare without the word either: 25 of the 31 pictures kept of it from 2026-12-02 show it there, nobody hurt (all
# 20 of Uprising's, and the 5 from Guillotine's opening).
#   m1  the menu over the whole window: each row lit read as that row, its question as a question, with the game drawing 2400 an eye and 2160
#   m2  the same in each eye's own square. OWED, and not counted, while the word is off by default (src\overlay.cpp); once it's on by default a FAIL: the
#       scripts come first
#   m3  never a menu, nor a question, in play: a bright place, one with white things where the second menu's title and a row's bar would be, a lamp where its
#       question's OK would be in a cold evening and in a dark place (no black box round it), a dark place
#   tools\menulooktest.ps1 [-Folder <the scripts'>] [-Say]     (build\guntools beside tools by default; a script that isn't there is skipped; -Say: each look)
param([string]$Folder = '', [switch]$Say)
$root = Split-Path $PSScriptRoot
if (-not $Folder) { $Folder = Join-Path $root 'build\guntools' }
$failed = 0
function Result([string]$status, [string]$id, [string]$what) {
    if ($status -eq 'FAIL') { $script:failed++ }
    Write-Host ('{0} {1,-3} {2}' -f $status, $id, $what)
}
$overlay = [IO.File]::ReadAllText((Join-Path $root 'src\overlay.cpp'))
$onByDefault = $overlay -match 'std::atomic<int> g_hudEye\{[1-9]'
$scripts = @()
foreach ($name in 'gunswitch.ps1', 'gunswitch7.ps1', 'gunswitch8.ps1', 'gunswitch9.ps1', 'gunswitch10.ps1', 'gunswitch11.ps1', 'restartmission.ps1') {
    $path = Join-Path $Folder $name
    if (Test-Path -LiteralPath $path) { $scripts += $path } else { Result 'SKIP' 'm*' "$name isn't in $Folder" }
}
if (-not $scripts.Count) { Write-Host '0 checks failed (no script to look at)'; exit 0 }

# ---- The pictures: the window fitted at 1920 x 960, the places as measured in it (2026-11-11, the game drawing 2160 an eye) ----
Add-Type -AssemblyName System.Drawing
$white = [System.Drawing.Brushes]::White
$rowsAt = [ordered]@{ return = 370; load = 386; restart = 402; options = 418; exit = 434; quit = 450 }
# The menu keeps its size in the game's own pixels about the middle of the picture: where a measured place comes with the game drawing $draw an eye, at $half
# 2 in each eye's own square.
function AtX([double]$x, [int]$draw, [int]$half) { return ($x * 4320 / 1920 - 2160 + $draw) * 1920 / (2 * $draw) / $half }
function AtY([double]$y, [int]$draw) { return ($y * 2160 / 960 - 1080 + $draw / 2) * 960 / $draw }
# A box of it filled, in both eyes (the right eye's the same half a window on).
function Put($g, $brush, [double]$x0, [double]$x1, [double]$y0, [double]$y1, [int]$draw, [int]$half) {
    $x = AtX $x0 $draw $half; $w = (AtX $x1 $draw $half) - $x; $y = AtY $y0 $draw; $h = (AtY $y1 $draw) - $y
    foreach ($eye in 0, 960) { $g.FillRectangle($brush, [single]($x + $eye), [single]$y, [single]$w, [single]$h) }
}
# Words: white strokes as wide as the gaps between them.
function Words($g, $brush, [double]$x0, [double]$x1, [double]$y, [double]$tall, [int]$draw, [int]$half) {
    for ($x = $x0; $x -lt $x1; $x += 8) { Put $g $brush $x ($x + 4) ($y - $tall / 2) ($y + $tall / 2) $draw $half }
}
function Picture([scriptblock]$paint) {
    $b = New-Object System.Drawing.Bitmap 1920, 960
    $g = [System.Drawing.Graphics]::FromImage($b)
    & $paint $g
    $g.Dispose()
    return $b
}
function Shade([int]$r, [int]$gr, [int]$bl) { return New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb($r, $gr, $bl)) }
# The menu over a dimmed, blue level, $lit's bar white with its words dark on it; or its question over that, dimmed again, its OK white with dark letters
# (which take more of it than the game's do, whose OK reads 0.69 to 0.77 bright: 0.4 here, over the 0.3 the scripts ask and under a half).
function MenuPicture([string]$lit, [int]$draw, [int]$half) {
    return Picture {
        param($g)
        $g.FillRectangle((Shade 18 34 62), 0, 0, 1920, 960)
        for ($x = 0; $x -lt 1920; $x += 96) { $g.FillRectangle((Shade 40 70 112), $x, 0, 40, 960) }
        $ink = if ($lit -eq 'question') { Shade 90 96 110 } else { $white }
        Put $g $(if ($lit -eq 'question') { Shade 60 66 80 } else { Shade 205 215 225 }) 882 1197 409 526 $draw $half  # (the mission's picture)
        Put $g $(if ($lit -eq 'question') { Shade 24 50 70 } else { Shade 60 150 210 }) 1080 1197 366 390 $draw $half  # (its difficulty)
        Words $g $ink 717 835 351 13 $draw $half
        foreach ($row in $rowsAt.Keys) {
            if ($row -eq $lit) { Put $g $white 716 872 ($rowsAt[$row] - 6) ($rowsAt[$row] + 6) $draw $half; Words $g (Shade 20 20 24) 724 868 $rowsAt[$row] 8 $draw $half }
            else { Words $g $ink 722 860 $rowsAt[$row] 8 $draw $half }
        }
        if ($lit -eq 'question') {
            Put $g (Shade 4 6 10) 820 1060 420 552 $draw $half
            Words $g (Shade 120 126 140) 830 1040 440 8 $draw $half
            Put $g $white 924 952 534 547 $draw $half
            Put $g (Shade 20 20 24) 930 946 535 546 $draw $half
        }
    }
}
$bright = Picture {
    param($g)
    $g.FillRectangle((Shade 168 160 146), 0, 0, 1920, 960)
    $g.FillRectangle((Shade 246 243 236), 0, 0, 1920, 300)
}
# (A wall's white letters and a lamp where the second menu's title and RETURN TO GAME's bar would be, in daylight: the menu's words, with nothing dimmed.)
$signs = Picture {
    param($g)
    $g.FillRectangle((Shade 150 142 128), 0, 0, 1920, 960)
    $g.FillRectangle((Shade 250 246 240), 0, 0, 1920, 200)
    Words $g $white 717 835 351 13 2400 2
    Put $g $white 716 872 364 376 2400 2
}
# (A cold evening with a lamp where the second question's OK would be: gunswitch_start.png of 2026-12-16 09:14, in play, 0.52 of that box bright.)
$evening = Picture {
    param($g)
    $g.FillRectangle((Shade 30 52 88), 0, 0, 1920, 960)
    $g.FillRectangle((Shade 150 165 172), 0, 0, 60, 960)
    $g.FillRectangle((Shade 225 232 238), 380, 500, 120, 60)
}
# (And in a grey, dark place, as dim all over as under a question: C_down1_03.png of 2026-12-02, in play.)
$lamp = Picture {
    param($g)
    $g.FillRectangle((Shade 74 78 80), 0, 0, 1920, 960)
    $g.FillRectangle((Shade 225 232 238), 440, 500, 60, 60)
}
$dark = Picture {
    param($g)
    $g.FillRectangle((Shade 12 16 26), 0, 0, 1920, 960)
    $g.FillRectangle((Shade 60 74 110), 200, 100, 300, 120)
}
$cases = @()
foreach ($half in 1, 2) {
    foreach ($lit in 'return', 'load', 'restart', 'question') { $cases += [pscustomobject]@{ row = "m$half"; want = $lit; draw = 2400; picture = (MenuPicture $lit 2400 $half) } }
    $cases += [pscustomobject]@{ row = "m$half"; want = 'load'; draw = 2160; picture = (MenuPicture 'load' 2160 $half) }
}
foreach ($p in @(@('a bright place', $bright), @('white letters and a lamp in daylight', $signs), @('a lamp in a cold evening', $evening), @('a lamp in a dark place', $lamp), @('a dark place', $dark))) { $cases += [pscustomobject]@{ row = 'm3'; want = $p[0]; draw = 2400; picture = $p[1] } }

# ---- A script's own look at each of them ----
function LooksOf([string]$path) {
    $tokens = $null; $errors = $null
    $ast = [System.Management.Automation.Language.Parser]::ParseFile($path, [ref]$tokens, [ref]$errors)
    if ($errors.Count) { return "$($errors.Count) errors reading it, the first: $($errors[0].Message)" }
    $names = 'GX', 'GY', 'Bright', 'Lit', 'Dim', 'Sig', 'Words', 'Look'
    $functions = @($ast.FindAll({ param($n) $n -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -in $names }, $true))
    $rowsText = $ast.Find({ param($n) $n -is [System.Management.Automation.Language.AssignmentStatementAst] -and $n.Left.Extent.Text -eq '$rows' }, $true)
    # (Its boxes are worked out in one "if (-not $geoWhy) { ... }": the innermost one that names the title's.)
    $boxes = $ast.FindAll({ param($n) $n -is [System.Management.Automation.Language.IfStatementAst] -and $n.Extent.Text.Contains('$titleBox = @(') }, $true) |
        Sort-Object { $_.Extent.Text.Length } | Select-Object -First 1
    if (-not $rowsText -or -not $boxes -or @('GX', 'GY', 'Bright', 'Lit', 'Dim', 'Sig', 'Look' | Where-Object { $_ -notin $functions.Name }).Count) { return 'its functions or its boxes not found' }
    return & {
        foreach ($f in $functions) { . ([scriptblock]::Create($f.Extent.Text)) }
        $geoWhy = ''; $shots = ''; $XHalf = $false; $TestPicture = ''
        foreach ($case in $cases) {
            function Shot { return New-Object System.Drawing.Bitmap $case.picture }  # (a fresh one each look: the script disposes of it)
            $drawW = 2 * $case.draw; $drawH = $case.draw; $cw = 1920; $ch = 960
            . ([scriptblock]::Create($rowsText.Extent.Text)); . ([scriptblock]::Create($boxes.Extent.Text))
            $v = Look '' 0  # (0 s: one look, judged as it is)
            [pscustomobject]@{ row = $case.row; want = $case.want; draw = $case.draw; where = $v.where; lit = $v.lit; ok = $v.ok; p99 = $v.p99; blue = $v.blue }
        }
    }
}
foreach ($path in $scripts) {
    $name = Split-Path -Leaf $path
    $looks = LooksOf $path
    if ($looks -is [string]) { Result 'FAIL' 'm1' "${name}: $looks"; continue }
    if ($Say) { $looks | ForEach-Object { Write-Host ('       {0} {1,-38} {2} an eye: {3} (lit: {4}; OK {5:F2}; the brightest 1% {6}, blue {7:F2})' -f $_.row, $_.want, $_.draw, $_.where, $_.lit, $_.ok, $_.p99, $_.blue) } }
    foreach ($row in 'm1', 'm2') {
        $of = @($looks | Where-Object { $_.row -eq $row })
        $right = @($of | Where-Object { if ($_.want -eq 'question') { $_.where -eq 'question' } else { $_.where -eq 'menu' -and $_.lit -eq $_.want } })
        $wrong = @($of | Where-Object { $_ -notin $right } | ForEach-Object { "$($_.want) at $($_.draw) an eye read '$($_.where)' ($($_.lit))" })
        $place = if ($row -eq 'm1') { 'over the whole window' } else { "in each eye's own square (hudeye 1)" }
        $status = if ($of.Count -and -not $wrong.Count) { 'PASS' } elseif ($row -eq 'm2' -and -not $onByDefault) { 'OWED' } else { 'FAIL' }
        $note = if ($status -eq 'OWED') { '; it stops there, the game left paused: not with "hudeye 1" in weapon.txt, and not after a menu opened while hurt, till it has this' } else { '' }
        Result $status $row "$name, the menu ${place}: $($right.Count) of $($of.Count) pictures read right$(if ($wrong.Count) { ': ' + ($wrong -join '; ') })$note"
    }
    $play = @($looks | Where-Object { $_.row -eq 'm3' })
    $taken = @($play | Where-Object { $_.where -in 'menu', 'question' } | ForEach-Object { "$($_.want) read '$($_.where)' ($($_.lit))" })
    Result $(if ($play.Count -and -not $taken.Count) { 'PASS' } else { 'FAIL' }) 'm3' "$name, in play never a menu: $(if ($taken.Count) { $taken -join '; ' } else { ($play | ForEach-Object { "$($_.want) '$($_.where)'" }) -join ', ' })"
}
foreach ($c in $cases) { $c.picture.Dispose() }
Write-Host ('{0} checks failed' -f $failed)
exit $failed
