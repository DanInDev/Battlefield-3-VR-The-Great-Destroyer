# The session report (together\session-report.ps1) on made-up logs: nothing private may reach the zip. Each check prints PASS or FAIL; the
# exit code is the number failed.
#   1  the cleaning: a join link, GUIDs (plain and dashed), password/token lines, IP addresses, the user's folder, the PC's name
#   2  a whole report on a scratch folder: the zip made, the files in it, none of the private values anywhere in it
# Usage: powershell -File tools\sessionreporttest.ps1
$ErrorActionPreference = 'Stop'
$report = Join-Path $PSScriptRoot '..\together\session-report.ps1'
. $report
$script:failed = 0
function Check([bool]$ok, [string]$what) { Write-Host ("  {0}  {1}" -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $what); if (-not $ok) { $script:failed++ } }

$guid = 'a1b2c3d4e5f60718293a4b5c6d7e8f90'
$dashed = 'A1B2C3D4-E5F6-0718-293A-4B5C6D7E8F90'
$join = "vu://join/$guid/secretpass123"
$user = [Environment]::GetFolderPath('UserProfile')
$sample = @(
    "Launch: $join",
    "server $dashed answered",
    'vars.gamePassword secretpass123',
    'rconpassword=hunter2hunter2',
    'token: tok-0123456789abcdef',
    'joined 203.0.113.7:25200, bridge 127.0.0.1:47290',
    "log in $user\AppData\Local\bf3vr-together",
    "made on $env:COMPUTERNAME",
    'Pose bridge: the server runs bfvr-sync 0.2.0'
) -join "`r`n"
$secrets = 'secretpass123', 'hunter2hunter2', 'tok-0123456789abcdef', '203.0.113.7', $guid, $dashed, $user, $env:COMPUTERNAME

Write-Host '1  cleaning'
$clean = Clean-ReportText $sample
foreach ($s in $secrets) { Check (-not $clean.ToLowerInvariant().Contains($s.ToLowerInvariant())) "gone: $($s.Substring(0, [Math]::Min(6, $s.Length)))..." }
Check ($clean.Contains('vu://join/<removed>') -and $clean.Contains('guid:A1B2...') -and $clean.Contains('127.0.0.1:47290') -and $clean.Contains('%USERPROFILE%')) 'kept readable: the join link marked, the GUID cut to 4, loopback kept, the folder as %USERPROFILE%'
Check ($clean.Contains('bfvr-sync 0.2.0')) 'ordinary lines untouched'
Check (-not (Test-ReportLeak $clean) -and (Test-ReportLeak $sample)) 'the leak check: the raw text caught, the cleaned one passes'

Write-Host '2  a whole report'
$scratch = Join-Path ([IO.Path]::GetTempPath()) ("bf3vr-reporttest-" + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Force $scratch | Out-Null
try {
    [IO.File]::WriteAllText((Join-Path $scratch 'bf3vr.log'), "BF3 VR build test`r`n$sample")
    [IO.File]::WriteAllText((Join-Path $scratch 'launch.log'), $sample)
    [IO.File]::WriteAllText((Join-Path $scratch 'bf3vr.ini'), "[together]`r`ndirectory=http://198.51.100.4:47300`r`n")
    [IO.File]::WriteAllText((Join-Path $scratch 'vrserver.txt'), $join)
    $null = & powershell -NoProfile -ExecutionPolicy Bypass -File $report -Folder $scratch -Name 'Te st!'
    $zip = @(Get-ChildItem (Join-Path $scratch 'reports') -Filter '*.zip' -ErrorAction SilentlyContinue)
    Check ($zip.Count -eq 1 -and $zip[0].Name -like 'bf3vr-report-*-Test.zip') "one zip, the name cleaned ($(if ($zip) { $zip[0].Name }))"
    if ($zip) {
        $out = Join-Path $scratch 'unzipped'
        Expand-Archive $zip[0].FullName $out
        $names = (Get-ChildItem $out).Name | Sort-Object
        Check (($names -join ',') -eq 'about.txt,bf3vr.ini,bf3vr.log,launch.log') "in it: $($names -join ', ') (no vrserver.txt)"
        $all = ((Get-ChildItem $out | ForEach-Object { [IO.File]::ReadAllText($_.FullName) }) -join "`n").ToLowerInvariant()
        $leaks = @($secrets + '198.51.100.4' + 'vu://join/a1' | Where-Object { $all.Contains($_.ToLowerInvariant()) })
        Check ($leaks.Count -eq 0) "nothing private in the zip$(if ($leaks) { ': ' + ($leaks.Count) + ' found' })"
    }
} finally {
    Remove-Item -LiteralPath $scratch -Recurse -Force -ErrorAction SilentlyContinue
}
Write-Host ("{0}: {1} failed" -f $(if ($script:failed) { 'FAIL' } else { 'PASS' }), $script:failed)
exit $script:failed
