# The multiplayer package: one folder for a VR player joining a private VU server (together\README-MULTIPLAYER.txt), from this build.
# Usage: tools\package-together.ps1 [-Out <folder>]   (default build\bf3vr-multiplayer, and build\bf3vr-multiplayer.zip beside it)
param([string]$Out)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (-not $Out) { $Out = Join-Path $root 'build\bf3vr-multiplayer' }
# (gamesounds.exe: the mod cuts its sounds from the player's own game with it on its first start; without it the reloads by hand
# are silent, as the first test install was, 2026-12-01)
$binaries = 'build\bf3vr.dll', 'build\injector.exe', 'build\gamesounds.exe', 'build\bf3vr_launcher.exe'  # (the launcher: docs/LAUNCHER.md, #69)
foreach ($file in $binaries) {
	if (-not (Test-Path -LiteralPath (Join-Path $root $file))) { throw "Missing ${file}: run build.bat first." }
}
if (Test-Path -LiteralPath $Out) { Remove-Item -LiteralPath $Out -Recurse -Force }
New-Item -ItemType Directory -Force $Out | Out-Null
Copy-Item ($binaries | ForEach-Object { Join-Path $root $_ }) $Out
Get-ChildItem (Join-Path $root 'release\settings') -File | Where-Object { $_.Name -ne 'README.txt' } | Copy-Item -Destination $Out
Get-ChildItem (Join-Path $root 'together') -File | Copy-Item -Destination $Out  # (together\gamesettings.txt over release's: #65)
Copy-Item (Join-Path $root 'tools\gamesettings.ps1') $Out  # join.ps1 sets the game's graphics with it (#65)
Copy-Item (Join-Path $root 'tools\report.ps1') (Join-Path $Out 'report-cleaner.ps1')  # session-report.ps1 cleans with its RepPrivate
Copy-Item (Join-Path $root 'LICENSE') $Out
# The host's side (#69): the launcher's Host page runs these from the server folder beside it.
$host_ = New-Item -ItemType Directory -Force (Join-Path $Out 'server\mods')
Copy-Item ('host.ps1', 'vu-server.ps1', 'vr-directory.ps1', 'bot-difficulty.txt' | ForEach-Object { Join-Path $root "server\$_" }) $host_.Parent.FullName
Copy-Item (Join-Path $root 'server\instance-template') $host_.Parent.FullName -Recurse
Copy-Item (Join-Path $root 'server\mods\bfvr-sync') $host_.FullName -Recurse
if (Test-Path (Join-Path $root 'THIRD-PARTY-NOTICES.txt')) { Copy-Item (Join-Path $root 'THIRD-PARTY-NOTICES.txt') $Out }

# [together]: no server yet (join.ps1 adds the host's), the pose port
$ini = Join-Path $Out 'bf3vr.ini'
$text = [IO.File]::ReadAllText($ini)
$serverLines = "; Private VU servers the mod loads for (Join BF3 VR.bat adds the one in your link). Never public servers.`r`nservers=`r`n; Where this player's head and hands are served for the server mod (127.0.0.1 only).`r`npose_port=47290"
if ($text -notmatch '(?m)^\[together\]') {
	$text = $text.TrimEnd() + "`r`n`r`n[together]`r`n" + $serverLines + "`r`n"
	[IO.File]::WriteAllText($ini, $text, (New-Object Text.UTF8Encoding($false)))
} elseif ($text -notmatch '(?m)^\s*servers\s*=') {
	# The template's own [together] (holsters, height: #57): the server lines go first under its header.
	$text = ([regex]'(?m)^\[together\][ \t]*\r?$').Replace($text, [System.Text.RegularExpressions.MatchEvaluator] { param($m) "[together]`r`n" + $serverLines }, 1)
	[IO.File]::WriteAllText($ini, $text, (New-Object Text.UTF8Encoding($false)))
}
$zip = "$Out.zip"
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
Compress-Archive -Path (Join-Path $Out '*') -DestinationPath $zip
Write-Host "Package: $Out ($((Get-ChildItem $Out -Recurse -File).Count) files) and $zip ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
