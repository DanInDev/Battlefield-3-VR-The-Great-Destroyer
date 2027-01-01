# BF3 VR Multiplayer: join a friend's (or your own) private Venice Unleashed server in VR.
# Usage: double-click "Join BF3 VR.bat", paste the vu://join link the host gave you. Or: join.ps1 -Link 'vu://join/<guid>/<password>'
# What it does: writes the server into bf3vr.ini ([together] servers: the mod loads only for a server listed there), starts the
# mod's injector in together mode, starts SteamVR if it isn't running, then starts the VU client with the link.
# The password stays in the link VU is started with; it is not written anywhere by this script.
# -Browse: the VR directory's servers (docs/MULTIPLAYER.md) listed to pick from: an open one is joined by its GUID alone, an
# invite-only one asks for its host's link. The directory's address: -Directory http://host:47300, or directory= under [together]
# in bf3vr.ini. -ListOnly: the list, nothing joined.
param([string]$Link, [switch]$NoSteamVR, [switch]$IniOnly, [switch]$Browse, [string]$Directory, [switch]$ListOnly)

$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$vu = Join-Path $env:LOCALAPPDATA 'VeniceUnleashed\client\vu.exe'
$ini = Join-Path $here 'bf3vr.ini'

function Stop-WithMessage([string]$Text) {
	Write-Host ''
	Write-Host $Text -ForegroundColor Yellow
	Read-Host 'Press Enter to close'
	exit 1
}

foreach ($file in 'bf3vr.dll', 'injector.exe', 'bf3vr.ini') {
	if (-not (Test-Path -LiteralPath (Join-Path $here $file))) { Stop-WithMessage "$file is missing beside this script: unzip the whole package again (an antivirus may have removed it)." }
}
if (-not (Test-Path -LiteralPath $vu)) { Stop-WithMessage "Venice Unleashed isn't installed (no $vu). Install it from veniceunleashed.net and sign in once." }
$guard = Get-Process | Where-Object { $_.ProcessName -match '^bf6|battlefield ?6|EasyAntiCheat|EAAntiCheat\.GameService' }
if ($guard) { Stop-WithMessage "Close $(($guard.ProcessName | Select-Object -Unique) -join ', ') first: the VR mod never runs beside anti-cheat games." }

if ($Browse -or $ListOnly) {
	if (-not $Directory) {
		$d = [regex]::Match([IO.File]::ReadAllText($ini), '(?m)^\s*directory\s*=\s*(\S+)\s*$')
		if ($d.Success) { $Directory = $d.Groups[1].Value }
	}
	if (-not $Directory) { Stop-WithMessage 'No VR directory: pass -Directory http://<host>:47300, or put directory=http://<host>:47300 under [together] in bf3vr.ini.' }
	try { $list = @(((Invoke-WebRequest -UseBasicParsing ($Directory.TrimEnd('/') + '/servers') -TimeoutSec 5).Content | ConvertFrom-Json).servers) }
	catch { Stop-WithMessage "The VR directory at $Directory didn't answer ($($_.Exception.Message))." }
	if (-not $list.Count) { Stop-WithMessage 'The VR directory lists no server right now.' }
	Write-Host ''
	for ($i = 0; $i -lt $list.Count; $i++) {
		$e = $list[$i]
		Write-Host ('{0,2}  {1,-28} {2,-16} {3,-18} {4,3} players, {5,2} in VR  {6}  v{7}' -f ($i + 1), $e.name, $e.map, $e.mode, $e.players, $e.vr,
			$(if ($e.join -eq 'open') { 'open' } else { 'invite only' }), $e.version)
	}
	if ($ListOnly) { exit 0 }
	$pick = 0
	if (-not [int]::TryParse((Read-Host 'Number to join'), [ref]$pick) -or $pick -lt 1 -or $pick -gt $list.Count) { Stop-WithMessage 'No server picked.' }
	$chosen = $list[$pick - 1]
	if ($chosen.join -eq 'open') { $Link = "vu://join/$($chosen.guid)" }
	else {
		$Link = Read-Host "$($chosen.name) is invite only: paste the link its host gave you"
		if ((($Link -replace '-', '').ToLowerInvariant()) -notmatch [regex]::Escape($chosen.guid)) { Stop-WithMessage "That link is for another server than $($chosen.name)." }
	}
}
if (-not $Link) { $Link = Read-Host 'Paste the vu://join link from the host' }
$Link = $Link.Trim().Trim('"')
if ($Link -notmatch '^vu://join/([0-9a-fA-F]{8}-?[0-9a-fA-F]{4}-?[0-9a-fA-F]{4}-?[0-9a-fA-F]{4}-?[0-9a-fA-F]{12})(/[A-Za-z0-9]+)?/?$') {
	Stop-WithMessage 'That is not a vu://join link (vu://join/<server id>/<password>). Ask the host for theirs.'
}
$guid = ($Matches[1] -replace '-', '').ToLowerInvariant()

# [together] servers: this server added once (a list, comma separated)
$text = [IO.File]::ReadAllText($ini)
if ($text -notmatch '(?m)^\[together\]') { $text = $text.TrimEnd() + "`r`n`r`n[together]`r`nservers=`r`n" }
if ($text -notmatch '(?m)^\s*servers\s*=') { $text = $text -replace '(?m)^\[together\]\s*$', "[together]`r`nservers=" }
$line = [regex]::Match($text, '(?m)^\s*servers\s*=(.*)$')
$listed = @($line.Groups[1].Value -split '[,;\s]+' | Where-Object { $_ } | ForEach-Object { ($_ -replace '-', '').ToLowerInvariant() })
if ($listed -notcontains $guid) {
	$new = (@($listed) + $guid) -join ', '
	$text = $text.Substring(0, $line.Index) + "servers=$new" + $text.Substring($line.Index + $line.Length)
	[IO.File]::WriteAllText($ini, $text, (New-Object Text.UTF8Encoding($false)))
	Write-Host "Server $guid added to bf3vr.ini."
}
if ($IniOnly) { exit 0 }

# A VU client already open would get the link without its password: it has to be closed first.
$open = @(Get-CimInstance Win32_Process -Filter "Name = 'vu.exe'" | Where-Object { $_.CommandLine -notmatch '(^|\s)-server(\s|$)|-crashserver' })
if ($open.Count) { Stop-WithMessage 'Venice Unleashed is open: close it first (the join link only carries its password into a client it starts).' }

# Battlefield 3's graphics the mod was tuned with (gamesettings.txt beside this script; your old settings file kept once as
# PROF_SAVE_profile.before-bf3vr). Before #65 a together start never set them, and the game's post anti-aliasing blurred the headset.
$gs = Join-Path $here 'gamesettings.ps1'
if (Test-Path -LiteralPath $gs) {
	. $gs
	foreach ($l in (GsSetProfile (Join-Path $here 'gamesettings.txt'))) { Write-Host $l }
}

if (-not $NoSteamVR -and -not (Get-Process vrserver -ErrorAction SilentlyContinue)) {
	Write-Host 'Starting SteamVR (put the headset on and connect it: Steam Link, Air Link or a cable)...'
	Start-Process 'steam://run/250820'
}

$injector = Join-Path $here 'injector.exe'
if (-not (Get-CimInstance Win32_Process -Filter "Name = 'injector.exe'" | Where-Object { $_.ExecutablePath -eq $injector })) {
	Start-Process -FilePath $injector -ArgumentList '--together' -WorkingDirectory $here -WindowStyle Minimized
}
Start-Process -FilePath $vu -ArgumentList $Link -WorkingDirectory (Split-Path $vu)
Write-Host 'Venice Unleashed is starting with the join link; the mod loads when its window opens (see injector-together.log and bf3vr.log here).'
Write-Host 'Pick your soldier, deploy, and play. Other VR players see your head, hands and gun; you see theirs.'

# The game takes the mod's key presses (crouch, use, reload) only while its window is in front, and SteamVR or this window would keep
# the focus (issue #13): the game's window brought to the front once it opens. This script may: it is the player's own click.
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class JoinFocus { [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h); [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c); }'
$deadline = (Get-Date).AddSeconds(90)
$window = [IntPtr]::Zero
while ((Get-Date) -lt $deadline -and $window -eq [IntPtr]::Zero) {
	Start-Sleep 2
	$client = Get-Process vu -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -like '*Venice Unleashed*' } | Select-Object -First 1
	if ($client) { $window = $client.MainWindowHandle }
}
if ($window -ne [IntPtr]::Zero) {
	Start-Sleep 3
	[void][JoinFocus]::ShowWindow($window, 9)
	[void][JoinFocus]::SetForegroundWindow($window)
	Write-Host 'The game window is in front. If it ever loses the focus (a click on the desktop), click into it once.'
} else {
	Write-Host 'The game window did not open within 90 s: check injector-together.log here.'
}
Start-Sleep 5
