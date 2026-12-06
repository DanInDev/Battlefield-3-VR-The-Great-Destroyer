# gunmechtest against broken rules (#81): each mutant is src\gunmech.h with one rule changed, built with tools\gunmechtest.cpp into build\mutants\,
# and must FAIL the test. A mutant that passes means a rule the test doesn't hold. Not part of the gate (it builds 32 programs); run it after
# changing gunmech.h or its test:  powershell -File tools\gunmechmutants.ps1
# The first four mutants are the independent verifier's of 2026-12-06 (they passed the first version of the test).

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'build\mutants'
New-Item -ItemType Directory -Force $out | Out-Null
$header = (Get-Content (Join-Path $root 'src\gunmech.h') -Raw).Replace("`r`n", "`n")  # (line endings vary with the checkout; the mutants use LF)
$test = (Get-Content (Join-Path $root 'tools\gunmechtest.cpp') -Raw).Replace('"../src/gunmech.h"', '"gunmech.h"')
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath

$mutants = [ordered]@{
    'slingshot never releases a locked bolt' = @('        const bool full = s_.extracted;', '        if (s_.boltLocked) return Event::kNone;
        const bool full = s_.extracted;')
    'the catch without the hold-open guard'  = @('if (!t_.holdOpen || !t_.boltCatch ||', 'if (!t_.boltCatch ||')
    'the pouch gives its first magazine'      = @('const auto fullest = std::max_element(s_.pouch.begin(), s_.pouch.end());', 'const auto fullest = s_.pouch.begin();')
    'a seated magazine chambers by itself'    = @('        if (t_.feed == Feed::kBelt)
            s_.beltLaid = false;  // a new box', '        if (!s_.boltLocked && s_.chamber == Chamber::kEmpty && s_.magRounds > 0)
            --s_.magRounds, s_.chamber = Chamber::kLive;
        if (t_.feed == Feed::kBelt)
            s_.beltLaid = false;  // a new box')
    'an unlatched magazine feeds'             = @('if (!s_.magIn || !s_.latched || s_.magRounds <= 0)', 'if (!s_.magIn || s_.magRounds <= 0)')
    'the full stroke at 0.8'                  = @('kFullStroke = 0.9;', 'kFullStroke = 0.8;')
    'hold-open turned inside out'             = @('return t_.holdOpen && t_.feed', 'return !t_.holdOpen && t_.feed')
    'a short pull never recocks'              = @('if (fraction >= kCockStroke && !t_.openBolt)', 'if (fraction >= kFullStroke && !t_.openBolt)')
    # The second review's (2026-12-06): each passed the test before g15.
    'a thumb frees any latched magazine'      = @('if (s_.latched && !(thumbOnRelease && (t_.release == Release::kPaddle || t_.release == Release::kPull)))', 'if (s_.latched && !thumbOnRelease)')
    'fires out of battery'                    = @('if (s_.boltUp || s_.handle > 0)', 'if (s_.boltUp)')
    'a turn bolt turns down drawn back'       = @('if (t_.cycle != Cycle::kBolt || !s_.boltUp || s_.handle > 0)', 'if (t_.cycle != Cycle::kBolt || !s_.boltUp)')
    'a belt laid under a shut cover'          = @('|| !s_.coverOpen || !s_.magIn ||', '|| !s_.magIn ||')
    'B drops an unlatched magazine'           = @('            if (!s_.latched)
                return Event::kNone;', '            if (!s_.latched)
                return Drop(TakeSeated());')
    'a revolver has a handle'                 = @('if (t_.cycle == Cycle::kDoubleAction || t_.feed == Feed::kCylinder)
            return Event::kNone;', 'if (false)
            return Event::kNone;')
    'chamber shown on a locked bolt'          = @('&& fraction < kFullStroke && !s_.boltLocked)', '&& fraction < kFullStroke)')
    # #84's (port, single action, the third review's edges); the four after this line are its review's (V1, V3, V4, the double feed).
    'the port shell kept by the handle'       = @('s_.portShell = false, s_.chamber = Chamber::kLive;  // the shell in the port', 's_.chamber = Chamber::kLive;  // the shell in the port')
    'the port shell kept by the release'      = @('            s_.portShell = false, s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        if (Feeds()) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        return Event::kRodeHomeEmpty;', '            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        if (Feeds()) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        return Event::kRodeHomeEmpty;')
    'a second shell into the port'            = @('|| s_.portShell || s_.chamber != Chamber::kEmpty', '|| s_.chamber != Chamber::kEmpty')
    'a port load over a fed tube'             = @('|| s_.chamber != Chamber::kEmpty || s_.magRounds > 0)', '|| s_.chamber != Chamber::kEmpty)')
    'the port open with the action shut'      = @('const bool open = s_.boltLocked || (s_.extracted && s_.handle >= kFullStroke);', 'const bool open = true;')
    'the port open half way'                  = @('const bool open = s_.boltLocked || (s_.extracted && s_.handle >= kFullStroke);', 'const bool open = s_.boltLocked || s_.handle > 0;')
    'the port shell ignored by the handle'    = @('        s_.boltLocked = false;
        if (s_.portShell) {', '        s_.boltLocked = false;
        if (false) {')
    'the port on any gun'                     = @('if (!s_.holding || t_.feed != Feed::kTube || s_.portShell', 'if (!s_.holding || s_.portShell')
    'single action turns again'               = @('            if (s_.hammerBack)
                s_.hammerBack = false;', '            if (false)
                s_.hammerBack = false;')
    'the cylinder opens with the hammer back' = @('|| s_.cylinderOpen || s_.hammerBack)
            return Event::kNone;  // (the hammer back', '|| s_.cylinderOpen)
            return Event::kNone;  // (the hammer back')
    'a hammer spur on every revolver'         = @('|| !t_.hammerSpur ||', '||')
    'the cover always needs the bolt back'    = @('if (o_.coverNeedsBoltBack && t_.openBolt && !s_.cocked)', 'if (t_.openBolt && !s_.cocked)')
    'a belt feeds with the cover open'        = @('return t_.feed != Feed::kBelt || (!s_.coverOpen && s_.beltLaid);', 'return t_.feed != Feed::kBelt || s_.beltLaid;')
    'the check stroke at 0.1'                 = @('kCheckStroke = 0.2;', 'kCheckStroke = 0.1;')
    'the full stroke at 1.0'                  = @('kFullStroke = 0.9;', 'kFullStroke = 1.0;')
    'a paddle on any gun'                     = @('return t_.release == Release::kPaddle && Magazined()', 'return Magazined()')
    'chamber shown at the full stroke'        = @('&& fraction < kFullStroke && !s_.boltLocked)', '&& !s_.boltLocked)')
}

$caught = 0
$i = 0
foreach ($name in $mutants.Keys) {
    $i++
    $from, $to = $mutants[$name] | ForEach-Object { $_.Replace("`r`n", "`n") }
    if (-not $header.Contains($from)) { Write-Host "MISSING  $name (its text isn't in gunmech.h any more: update this script)"; continue }
    $dir = Join-Path $out "m$i"
    New-Item -ItemType Directory -Force $dir | Out-Null
    Set-Content -Path (Join-Path $dir 'gunmech.h') -Value $header.Replace($from, $to) -NoNewline -Encoding ascii
    Set-Content -Path (Join-Path $dir 'test.cpp') -Value $test -NoNewline -Encoding ascii
    cmd /c "call ""$vs\VC\Auxiliary\Build\vcvarsall.bat"" x86 >nul 2>&1 & cd /d ""$dir"" & cl /nologo /std:c++20 /EHsc /O1 test.cpp /Fe:test.exe >nul"
    if (-not (Test-Path (Join-Path $dir 'test.exe'))) { Write-Host "NOBUILD  $name"; continue }
    $lines = & (Join-Path $dir 'test.exe')
    $fails = @($lines | Where-Object { $_ -match ' FAIL ' }).Count
    if ($fails -gt 0) { $caught++; Write-Host ("CAUGHT   {0} ({1} checks fail)" -f $name, $fails) } else { Write-Host "MISSED   $name" }
}
Write-Host ("{0} of {1} mutants caught" -f $caught, $mutants.Count)
if ($caught -ne $mutants.Count) { exit 1 }
