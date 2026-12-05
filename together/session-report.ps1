# BF3 VR together: a session report to send after a test with others (docs/MULTIPLAYER.md, "Testing with others").
# Usage: double-click "Make a report.bat" after playing, or: session-report.ps1 [-Name <your name>] [-Server <path to server\vu-server.ps1>]
# It zips the mod's logs and settings from this folder into reports\ beside it, with what must never be shared taken out first: join
# links (they carry the password), server GUIDs (cut to 4 characters), passwords and tokens, IP addresses, your Windows user name in
# paths. The host adds -Server: the server's own answers (bfvr.sync report, stats, directory) go in too, cleaned the same way.
# SteamVR's and VU's own logs are never included (they hold the join link). Nothing is sent anywhere: you send the zip yourself.
param([string]$Name = 'player', [string]$Server, [string]$Folder = $PSScriptRoot, [switch]$NoZip)

$ErrorActionPreference = 'Stop'

# The campaign report's cleaner (tools\report.ps1 RepPrivate: the user's folder, user, PC and account names, e-mail and IP addresses,
# tokens, account ids, long codes, each also when URL- or JSON-encoded) does most of it: one cleaner to keep right, not two. In the
# package it sits beside this as report-cleaner.ps1 (tools\package-together.ps1). Its file only defines functions when dot-sourced.
$cleaner = @((Join-Path $PSScriptRoot 'report-cleaner.ps1'), (Join-Path $PSScriptRoot '..\tools\report.ps1')) | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $cleaner) { throw 'report-cleaner.ps1 is missing beside this script: unpack the whole together package again.' }
. $cleaner
$script:repNames = @(@($env:USERNAME, $env:COMPUTERNAME, (Split-Path -Leaf $env:USERPROFILE)) + @(RepFullNames) |
    Where-Object { $_ -and $_.Length -ge 3 } | Select-Object -Unique | Sort-Object Length -Descending)

# What must not leave the PC, taken out of a text: the together parts first (RepPrivate knows none of them), then RepPrivate.
function Clean-ReportText([string]$text) {
    if (-not $text) { return '' }
    $text = [regex]::Replace($text, 'vu://join/\S*', 'vu://join/<removed>')
    $text = [regex]::Replace($text, '(?i)\b([0-9a-f]{8})-?([0-9a-f]{4})-?([0-9a-f]{4})-?([0-9a-f]{4})-?([0-9a-f]{12})\b', { param($m) 'guid:' + $m.Groups[1].Value.Substring(0, 4) + '...' })
    # (VU's and RCON's own form: "vars.gamePassword secret", a space, not the "=" RepPrivate looks for)
    $text = [regex]::Replace($text, '(?im)((?:game|admin|rcon)?password|token|server\.key)(\s*[=: ]\s*)\S+', '$1$2<removed>')
    $text = [regex]::Replace($text, '\b(?:\d{1,3}\.){3}\d{1,3}\b', { param($m) if ($m.Value -eq '127.0.0.1') { $m.Value } else { '<ip>' } })
    return (RepPrivate $text) -join "`r`n"
}

# Whether a cleaned text still holds anything that must not leave (the last check before the zip).
function Test-ReportLeak([string]$text) {
    return ($text -match 'vu://join/(?!<removed>)') -or ($text -match '(?i)\b[0-9a-f]{8}-?[0-9a-f]{4}-?[0-9a-f]{4}-?[0-9a-f]{4}-?[0-9a-f]{12}\b')
}

if ($MyInvocation.InvocationName -eq '.') { return }  # dot-sourced: the functions only (tools\sessionreporttest.ps1)

$safeName = ($Name -replace '[^A-Za-z0-9_-]', '')
if (-not $safeName) { $safeName = 'player' }
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$work = Join-Path ([IO.Path]::GetTempPath()) "bf3vr-report-$stamp"
New-Item -ItemType Directory -Force $work | Out-Null
$said = New-Object System.Collections.Generic.List[string]

$files = 'bf3vr.log', 'bf3vr_xr.log', 'injector-together.log', 'launch.log', 'start-test.log', 'bf3vr.ini', 'weapon.txt', 'holsters.txt', 'gamesettings.txt'
foreach ($f in $files) {
    $path = Join-Path $Folder $f
    if (-not (Test-Path -LiteralPath $path)) { continue }
    $text = Clean-ReportText ([IO.File]::ReadAllText($path))
    if (Test-ReportLeak $text) { $said.Add("$f left out: something private couldn't be cleaned out of it"); continue }
    [IO.File]::WriteAllText((Join-Path $work $f), $text, (New-Object Text.UTF8Encoding($false)))
    $said.Add("$f")
}

# The PC, briefly: what a report needs to tell one setup from another.
$gpu = try { (Get-CimInstance Win32_VideoController | Select-Object -ExpandProperty Name) -join ', ' } catch { '?' }
$os = try { (Get-CimInstance Win32_OperatingSystem).Caption } catch { '?' }
$first = if (Test-Path -LiteralPath (Join-Path $Folder 'bf3vr.log')) { (Get-Content -LiteralPath (Join-Path $Folder 'bf3vr.log') -TotalCount 1) } else { 'no bf3vr.log' }
$about = @("Report $stamp from $safeName", "Mod: $first", "Windows: $os", "Graphics: $gpu",
    "SteamVR running: $([bool](Get-Process vrserver -ErrorAction SilentlyContinue))", '') -join "`r`n"

if ($Server) {
    foreach ($what in 'report', 'stats', 'directory') {
        $answer = try { "$(& $Server rcon bfvr.sync $what)" } catch { "no answer: $($_.Exception.Message)" }
        $about += "--- bfvr.sync $what`r`n$answer`r`n"
    }
}
$about = Clean-ReportText $about
if (-not (Test-ReportLeak $about)) { [IO.File]::WriteAllText((Join-Path $work 'about.txt'), $about, (New-Object Text.UTF8Encoding($false))) }

if ($NoZip) { Write-Host $work; return }
$outDir = Join-Path $Folder 'reports'
New-Item -ItemType Directory -Force $outDir | Out-Null
$zip = Join-Path $outDir "bf3vr-report-$stamp-$safeName.zip"
Compress-Archive -Path (Join-Path $work '*') -DestinationPath $zip -Force
Remove-Item -LiteralPath $work -Recurse -Force
Write-Host "Report written: $zip"
Write-Host "In it: $($said -join ', '), about.txt. Join links, server IDs, passwords, addresses and your user name were taken out."
Write-Host 'Send it to the host yourself (Discord, e-mail): nothing was sent anywhere.'
