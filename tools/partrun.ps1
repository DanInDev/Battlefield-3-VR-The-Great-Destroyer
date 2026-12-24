# The attachment run (#78, #96): every multiplayer gun given to the bench soldier bare, then with each grip, bipod, barrel part, light and laser it has,
# and what becomes of each part's draws in the hand, read from bf3vr.log's "Gun parts:" lines (weapon.txt "gunpartlog <n>", said again at each new n).
# "NOTHING SAID" no draw of the gun was logged at all: nothing is
# known (no gun in hand, or an older build). Needs the sim bench (tools\together-bench.ps1 start -Sim, deploy -Sim), the soldier alive. The gun is held by the sim's right hand.
#
#   tools\partrun.ps1 [-Player Morsien] [-Only M16A4,M249] [-Wait 3] [-Out file.md]
#
# A line per attachment: "rides" the new draws that move with the gun, "FLOATS" those left where the game holds them, "no new draw" a part that changes
# nothing the player sees in first person (or whose draw is another part's), "BODY" the gun's own body no longer the known one (its row lost).
param([string]$Player = 'Morsien', [string[]]$Only = @(), [int]$Wait = 3, [string]$Out = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$log = Join-Path $root 'build\simbench\bf3vr.log'
$weapon = Join-Path $root 'build\simbench\weapon.txt'
$server = Join-Path $root 'server\vu-server.ps1'
$bench = Join-Path $PSScriptRoot 'together-bench.ps1'
# (weaponrun.ps1's list of guns: one list for both runs)
$text = Get-Content (Join-Path $PSScriptRoot 'weaponrun.ps1') -Raw
$guns = Invoke-Expression ([regex]::Match($text, '(?s)\$guns = (@\(.*?\r?\n\))').Groups[1].Value)
$Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
if ($Only.Count) { $guns = @($guns | Where-Object { $Only -contains $_[0] }) }
# The parts, by the names the game gives them (the first found of each is used).
$parts = [ordered]@{
    'foregrip' = @('Foregrip'); 'bipod' = @('Bipod'); 'heavy barrel' = @('HeavyBarrel', 'Heavy_Barrel')
    'suppressor' = @('Silencer', 'Sound_Suppressor', 'SoundSuppressor', 'Suppressor'); 'flash suppressor' = @('FlashSuppressor', 'Flash_Suppressor')
    'light' = @('Flashlight', 'Flash_Light'); 'laser' = @('TargetPointer', 'Target_Pointer', 'Laser'); 'extended magazine' = @('ExtendedMag', 'Extended_Mag', 'EMag')
    'straight pull' = @('StraightPull', 'Straight_Pull')
}
# Two guns whose parts go by a shorter name than the gun's own.
$partName = @{ 'Weapons/RPK/U_RPK-74M' = 'Weapons/RPK/U_RPK'; 'Weapons/XP1_QBU-88/U_QBU-88_Sniper' = 'Weapons/XP1_QBU-88/U_QBU-88' }
function Invoke-Rcon([string[]]$words) { "$(& powershell -NoProfile -File $server rcon @words 2>&1 | Where-Object { "$_".Trim() } | Select-Object -Last 1)" }
$script:run = Get-Random -Minimum 1000 -Maximum 900000
# Gives the gun with these parts, waits, then has every part said again: @{ rides; floats; body; said }.
# The gun into the right hand: off the sling, or kept if it's there (tools/scenarios/holsters.txt). One left on the sling is drawn where the game
# holds it, which reads as every part floating.
function Take-Gun {
    & powershell -NoProfile -Command "& '$bench' key 1 -Sim; Start-Sleep 2; & '$bench' sim '0 head 0 0 0 0 0 0' '0 left -0.25 -0.45 -0.15 0 0 0' '0 right squeeze 0' '0.3 right 0.10 -0.50 -0.12 0 -20 0 over 0.5' '1.2 right squeeze 1 over 0.1' '1.6 right 0.20 -0.30 -0.40 0 0 0 over 0.5' -Sim" *> $null
    Start-Sleep -Seconds 3
}
function Get-Parts([string]$unlock, [string]$slot, [string[]]$with) {
    $got = Get-Once $unlock $slot $with
    if ($got.given -match 'now holds' -and $got.rides.Count -and -not $got.floats.Count) { return $got }
    # (Nobody alive, a round that ended, or the gun out of the hand: deployed again, the gun taken again, and once more.)
    if ($got.given -notmatch 'now holds') { & powershell -NoProfile -File $bench deploy -Sim *> $null; Start-Sleep -Seconds 5 }
    Take-Gun
    Get-Once $unlock $slot $with
}
function Get-Once([string]$unlock, [string]$slot, [string[]]$with) {
    $given = Invoke-Rcon (@('bfvr.sync', 'give', $Player, $unlock, $slot) + $with)
    Start-Sleep -Seconds $Wait
    $mark = (Get-Item $log).Length
    $script:run++
    $keep = @(Get-Content $weapon -ErrorAction SilentlyContinue | Where-Object { $_ -notmatch 'gunpartlog' })
    [IO.File]::WriteAllLines($weapon, [string[]]($keep + "gunpartlog $script:run"))
    Start-Sleep -Milliseconds 2500
    $fs = [IO.File]::Open($log, 'Open', 'Read', 'ReadWrite')
    try { $fs.Seek($mark, 'Begin') | Out-Null; $said = (New-Object IO.StreamReader($fs)).ReadToEnd() } finally { $fs.Close() }
    $rides = @([regex]::Matches($said, 'Gun parts: draw (\d+) (\d+) .*rides the gun') | ForEach-Object { $_.Groups[1].Value + '/' + $_.Groups[2].Value })
    $floats = @([regex]::Matches($said, 'Gun parts: draw (\d+) (\d+) .*where the game holds it') | ForEach-Object { $_.Groups[1].Value + '/' + $_.Groups[2].Value })
    $body = @([regex]::Matches($said, "held gun's body \((\d+) indices\)") | ForEach-Object { $_.Groups[1].Value } | Select-Object -Unique) -join ','
    @{ rides = $rides; floats = $floats; body = $body; given = $given }
}
$md = @('| Gun | Part | In the hand | New draws |', '|---|---|---|---|')
$counts = @{}
Take-Gun
foreach ($g in $guns) {
    $name, $unlock, $slot = $g
    $stem = if ($partName[$unlock]) { $partName[$unlock] } else { $unlock }
    $all = @($parts.Values | ForEach-Object { $_ } | ForEach-Object { "$stem`_$_" })
    $has = Invoke-Rcon (@('bfvr.sync', 'unlocks') + $all)
    $bare = Get-Parts $unlock "$slot" @()
    Write-Output ("{0,-11} bare: body {1}, {2} parts ride{3}" -f $name, $bare.body, $bare.rides.Count, $(if ($bare.floats.Count) { ", FLOAT " + ($bare.floats -join ' ') }))
    if ($bare.given -notmatch 'now holds') { Write-Output "    $($bare.given.Substring(0, [Math]::Min(160, $bare.given.Length)))"; continue }
    foreach ($p in $parts.Keys) {
        $u = $parts[$p] | ForEach-Object { "$stem`_$_" } | Where-Object { $has -match ('\+' + [regex]::Escape($_) + '(\s|$)') } | Select-Object -First 1
        if (-not $u) { continue }
        $w = Get-Parts $unlock "$slot" @($u)
        $new = @($w.rides | Where-Object { $bare.rides -notcontains $_ })
        $float = @($w.floats)
        $gone = @($bare.rides | Where-Object { $w.rides -notcontains $_ })
        $how = if ($w.given -notmatch 'now holds') { 'NOT GIVEN' } elseif ($float.Count) { 'FLOATS ' + ($float -join ' ') } elseif ($bare.body -and $w.body -and $w.body -ne $bare.body) { "BODY $($w.body)" } elseif (-not $w.rides.Count) { 'NOTHING SAID' } elseif ($new.Count) { 'rides' } else { 'no new draw' }
        $counts[($how -split ' [0-9]')[0]]++
        Write-Output ("    {0,-18} {1}  {2}{3}" -f $p, $how, ($new -join ' '), $(if ($gone.Count) { "  gone: " + ($gone -join ' ') }))
        $md += "| $name | $p | $how | $($new -join ' ') |"
    }
}
$keep = @(Get-Content $weapon | Where-Object { $_ -notmatch 'gunpartlog' }); [IO.File]::WriteAllLines($weapon, [string[]]$keep)
if ($Out) { [IO.File]::WriteAllLines($Out, [string[]]$md) }
Write-Output (($counts.Keys | Sort-Object | ForEach-Object { "$_ $($counts[$_])" }) -join ', ')
