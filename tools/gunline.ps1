# gunline.ps1: does every gun shoot where it points (#167)? Each is given to the simulated soldier, held in both hands, and fired; how far its rounds leave
# from one line, as the player's own client flies them (the hits are the client's) and as the server does. Needs the sim bench
# (tools\together-bench.ps1 start -Sim), the soldier alive on open ground, the game's window in front. The guns: weaponrun.ps1's list.
#
#   tools\gunline.ps1 [-Only M16A4,'Mk11 Mod 0'] [-Skip 0] [-Count 99] [-Recoil 0] [-Player name]
#
# -Bring 8: a bot stood that many metres ahead first, and what the rounds did to it. -Slow: three pulls two seconds apart (a turn bolt).
# -Recoil: the mod's drawn kick while it runs (0: only what the game adds is left to see). One line a gun: rounds, how far the holes are from the string's
# first, in degrees, up and to the side, client then server (the holes: a round's own direction never shows its scatter). A shotgun's pellets are its pattern.
param([string]$Player = '', [string[]]$Only = @(), [int]$Skip = 0, [int]$Count = 99, [string]$Recoil = '0', [double]$Bring = 0, [switch]$Slow, [string]$Spot = '-160.09 64.484 -496.69')
$b = Join-Path $PSScriptRoot 'together-bench.ps1'
$text = Get-Content (Join-Path $PSScriptRoot 'weaponrun.ps1') -Raw
$guns = [regex]::Matches($text, "@\('([^']+)', '(Weapons/[^']+)', (\d)\)") | ForEach-Object { , @($_.Groups[1].Value, $_.Groups[2].Value, $_.Groups[3].Value) }
$Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
if ($Only.Count) { $guns = @($guns | Where-Object { $Only -contains $_[0] }) } else { $guns = @($guns | Where-Object { $_[2] -eq '0' } | Select-Object -Skip $Skip -First $Count) }
if (-not $Player) { $Player = [regex]::Match("$(& $b status -Sim)", 'player: (\S+)').Groups[1].Value }
function Spread([string]$t, [string]$pattern) {
	$m = [regex]::Matches($t, $pattern)
	if (-not $m.Count) { return 'no rounds' }
	# (a client isn't told whose a round is: one more than 45 degrees from the string's middle one is a bot's that came close by, counted apart)
	$mid = @($m | ForEach-Object { [double]$_.Groups[1].Value } | Sort-Object)[[int][math]::Floor($m.Count / 2)]
	$own = @($m | Where-Object { [math]::Abs(([double]$_.Groups[1].Value - $mid + 540) % 360 - 180) -le 45 }); $other = $m.Count - $own.Count; $m = $own
	$r0 = [double]$m[0].Groups[1].Value; $u0 = [double]$m[0].Groups[2].Value; [double]$side = 0; [double]$up = 0
	foreach ($x in $m) {
		$d = [double]$x.Groups[1].Value - $r0; if ($d -gt 180) { $d -= 360 }; if ($d -lt -180) { $d += 360 }
		$side = [math]::Max([double]$side, [math]::Abs($d)); $up = [math]::Max([double]$up, [math]::Abs([double]$x.Groups[2].Value - $u0))
	}
	$cr = ($m | ForEach-Object { [double]$_.Groups[1].Value } | Measure-Object -Average).Average; $cu = ($m | ForEach-Object { [double]$_.Groups[2].Value } | Measure-Object -Average).Average
	'{0} rounds, up {1:n2} side {2:n2}, middle {3:n1}/{4:n1}' -f $m.Count, $up, $side, $cr, $cu; if ($other) { "($other other)" }
}
$null = & $b rcon bfvr.sync recoil $Recoil
foreach ($g in $guns) {
	$gave = "$(& $b rcon bfvr.sync give $Player $g[1] $g[2])"
	if ($gave -match 'living player') { # (killed by a bot: a new life, back on the spot)
		$null = & $b deploy -Sim; $at = $Spot -split ' '; $null = & $b rcon bfvr.grenade put $Player @at
		$gave = "$(& $b rcon bfvr.sync give $Player $g[1] $g[2])"
	}
	$null = & $b sim -Sim '0 head 0 0 0 0 0 0' '0 right trigger 0' '0 left squeeze 0' '0 right squeeze 0' '0 left -0.30 -0.45 -0.25 0 0 0' '0 right 0.10 -0.50 -0.12 0 -20 0 over 0.1' '0.7 right squeeze 1 over 0.05' '0.9 right 0.085 -0.20 -0.05 0 0 0 over 0.2' '1.2 left 0.093 -0.18 -0.43 0 0 0 over 0.2' '1.5 left squeeze 1' '1.8 say ready'
	Start-Sleep -Milliseconds 1800
	$null = & $b rcon bfvr.sync shots on
	# (a bot's helmet is just under eye level: aimed some 5 degrees lower, at its chest)
	if ($Bring) { $null = & $b sim -Sim '0 left 0.093 -0.213 -0.43 over 0.2'; Start-Sleep -Milliseconds 500; $null = & $b rcon bfvr.sync bring $Bring }
	if ($Slow) {
		$null = & $b sim -Sim '0.1 right trigger 1' '0.2 right trigger 0' '2.3 right trigger 1' '2.4 right trigger 0' '4.5 right trigger 1' '4.6 right trigger 0' '4.7 say shot'
		Start-Sleep -Milliseconds 5000
	}
	else {
	$null = & $b sim -Sim '0.1 right trigger 1' '0.5 right trigger 0' '0.75 right trigger 1' '0.85 right trigger 0' '1.1 right trigger 1' '1.2 right trigger 0' '1.3 say shot'
	Start-Sleep -Milliseconds 1700
	}
	$t = "$(& $b rcon bfvr.sync shots)"
	if ($t -match '^OK 0 hits for 0 damage; 0 shots' -and (Get-Content (Join-Path (Split-Path $PSScriptRoot) 'build\simbench\bf3vr.log') -Tail 4000 | Select-String "window is not in front|window is in front again|window back in front" | Select-Object -Last 1) -match 'not in front') {
		"STOPPED at $($g[0]): another window is in front of the game, no trigger is sent"; break
	}
	$cut = $t.IndexOf('client: ')
	$server = if ($cut -ge 0) { $t.Substring(0, $cut) } else { $t }; $client = if ($cut -ge 0) { $t.Substring($cut) } else { '' }
	'{0,-12} client {1,-54} server {2}{3}{4}' -f $g[0], ("$(Spread $client '(-?[\d.]+)/(-?[\d.]+)')"), ("$(Spread $server 'hole (-?[\d.]+) right (-?[\d.]+) up')"), $(if ($gave -notmatch 'now holds') { "  ($gave)" }), $(if ($Bring) { '  ' + [regex]::Match($t, '\d+ hits for \d+ damage').Value })
}
$null = & $b rcon bfvr.sync recoil 1
