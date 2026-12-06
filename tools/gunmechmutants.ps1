# gunmechtest against broken rules (#81): each mutant is src\gunmech.h with one rule changed, built with tools\gunmechtest.cpp into build\mutants\,
# and must FAIL the test. A mutant that passes means a rule the test doesn't hold. Not part of the gate (it builds 8 programs); run it after
# changing gunmech.h or its test:  powershell -File tools\gunmechmutants.ps1
# The first four mutants are the independent verifier's of 2026-12-06 (they passed the first version of the test).

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'build\mutants'
New-Item -ItemType Directory -Force $out | Out-Null
$header = Get-Content (Join-Path $root 'src\gunmech.h') -Raw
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
}

$caught = 0
$i = 0
foreach ($name in $mutants.Keys) {
    $i++
    $from, $to = $mutants[$name]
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
