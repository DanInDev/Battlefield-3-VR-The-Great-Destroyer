# The together test bench (issue #16): the VR mod in a VU client on our own server, worked from the monitor, nobody in the headset.
# What BF4-VR's pipe does, from the mod's own live files (weapon.txt, depth3d.txt beside the DLL) and the server mod's RCON.
#
#   tools\together-bench.ps1 install              this build (bf3vr.dll, injector.exe, gamesounds.exe) into the test install
#   tools\together-bench.ps1 start                server up (bots peaceful), the client joined with the mod, soldier picked, deployed
#   tools\together-bench.ps1 pick                 the soldier card and DEPLOY on a client already open (start's last step)
#   tools\together-bench.ps1 deploy               deploy again (after a death)
#   tools\together-bench.ps1 click <fx> <fy> ...  clicks at fractions of the client window (the menus: customize, weapons, gadgets)
#   tools\together-bench.ps1 press fire|aim [ms]   the fire (left) or aim (right) mouse button held ms (400) in the client window (C4 is thrown with aim)
#   tools\together-bench.ps1 wheel <fx> <fy> <n>  the mouse wheel there, n notches (+ up, - down): a menu's list scrolled
#   tools\together-bench.ps1 key <key> ...        the game's keys pressed in the client window, by scan code, 1.5 s apart: 1-9 the weapon slots
#                                                 (2 the sidearm, 3 and 4 the gadgets), E use, F knife, G grenade, Q spot, R reload, Tab, Space
#   tools\together-bench.ps1 set '<line>' ...     weapon.txt lines, each replacing the line with the same first word ('-word' removes it)
#   tools\together-bench.ps1 depth '<line>' ...   the same for depth3d.txt
#   tools\together-bench.ps1 lines                weapon.txt and depth3d.txt as they are
#   tools\together-bench.ps1 shot <file.png>      the game window as it is (with "set 'streamview 0'": both eyes side by side)
#   tools\together-bench.ps1 burst <n> [every]    n frames in a row, one every 'every' frames, as eye_burst_<i>.bmp beside the DLL
#   tools\together-bench.ps1 poses save|play|stop the headset's last minute of poses saved beside the DLL (poserec.txt), played back as
#                                                 this player's pose (the headset's motion on the bench), or stopped (#66, #25)
#   tools\together-bench.ps1 stand [on|off]       VR_Stand ahead of you mirroring your pose; with nobody in the headset a made-up one
#                                                 ('fake reach', the server mod's)
#   tools\together-bench.ps1 rcon <words>         the server's RCON (bfvr.sync ..., admin....)
#   tools\together-bench.ps1 log [regex] [n]      the mod's log, the per-second timing lines left out
#   tools\together-bench.ps1 status               processes, the player, its gun, the stand-in, the server mod's counts
#   tools\together-bench.ps1 stop                 the client closed (the server stays)
#
# With a simulated headset and controllers (tools\simxr, issue #25): -Sim with any of the above. The client then runs on our own OpenXR runtime, not
# SteamVR, from an install of its own (build\simbench: what the mod learns from made-up hands never reaches the one the owner plays from).
#   tools\together-bench.ps1 install -Sim         this build and the runtime there, its settings copied from the together install
#   tools\together-bench.ps1 start -Sim           as start, in the simulated headset
#   tools\together-bench.ps1 sim <file.txt>       a script of head, hands and buttons (tools\simxr\simtrack.h says how it's written) played to its end
#   tools\together-bench.ps1 sim '<line>' ...     the same, its lines given here: sim '0 left -0.2 -0.1 0.1 over 0.4' '+0.5 left squeeze 1'
#                                                 pictures it saves: build\simbench\<name>_left.bmp, _right.bmp, as the headset would get them
#
# No owner guard (the owner, 2026-12-06: "Remove the guard ... if it is bothersome I will stop it"): the bench clicks, presses keys and
# takes the focus whenever it's run. Screenshots and eye pictures stay out of the repository (beside the DLL, or a path outside the checkout).

param(
	[Parameter(Position = 0)][ValidateSet('install', 'start', 'delay', 'pick', 'deploy', 'click', 'press', 'wheel', 'key', 'set', 'depth', 'lines', 'shot', 'burst', 'poses', 'stand', 'rcon', 'log', 'status', 'stop', 'sim')]
	[string]$Action = 'status',
	[Parameter(Position = 1, ValueFromRemainingArguments = $true)] [string[]]$Rest = @(),
	[string]$Install,
	[switch]$Sim
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if ($Action -eq 'sim') { $Sim = $true }
if (-not $Install) { $Install = if ($Sim) { Join-Path $root 'build\simbench' } else { Join-Path $env:LOCALAPPDATA 'bf3vr-together' } }
$vs = Join-Path $root 'server\vu-server.ps1'
$log = Join-Path $Install 'bf3vr.log'

Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class Bench {
	[StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
	[StructLayout(LayoutKind.Sequential)] public struct LII { public uint cbSize; public uint dwTime; }
	[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
	[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
	[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
	[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
	[DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool altTab);
	[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
	[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, UIntPtr e);
	[DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint f, UIntPtr e);
	[DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
	[DllImport("user32.dll")] public static extern bool GetLastInputInfo(ref LII p);
	[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
	public static uint IdleMs() { LII l = new LII(); l.cbSize = 8; GetLastInputInfo(ref l); return (uint)Environment.TickCount - l.dwTime; }
}
'@
[void][Bench]::SetProcessDPIAware()

function Invoke-Rcon { & $vs rcon @args }
function Get-Client {
	$c = Get-CimInstance Win32_Process -Filter "Name = 'vu.exe'" | Where-Object { $_.CommandLine -notmatch '(^|\s)-server(\s|$)|-crashserver' } | Select-Object -First 1
	if (-not $c) { return $null }
	$p = Get-Process -Id $c.ProcessId -ErrorAction SilentlyContinue
	if (-not $p -or $p.MainWindowHandle -eq [IntPtr]::Zero) { return $null }
	return $p
}
function Get-Human {
	$w = ("$(Invoke-Rcon admin.listPlayers all)") -split ' '
	$fields = [int]$w[1]; $count = [int]$w[2 + $fields]
	for ($i = 0; $i -lt $count; $i++) {
		$name = $w[3 + $fields + $i * $fields]
		if ($name -notlike 'BOT_*' -and $name -ne 'VR_Stand') { return $name }
	}
	return $null
}
function Test-Alive([string]$Name) { "$(Invoke-Rcon bfvr.sync ammo $Name)" -notmatch 'no gun in hand' }

# The client window in front. Windows refuses SetForegroundWindow from a process that didn't get the last input: with the Claude app in
# front both tries failed (2026-12-14). An Alt pressed and let go by this process counts as that input, so the third try is allowed.
function Set-ClientFront([IntPtr]$h) {
	[void][Bench]::SetForegroundWindow($h); Start-Sleep -Milliseconds 400
	if ([Bench]::GetForegroundWindow() -ne $h) { [Bench]::SwitchToThisWindow($h, $true); Start-Sleep -Milliseconds 600 }
	if ([Bench]::GetForegroundWindow() -ne $h) {
		[Bench]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero); [Bench]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)
		[void][Bench]::SetForegroundWindow($h); Start-Sleep -Milliseconds 600
	}
	if ([Bench]::GetForegroundWindow() -ne $h) { throw 'Could not bring the client to the front.' }
}

# A click at a point given as fractions of the client window (its own pixels: the square window the VR mod makes).
function Invoke-Click([double]$FX, [double]$FY, [switch]$Chained) {
	$client = Get-Client
	if (-not $client) { throw 'No VU client window.' }
	$h = $client.MainWindowHandle
	$r = New-Object Bench+RECT; [void][Bench]::GetWindowRect($h, [ref]$r)
	Set-ClientFront $h
	$sx = $r.L + [int]($FX * ($r.R - $r.L)); $sy = $r.T + [int]($FY * ($r.B - $r.T))
	[void][Bench]::SetCursorPos($sx, $sy); Start-Sleep -Milliseconds 150
	[Bench]::mouse_event(0x2, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 80; [Bench]::mouse_event(0x4, 0, 0, 0, [UIntPtr]::Zero)
}

# The fire or aim button held in the client window's middle (a gadget with an aim action of its own: C4, #97).
function Invoke-Press([string]$Button, [int]$Ms) {
	$down, $up = switch ($Button) { 'fire' { 0x2, 0x4 } 'aim' { 0x8, 0x10 } default { throw "Not a button: '$Button' (fire, aim)" } }
	$client = Get-Client
	if (-not $client) { throw 'No VU client window.' }
	Set-ClientFront $client.MainWindowHandle
	[Bench]::mouse_event($down, 0, 0, 0, [UIntPtr]::Zero)
	try { Start-Sleep -Milliseconds $Ms } finally { [Bench]::mouse_event($up, 0, 0, 0, [UIntPtr]::Zero) }
}

# The mouse wheel at a point (fractions of the client window): notches up (+) or down (-), for the menus' lists.
function Invoke-Wheel([double]$FX, [double]$FY, [int]$Notches) {
	$client = Get-Client
	if (-not $client) { throw 'No VU client window.' }
	$h = $client.MainWindowHandle
	$r = New-Object Bench+RECT; [void][Bench]::GetWindowRect($h, [ref]$r)
	[void][Bench]::SetForegroundWindow($h); Start-Sleep -Milliseconds 300
	if ([Bench]::GetForegroundWindow() -ne $h) { throw 'Could not bring the client to the front.' }
	[void][Bench]::SetCursorPos($r.L + [int]($FX * ($r.R - $r.L)), $r.T + [int]($FY * ($r.B - $r.T))); Start-Sleep -Milliseconds 150
	$step = if ($Notches -lt 0) { -120 } else { 120 }
	for ($i = 0; $i -lt [math]::Abs($Notches); $i++) {
		[Bench]::mouse_event(0x800, 0, 0, [BitConverter]::ToUInt32([BitConverter]::GetBytes([int32]$step), 0), [UIntPtr]::Zero); Start-Sleep -Milliseconds 120
	}
}

# One of the game's keys pressed in the client window (issue #44: the sidearm, the gadgets, from the monitor): down 400 ms, up, by its scan
# code alone (KEYEVENTF_SCANCODE: the key code is ignored), as the game reads its keyboard. Only the keys the bench needs, BF3's defaults: the
# slots 1-9, E use, F knife, G grenade, Q spot, R reload, T the gun's light, Tab the scoreboard, Space jump; F8 the mod's stereo and theater. Nothing that leaves the game (Escape, Alt, the
# Windows key) and no letter that opens the chat (J, K) or types elsewhere.
function Invoke-Key([string]$Key) {
	$vk = switch -regex ($Key) {
		'^[1-9]$' { [int][char]$Key }
		'^(?i)[efgqrt]$' { [int][char]$Key.ToUpperInvariant() }
		'^(?i)tab$' { 0x09 }
		'^(?i)space$' { 0x20 }
		'^(?i)f8$' { 0x77 }  # (the mod's own: stereo and theater, read from the game's window in front; the HUD's test, #89)
		default { throw "Not a key the bench presses: '$Key' (1-9, E, F, G, Q, R, T, Tab, Space, F8)" }
	}
	$client = Get-Client
	if (-not $client) { throw 'No VU client window.' }
	$h = $client.MainWindowHandle
	Set-ClientFront $h
	$scan = [byte]([Bench]::MapVirtualKey([uint32]$vk, 0))
	[Bench]::keybd_event([byte]$vk, $scan, 0x8, [UIntPtr]::Zero); Start-Sleep -Milliseconds 400  # (80 ms was under a frame at the bench's 7 fps: 2 never drew the pistol, 2026-12-06)
	[Bench]::keybd_event([byte]$vk, $scan, 0xA, [UIntPtr]::Zero)
}

# Where a button is, as fractions of the client window, by the window's shape: the square window the mod made before the 16:9
# menus (2026-12-01), or a wide one (the menus drawn 16:9, issue #12; measured on 1296x759 by bf3-vr tools\vu-lab.ps1).
function Get-Spot([string]$What) {
	$client = Get-Client
	if (-not $client) { throw 'No VU client window.' }
	$r = New-Object Bench+RECT; [void][Bench]::GetWindowRect($client.MainWindowHandle, [ref]$r)
	$aspect = ($r.R - $r.L) / [math]::Max(1, $r.B - $r.T)
	$square = @{ soldier = @((100 / 1080), (540 / 1080)); deploy = @((752 / 1080), (670 / 1080)) }
	# (the soldier card from vu-lab's 1296x759; DEPLOY on the mod's own 16:9 deploy screen: 1336,771 of 1920x1080 until 2026-12-06, then
	# measured again 2026-12-14 at 1271,730, when 1336,771 fell just under the button and four clicks deployed nothing)
	$wide = @{ soldier = @((338 / 1296), (390 / 759)); deploy = @((1271 / 1920), (730 / 1080)) }
	if ([math]::Abs($aspect - 1) -lt 0.08) { return $square[$What] }
	if ([math]::Abs($aspect - 16 / 9) -lt 0.12) { return $wide[$What] }
	throw "The client window is $($r.R - $r.L)x$($r.B - $r.T): neither square nor 16:9, no measured spot for '$What'."
}

# Deploy as the mod's square window shows the deploy screen (DEPLOY at 752,670 of 1080; 2026-12-01). Tries until the soldier lives.
function Invoke-Deploy([string]$Name) {
	for ($try = 0; $try -lt 4 -and -not (Test-Alive $Name); $try++) {
		$at = Get-Spot 'deploy'; Invoke-Click $at[0] $at[1] -Chained:($try -gt 0)
		Start-Sleep 8
	}
	if (Test-Alive $Name) { "deployed: $(Invoke-Rcon bfvr.sync ammo $Name)" } else { throw 'Not deployed after 4 clicks.' }
}

# A live file beside the DLL: each line given replaces the line with the same first word; '-word' takes it out.
function Set-Lines([string]$File, [string[]]$Lines) {
	$path = Join-Path $Install $File
	$have = @(if (Test-Path $path) { Get-Content $path | Where-Object { $_.Trim() } })
	foreach ($line in $Lines) {
		$word = ($line.Trim() -split '\s+')[0]
		$drop = $word.StartsWith('-')
		$key = $word.TrimStart('-')
		$have = @($have | Where-Object { (($_.Trim() -split '\s+')[0]) -ne $key })
		if (-not $drop) { $have += $line.Trim() }
	}
	[IO.File]::WriteAllText($path, (($have -join "`r`n") + "`r`n"), (New-Object Text.UTF8Encoding($false)))
	"$File now:"; $have | ForEach-Object { "  $_" }
}

function Get-LogTail([string]$Pattern = '.', [int]$Count = 30) {
	Get-Content $log -Tail 4000 | Where-Object { $_ -notmatch 'Graphics card timing|Frame timing|Pace: |Game''s own Present' -and $_ -match $Pattern } | Select-Object -Last $Count
}

switch ($Action) {
	'install' {
		New-Item -ItemType Directory -Force $Install | Out-Null
		if (Get-Client) { throw 'Close the client first (tools\together-bench.ps1 stop): its DLL is in use.' }
		foreach ($f in 'bf3vr.dll', 'injector.exe', 'gamesounds.exe') { Copy-Item (Join-Path $root "build\$f") $Install -Force }
		# (and the guns' shape maker: without it no gun's shape is made in this install, guns\<gun>.bin, which magfit's base grip and the gun's touch need: #117)
		if (Test-Path (Join-Path $root 'build\gunshape.exe')) { Copy-Item (Join-Path $root 'build\gunshape.exe') $Install -Force }
		if ($Sim) {
			foreach ($f in 'simxr.dll', 'simxr.json') { Copy-Item (Join-Path $root "build\$f") $Install -Force }
			# (the settings the owner plays with; the live files stay out: their stand-in hands would take the simulated ones' place)
			$from = Join-Path $env:LOCALAPPDATA 'bf3vr-together'
			foreach ($f in 'bf3vr.ini', 'gamesettings.txt') { if (Test-Path (Join-Path $from $f)) { Copy-Item (Join-Path $from $f) $Install -Force } }
			Remove-Item (Join-Path $Install 'netdelay.txt') -ErrorAction SilentlyContinue
			foreach ($f in 'weapon.txt', 'simxr.txt') { [IO.File]::WriteAllText((Join-Path $Install $f), '') }
		}
		"installed into $Install"
		if (-not (Test-Path (Join-Path $Install 'bf3vr.ini'))) { 'No bf3vr.ini there yet: run together\join.ps1 -IniOnly from that folder once.' }
	}
	'start' {
		$up = try { "$(Invoke-Rcon bfvr.sync stats)" } catch { '' }
		if ($up -notmatch 'seen=') {
			& $vs start | Out-Null
			$deadline = (Get-Date).AddSeconds(180)
			while ((Get-Date) -lt $deadline -and $up -notmatch 'seen=') { Start-Sleep 4; $up = try { "$(Invoke-Rcon bfvr.sync stats)" } catch { '' } }
			if ($up -notmatch 'seen=') { throw 'The server did not answer within 3 minutes.' }
		}
		# (its RCON answers half a minute before players may join: the client then said "The server you tried connecting to is no longer available"
		# and stood in the menu till pick's deadline, 2026-12-24)
		$deadline = (Get-Date).AddSeconds(90)
		while ((Get-Date) -lt $deadline -and "$(try { Invoke-Rcon serverInfo } catch { '' })" -notmatch 'AcceptingPlayers') { Start-Sleep 2 }
		foreach ($c in 'funbots.config.BotsAttackPlayers false', 'funbots.config.ShootBackIfHit false', 'vars.idleTimeout 0') { $words = $c -split ' '; $null = Invoke-Rcon @words }
		# (the injector of the other install would put its own build into the client first)
		Get-Process injector -ErrorAction SilentlyContinue | Where-Object { $_.Path -and (Split-Path (Split-Path $_.Path -Parent) -Leaf) -in 'bf3vr-together', 'simbench' -and (Split-Path $_.Path) -ne (Resolve-Path $Install).Path } | Stop-Process -Force
		if ($Sim) {
			[IO.File]::WriteAllText((Join-Path $Install 'simxr.txt'), '')
			$env:XR_RUNTIME_JSON = Join-Path $Install 'simxr.json'  # (this process's alone: the client inherits it)
		}
		try { & $vs join -Mod $Install -RestartClient | Out-Null } finally { if ($Sim) { Remove-Item Env:\XR_RUNTIME_JSON } }
		$deadline = (Get-Date).AddSeconds(120)
		while ((Get-Date) -lt $deadline -and -not (Get-Client)) { Start-Sleep 2 }
		Start-Sleep 12
		& $PSCommandPath pick -Install $Install -Sim:$Sim
	}
	'pick' {
		# The soldier card and DEPLOY.
		$name = Get-Human
		if ($name -and (Test-Alive $name)) { "already alive: $name"; break }
		if (-not $name) { $at = Get-Spot 'soldier'; Invoke-Click $at[0] $at[1] }  # the first soldier card
		$deadline = (Get-Date).AddSeconds(150)
		$name = $null
		# (clicked again every 40 s: on 2026-12-23 the first click came before the cards took any, and the client stood there till the deadline)
		$again = (Get-Date).AddSeconds(40)
		while ((Get-Date) -lt $deadline -and -not $name) {
			Start-Sleep 5; $name = Get-Human
			if (-not $name -and (Get-Date) -gt $again) { $at = Get-Spot 'soldier'; Invoke-Click $at[0] $at[1]; $again = (Get-Date).AddSeconds(40) }
		}
		if (-not $name) { throw 'The client did not join within 150 s.' }
		"joined as $name"
		Start-Sleep 25
		Invoke-Deploy $name
	}
	'deploy' { $name = Get-Human; if (-not $name) { throw 'No human on the server.' }; Invoke-Deploy $name }
	'click' {
		# click <fx> <fy> [<fx> <fy> ...]: fractions of the client window, 1.2 s apart (a menu's next page has time to come up)
		if ($Rest.Count -lt 2 -or $Rest.Count % 2) { throw 'Usage: together-bench.ps1 click <fx> <fy> [<fx> <fy> ...] (fractions of the client window)' }
		for ($i = 0; $i -lt $Rest.Count; $i += 2) {
			$fx = [double]::Parse($Rest[$i], [Globalization.CultureInfo]::InvariantCulture); $fy = [double]::Parse($Rest[$i + 1], [Globalization.CultureInfo]::InvariantCulture)
			if ($fx -lt 0 -or $fx -gt 1 -or $fy -lt 0 -or $fy -gt 1) { throw "Not a fraction of the window: $fx $fy" }
			Invoke-Click $fx $fy
			"clicked $fx $fy"
			if ($i + 2 -lt $Rest.Count) { Start-Sleep -Milliseconds 1200 }
		}
	}
	'press' {
		$ms = if ($Rest.Count -ge 2) { [int]$Rest[1] } else { 400 }
		if (-not $Rest -or $ms -lt 1 -or $ms -gt 10000) { throw 'Usage: together-bench.ps1 press fire|aim [ms] (1 to 10000)' }
		Invoke-Press $Rest[0] $ms
		"pressed $($Rest[0]) $ms ms"
	}
	'key' {
		# key <key> [<key> ...]: the game's keys, 1.5 s apart (a weapon switch's animation has time to play)
		if (-not $Rest) { throw 'Usage: together-bench.ps1 key <key> [<key> ...] (1-9, E, F, G, Q, R, T, Tab, Space)' }
		for ($i = 0; $i -lt $Rest.Count; $i++) {
			Invoke-Key $Rest[$i]
			"pressed $($Rest[$i])"
			if ($i + 1 -lt $Rest.Count) { Start-Sleep -Milliseconds 1500 }
		}
	}
	'wheel' {
		# wheel <fx> <fy> <notches>: the mouse wheel over a menu's list, + up, - down
		if ($Rest.Count -ne 3) { throw 'Usage: together-bench.ps1 wheel <fx> <fy> <notches>' }
		$c = [Globalization.CultureInfo]::InvariantCulture
		Invoke-Wheel ([double]::Parse($Rest[0], $c)) ([double]::Parse($Rest[1], $c)) ([int]$Rest[2])
		"wheel $($Rest[2]) at $($Rest[0]) $($Rest[1])"
	}
	'set' { Set-Lines 'weapon.txt' $Rest; Start-Sleep 2; Get-LogTail '.' 6 }
	'depth' { Set-Lines 'depth3d.txt' $Rest; Start-Sleep 2; Get-LogTail 'Depth 3D' 3 }
	'lines' { foreach ($f in 'weapon.txt', 'depth3d.txt') { "${f}:"; $p = Join-Path $Install $f; if (Test-Path $p) { Get-Content $p | ForEach-Object { "  $_" } } } }
	'shot' {
		if (-not $Rest) { throw 'Usage: together-bench.ps1 shot <file.png>' }
		$client = Get-Client; if (-not $client) { throw 'No VU client window.' }
		$r = New-Object Bench+RECT; [void][Bench]::GetWindowRect($client.MainWindowHandle, [ref]$r)
		$bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
		$g = [System.Drawing.Graphics]::FromImage($bmp); $hdc = $g.GetHdc()
		[void][Bench]::PrintWindow($client.MainWindowHandle, $hdc, 2); $g.ReleaseHdc($hdc); $g.Dispose()
		$bmp.Save($Rest[0], [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
		"saved $($Rest[0])"
	}
	'burst' {
		$n = if ($Rest.Count -ge 1) { [int]$Rest[0] } else { 8 }
		$every = if ($Rest.Count -ge 2) { [int]$Rest[1] } else { 1 }
		Get-ChildItem $Install -Filter 'eye_burst_*.bmp' -ErrorAction SilentlyContinue | Remove-Item -Force
		Set-Lines 'weapon.txt' @("burstnow $n $every") | Out-Null
		$deadline = (Get-Date).AddSeconds(30)
		while ((Get-Date) -lt $deadline -and @(Get-ChildItem $Install -Filter 'eye_burst_*.bmp' -ErrorAction SilentlyContinue).Count -lt $n) { Start-Sleep 1 }
		Start-Sleep 1
		Set-Lines 'weapon.txt' @('-burstnow') | Out-Null
		Get-ChildItem $Install -Filter 'eye_burst_*.bmp' | Sort-Object { [int]($_.BaseName -replace '\D', '') } | ForEach-Object { $_.FullName }
	}
	'poses' {
		# The pose bridge's recording (src/poserec.h; #66, #25): save the last minute of the headset's poses beside the DLL, play poserec.txt
		# back as this player's pose (the fake pose turned off, so the client Lua asks the bridge again), or stop.
		$what = if ($Rest) { $Rest[0] } else { 'save' }
		$path = @{ save = 'record/save'; play = 'replay/start'; stop = 'replay/stop' }[$what]
		if (-not $path) { throw "poses save | play | stop, not '$what'" }
		if ($what -eq 'play') { $null = Invoke-Rcon bfvr.sync fake off }
		"$((Invoke-WebRequest -UseBasicParsing "http://127.0.0.1:47290/$path" -TimeoutSec 5).Content)"
	}
	'stand' {
		$name = Get-Human
		if ($Rest -and $Rest[0] -eq 'off') {
			$null = Invoke-Rcon bfvr.sync mirror off; $null = Invoke-Rcon bfvr.sync fake off; "$(Invoke-Rcon bfvr.sync stand off)"
		} else {
			"$(Invoke-Rcon bfvr.sync stand on 2.5 0.7)"; "$(Invoke-Rcon bfvr.sync mirror $name)"
			# (no pose from a headset: the client makes one up, so there's something to mirror)
			if ("$(Invoke-Rcon bfvr.sync report)" -match 'bridge ok=\d+ failed=[1-9]') { "$(Invoke-Rcon bfvr.sync fake reach)" }
		}
	}
	'sim' {
		# A script played in the simulated headset: written whole under another name, then moved into place (the runtime reads it as it changes), and
		# waited for in its log.
		if (-not $Rest) { throw "Usage: together-bench.ps1 sim <file.txt> | '<line>' ..." }
		$lines = if ($Rest.Count -eq 1 -and (Test-Path -LiteralPath $Rest[0] -PathType Leaf)) { [IO.File]::ReadAllLines((Resolve-Path -LiteralPath $Rest[0]).Path) } else { $Rest }
		$simLog = Join-Path $Install 'simxr.log'
		if (-not (Get-Client) -or -not (Test-Path $simLog)) { throw 'No client in the simulated headset (together-bench.ps1 start -Sim).' }
		function Read-Shared([string]$Path) {
			$f = [IO.File]::Open($Path, 'Open', 'Read', 'ReadWrite'); $r = New-Object IO.StreamReader($f)
			try { , @($r.ReadToEnd() -split "`r?`n" | Where-Object { $_ }) } finally { $r.Dispose() }
		}
		$before = (Read-Shared $simLog).Count
		$part = Join-Path $Install 'simxr.part'
		[IO.File]::WriteAllText($part, ($lines -join "`n") + "`n")
		Move-Item -LiteralPath $part -Destination (Join-Path $Install 'simxr.txt') -Force
		$deadline = (Get-Date).AddSeconds(120)
		do { Start-Sleep -Milliseconds 100; $new = @((Read-Shared $simLog) | Select-Object -Skip $before) } while (-not ($new -match 'script done|NOT UNDERSTOOD') -and (Get-Date) -lt $deadline)
		$new | Where-Object { $_ -notmatch '\] second: ' }
		if ($new -match 'NOT UNDERSTOOD') { throw 'The script was not understood (the line above).' }
		if (-not ($new -match 'script done')) { throw 'The script did not end within 120 s.' }
	}
	'delay' {
		# The client's packets held back on their way to the server (tools\simxr\netdelay.inl, #154): as if it were that many ms further away.
		if (-not $Sim -or $Rest.Count -ne 1 -or $Rest[0] -notmatch '^\d+$') { throw 'Usage: together-bench.ps1 delay <milliseconds, 0 for none> -Sim' }
		[IO.File]::WriteAllText((Join-Path $Install 'netdelay.txt'), $Rest[0]); "Each packet waits $($Rest[0]) ms from now on, until delay 0 or install."
	}
	'rcon' { Invoke-Rcon @Rest }
	'log' {
		$pattern = if ($Rest.Count -ge 1) { $Rest[0] } else { '.' }
		$n = if ($Rest.Count -ge 2) { [int]$Rest[1] } else { 30 }
		Get-LogTail $pattern $n
	}
	'status' {
		"client: $(if (Get-Client) { 'running' } else { 'none' }); SteamVR: $(if (Get-Process vrserver -ErrorAction SilentlyContinue) { 'running' } else { 'off' }); owner idle $([math]::Round([Bench]::IdleMs() / 1000)) s"
		try {
			$name = Get-Human
			"player: $name"
			if ($name) { "$(Invoke-Rcon bfvr.sync ammo $name)"; "$(Invoke-Rcon bfvr.sync stand status)" }
			"$(Invoke-Rcon bfvr.sync stats)"
		} catch { "server: $($_.Exception.Message)" }
		if (Test-Path $log) { Get-LogTail 'LAUNCH|Mode -> |Hands: draws|FOV: source|Camera probe' 5 }
	}
	'stop' {
		$client = Get-Client
		if ($client) { [void]$client.CloseMainWindow(); if (-not $client.WaitForExit(20000)) { Stop-Process -Id $client.Id -Force } }
		Get-Process injector -ErrorAction SilentlyContinue | Stop-Process -Force
		'client closed'
	}
}
