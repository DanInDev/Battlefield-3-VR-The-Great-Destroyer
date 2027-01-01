# Everything a host machine runs for a VR session, in one command (docs/MULTIPLAYER.md "A dedicated server machine"): the VR directory,
# the VU server, then, once its RCON answers, the squad against bots (M1) and the directory's heartbeat. Each piece is skipped when it
# is already up, so running it again after a crash is safe.
#   server\host.ps1 [-Bots <the instance's, 8>] [-Difficulty peaceful|easy|medium|hard|extreme] [-NoSquad] [-NoDirectory] [-Headless] [-InstancePath <dir>]
#   server\host.ps1 -Check     what would run, nothing started
# The server's own steps are server\vu-server.ps1's (each in its own PowerShell: it ends with exit). Windows PowerShell 5.1.
param([int]$Bots = -1, [string]$Difficulty, [switch]$NoSquad, [switch]$NoDirectory, [switch]$Headless, [string]$InstancePath, [switch]$Check, [int]$DirectoryPort = 47300)

$ErrorActionPreference = 'Stop'
$server = Join-Path $PSScriptRoot 'vu-server.ps1'
$instanceArgs = if ($InstancePath) { @('-InstancePath', $InstancePath) } else { @() }

function Invoke-Server([string[]]$words) {
	# Continue, not Stop, here: under Windows PowerShell 5.1 a child's stderr line merged by 2>&1 is an error record, and with Stop the
	# first "RCON: no server" while the level loads ended the whole script (the first bench run of host.ps1, 2026-12-14).
	$ErrorActionPreference = 'Continue'
	$out =& powershell -NoProfile -ExecutionPolicy Bypass -File $server @words @instanceArgs 2>&1
	return @{ Ok = ($LASTEXITCODE -eq 0); Text = ($out | ForEach-Object { "$_" }) -join "`n" }
}
function Test-Listening([int]$port) {
	return [bool](Get-NetTCPConnection -State Listen -LocalPort $port -ErrorAction SilentlyContinue)
}
function Test-ServerUp { return [bool](Get-CimInstance Win32_Process -Filter "Name = 'vu.exe' OR Name = 'vu.com'" | Where-Object { $_.CommandLine -match '-server' }) }

# 1. The directory, in its own window (it serves until closed).
if ($NoDirectory) { Write-Host 'Directory: skipped (-NoDirectory)' }
elseif (Test-Listening $DirectoryPort) { Write-Host "Directory: already listening on TCP $DirectoryPort" }
elseif ($Check) { Write-Host "Directory: would start server\vr-directory.ps1 on TCP $DirectoryPort" }
else {
	Start-Process powershell -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-NoExit', '-File', "`"$(Join-Path $PSScriptRoot 'vr-directory.ps1')`"", '-Port', $DirectoryPort) | Out-Null
	Write-Host "Directory: started on TCP $DirectoryPort (its own window; forward TCP $DirectoryPort for players outside the network)"
}

# A newer bfvr-sync beside this script than in the instance goes in before the server starts (an updated mod, an instance made before it).
function Get-ModVersion([string]$Folder) {
	$json = Join-Path $Folder 'mod.json'
	if (-not (Test-Path -LiteralPath $json)) { return $null }
	try { return [version](([IO.File]::ReadAllText($json) | ConvertFrom-Json).Version) } catch { return $null }
}
$instance = if ($InstancePath) { $InstancePath } else { Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Battlefield 3\Server' }
$ours = Get-ModVersion (Join-Path $PSScriptRoot 'mods\bfvr-sync')
$theirs = Get-ModVersion (Join-Path $instance 'Admin\Mods\bfvr-sync')

# 2. The server.
if (-not (Test-ServerUp) -and $ours -and $theirs -and $ours -gt $theirs) {
	if ($Check) { Write-Host "VR: would update bfvr-sync $theirs to $ours" }
	else { $r = Invoke-Server @('mod', 'bfvr-sync'); Write-Host "VR: $(if ($r.Ok) { "bfvr-sync $theirs updated to $ours" } else { $r.Text })" }
}
if (Test-ServerUp) { Write-Host 'Server: already running' }
elseif ($Check) { Write-Host "Server: would run vu-server.ps1 start$(if ($Headless) { ' -Headless' })" }
else {
	$r = Invoke-Server (@('start') + $(if ($Headless) { @('-Headless') } else { @() }))
	Write-Host $r.Text
	if (-not $r.Ok) { Write-Host 'Server: did not start; nothing more done.'; exit 1 }
}
if ($Check) { Write-Host "Then: the game's tickets and bots$(if ($Bots -ge 0) { " ($Bots)" }), directory (each once the server's RCON answers)"; exit 0 }

# 3. Wait for RCON (the level loads first: a minute or two on a slow disk).
$deadline = (Get-Date).AddMinutes(4)
$up = $false
while (-not $up -and (Get-Date) -lt $deadline) {
	$r = Invoke-Server @('rcon', 'serverInfo')
	if ($r.Ok -and $r.Text -match '^OK') { $up = $true } else { Start-Sleep -Seconds 5 }
}
if (-not $up) { Write-Host "Server: RCON didn't answer in 4 minutes (vu-server.ps1 status says more)."; exit 1 }
Write-Host 'Server: RCON answers.'
$r = Invoke-Server @('guid')  # (the invite link and the directory need it)
Write-Host "ID: $(($r.Text -split "`n")[0])"

# 4. The instance's game (vu-server.ps1 game, the launcher's Host page): its tickets, and the squad against its bots; then the heartbeat.
$r = Invoke-Server @('game')
$tickets = if ($r.Text -match 'tickets (\d+)%') { $Matches[1] } else { '100' }
if ($Bots -lt 0) { $Bots = if ($r.Text -match '(\d+) bots') { [int]$Matches[1] } else { 8 } }
$r = Invoke-Server @('rcon', 'vars.gameModeCounter', $tickets)
Write-Host "Tickets: $tickets% ($($r.Text))"
if ($NoSquad) { Write-Host 'Squad: skipped (-NoSquad): fun-bots as it is set' }
else { $r = Invoke-Server @('squad', "$Bots"); Write-Host "Squad: $($r.Text)" }
# The bots' difficulty (#113): the one asked for, else the one last set on this instance (fun-bots keeps none over a restart).
$r = if ($Difficulty) { Invoke-Server @('difficulty', $Difficulty) } else { Invoke-Server @('difficulty') }
if ($Difficulty -or $r.Text -notmatch '^No bot difficulty') {
	if (-not $Difficulty -and $r.Text -match "difficulty: (\w+)") { $r = Invoke-Server @('difficulty', $Matches[1]) }
	Write-Host "Bots: $($r.Text)"
}
if ($NoDirectory) { Write-Host 'Heartbeat: skipped (-NoDirectory)' }
else { $r = Invoke-Server @('directory'); Write-Host "Heartbeat: $($r.Text)" }
Write-Host 'Up. Players: together\join.ps1 -Browse -Directory http://<this machine''s address>:47300, or the host''s invite link.'
