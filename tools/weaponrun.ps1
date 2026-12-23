# The weapon run (#96): every multiplayer gun given to the bench soldier in turn (bfvr.sync give), and what the mod made of it read back from
# bf3vr.log and the server: the body drawn in hand, the mod's row for it (recoil, hands, mechanics), the magazine. One line per gun, and a
# Markdown table for the class issues. Needs the bench started (tools\together-bench.ps1 start), the soldier alive, and weapon.txt's
# 'standin 1' and 'benchhands 1' (the hands' step, which logs the body and rows, runs only with them on the bench).
#
#   tools\weaponrun.ps1 [-Player Morsien] [-Only M16A4,M9] [-Wait 7] [-Out file.md] [-Fit <unlock>] [-FitSuffix _RX01]
#
# Attachments: -Fit '<unlock>' adds one unlock to every gun; -FitSuffix '_RX01' each gun's own (its unlock and the suffix: Weapons/M16A4/U_M16A4_RX01,
# the names 'bfvr.sync unlocks' finds: RX01, M145, IRNV, PKA, Rifle_Scope, Acog, EOTech, Kobra, PSO-1, PKS-07, Ballistic_Scope, Foregrip ...). A gun
# without it says so in its give. The Sight column: the mod's "Scope:" line for a held sight (its lens drawn, or why not), once a launch for each gun.
param(
    [string]$Player = 'Morsien',
    [string[]]$Only = @(),
    [int]$Wait = 7,
    [string]$Fit = '',
    [string]$FitSuffix = '',
    [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$log = Join-Path $env:LOCALAPPDATA 'bf3vr-together\bf3vr.log'
$server = Join-Path $root 'server\vu-server.ps1'

# (The recoil row is said once per gun a session: informative only, not part of 'drawn and known'.)
# Name, unlock path, slot (0 primary, 1 sidearm). Paths checked with 'bfvr.sync unlocks' on our server 2026-12-14; the M82A3 has no
# multiplayer unlock found (U_M82A3, U_M82, U_M82A3_MP all missing) and is left out.
$guns = @(
    @('M9', 'Weapons/M9/U_M9', 1), @('M1911', 'Weapons/M1911/U_M1911', 1), @('MP-443', 'Weapons/MP443/U_MP443', 1),
    @('Glock 18', 'Weapons/Glock18/U_Glock18', 1), @('.44 Magnum', 'Weapons/Taurus44/U_Taurus44', 1),
    @('UMP-45', 'Weapons/UMP45/U_UMP45', 0), @('MP7', 'Weapons/MP7/U_MP7', 0), @('P90', 'Weapons/P90/U_P90', 0),
    @('PP-2000', 'Weapons/PP2000/U_PP2000', 0), @('PDW-R', 'Weapons/MagpulPDR/U_MagpulPDR', 0), @('AS Val', 'Weapons/ASVal/U_ASVal', 0),
    @('AKS-74u', 'Weapons/AKS74u/U_AKS74u', 0), @('M4A1', 'Weapons/M4A1/U_M4A1', 0), @('SCAR-H', 'Weapons/SCAR-H/U_SCAR-H', 0),
    @('G36C', 'Weapons/G36C/U_G36C', 0), @('SG 553', 'Weapons/SG553LB/U_SG553LB', 0), @('ACR', 'Weapons/XP2_ACR/U_ACR', 0),
    @('M416', 'Weapons/M416/U_M416', 0), @('AK-74M', 'Weapons/AK74M/U_AK74M', 0), @('AN-94', 'Weapons/AN94/U_AN94', 0),
    @('AEK-971', 'Weapons/AEK971/U_AEK971', 0), @('KH2002', 'Weapons/KH2002/U_KH2002', 0), @('G3A3', 'Weapons/G3A3/U_G3A3', 0),
    @('F2000', 'Weapons/F2000/U_F2000', 0), @('M16A4', 'Weapons/M16A4/U_M16A4', 0), @('A-91', 'Weapons/A91/U_A91', 0),
    @('L85A2', 'Weapons/XP1_L85A2/U_L85A2', 0),
    @('RPK-74M', 'Weapons/RPK/U_RPK-74M', 0), @('M240B', 'Weapons/M240/U_M240', 0), @('M249', 'Weapons/M249/U_M249', 0),
    @('PKP', 'Weapons/Pecheneg/U_Pecheneg', 0), @('Type 88', 'Weapons/Type88/U_Type88', 0), @('M60E4', 'Weapons/M60/U_M60', 0),
    @('M27 IAR', 'Weapons/M27IAR/U_M27IAR', 0),
    @('870 MCS', 'Weapons/Remington870/U_870', 0), @('M1014', 'Weapons/M1014/U_M1014', 0), @('Saiga 12K', 'Weapons/Saiga20k/U_Saiga_20k', 0),
    @('USAS-12', 'Weapons/USAS-12/U_USAS-12', 0), @('DAO-12', 'Weapons/DAO-12/U_DAO-12', 0),
    @('Mk11 Mod 0', 'Weapons/MK11/U_MK11', 0), @('M39 EMR', 'Weapons/M39EBR/U_M39EBR', 0), @('SVD', 'Weapons/SVD/U_SVD', 0),
    @('M40A5', 'Weapons/M40A5/U_M40A5', 0), @('M98B', 'Weapons/Model98B/U_M98B', 0), @('SV-98', 'Weapons/SV98/U_SV98', 0),
    # The expansions' guns and four more the mod had no row for till 2026-12-23 (all found loaded on our server that day).
    @('FAMAS', 'Weapons/XP1_FAMAS/U_FAMAS', 0), @('G53', 'Weapons/XP1_HK53/U_HK53', 0), @('L96', 'Weapons/XP1_L96/U_L96', 0),
    @('MG36', 'Weapons/XP1_MG36/U_MG36', 0), @('PP-19', 'Weapons/XP1_PP-19/U_PP-19', 0), @('QBB-95', 'Weapons/XP1_QBB-95/U_QBB-95', 0),
    @('QBU-88', 'Weapons/XP1_QBU-88/U_QBU-88_Sniper', 0), @('QBZ-95B', 'Weapons/XP1_QBZ-95B/U_QBZ-95B', 0),
    @('MK3A1', 'Weapons/XP1_Jackhammer/U_Jackhammer', 0), @('M417', 'Weapons/XP2_HK417/U_HK417', 0), @('JNG-90', 'Weapons/XP2_JNG90/U_JNG90', 0),
    @('L86A2', 'Weapons/XP2_L86/U_L86', 0), @('LSAT', 'Weapons/XP2_LSAT/U_LSAT', 0), @('M5K', 'Weapons/XP2_MP5K/U_MP5K', 0),
    @('MTAR-21', 'Weapons/XP2_MTAR/U_MTAR', 0), @('SPAS-12', 'Weapons/XP2_SPAS12/U_SPAS12', 0), @('AUG A3', 'Weapons/XP2_SteyrAug/U_SteyrAug', 0),
    @('SCAR-L', 'Weapons/XP2_SCAR-L/U_SCAR-L', 0), @('SKS', 'Weapons/SKS/U_SKS', 0), @('93R', 'Weapons/M93R/U_M93R', 1),
    @('MP412 Rex', 'Weapons/MP412Rex/U_MP412Rex', 1), @('G17C', 'Weapons/Glock17/U_Glock17', 1)
)
$Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })  # (powershell -File hands an array over as one string)
if ($Only.Count) { $guns = $guns | Where-Object { $Only -contains $_[0] } }

function Invoke-Rcon([string[]]$words) {
    $a = & powershell -NoProfile -File $server rcon @words 2>&1 | Select-Object -Last 1
    "$a"
}
function Get-Cut([string]$s, [int]$n) { if ($s.Length -gt $n) { $s.Substring(0, $n) } else { $s } }

$rows = @()
foreach ($g in $guns) {
    $name, $unlock, $slot = $g
    $mark = (Get-Item $log).Length
    $words = @('bfvr.sync', 'give', $Player, $unlock, "$slot")
    if ($Fit) { $words += $Fit }
    if ($FitSuffix) { $words += "$unlock$FitSuffix" }
    $given = Invoke-Rcon $words
    $noUnlock = ''
    if ($FitSuffix -and $given -match 'not loaded: ') {
        # (No such unlock for this gun: the give fails whole and the soldier keeps the last gun, so the bare gun is given instead and checked.)
        $noUnlock = "no $unlock$FitSuffix"
        $given = Invoke-Rcon @('bfvr.sync', 'give', $Player, $unlock, "$slot")
    }
    Start-Sleep -Seconds $Wait
    $ammo = Invoke-Rcon @('bfvr.sync', 'ammo', $Player)
    # The log written since the give (read from its byte mark; the log is ASCII).
    $fs = [IO.File]::Open($log, 'Open', 'Read', 'ReadWrite')
    try {
        $fs.Seek($mark, 'Begin') | Out-Null
        $text = (New-Object IO.StreamReader($fs)).ReadToEnd()
    } finally { $fs.Close() }
    $lines = $text -split "`n"
    $body = ($lines | Select-String -Pattern 'Held gun: (\d+) indices in hand' | Select-Object -First 1)
    $bodyN = if ($body) { $body.Matches[0].Groups[1].Value } else { '' }
    $recoil = ($lines | Select-String -Pattern 'Recoil: the (.+?) set up from slot' | Select-Object -First 1)
    $recoilName = if ($recoil) { $recoil.Matches[0].Groups[1].Value } else { '' }
    $hands = ($lines | Select-String -Pattern 'Free hands: the (.+?) in hand' | Select-Object -First 1)
    $handsName = if ($hands) { $hands.Matches[0].Groups[1].Value } else { '' }
    $mech = ($lines | Select-String -Pattern 'Gunmech: the (.+?) in hand \(slot \d+; the class issues' | Select-Object -First 1)
    $mechName = if ($mech) { $mech.Matches[0].Groups[1].Value } else { '' }
    $unknown = ($lines | Where-Object { $_ -notmatch 'Scope: ' } | Select-String -Pattern "isn't known|not known to the mod|unknown gun|no row" | Select-Object -First 1)
    $scope = ($lines | Select-String -Pattern 'Scope: the (.+?) on the .+?(: its lens drawn| has no lens yet: .*)' | Select-Object -First 1)
    $sight = if ($scope) { Get-Cut ($scope.Matches[0].Groups[1].Value + ($scope.Matches[0].Groups[2].Value -replace '^: its lens drawn.*', ': lens' -replace '^ has no lens yet: ', ': no lens, ')) 90 } else { '' }
    $held = if ($ammo -match ': (\S+) (\d+)/(-?\d+) holds (\S+)') { "$($Matches[1]) $($Matches[2])/$($Matches[3]) holds $($Matches[4])" } else { Get-Cut $ammo 80 }
    $ok = $handsName -and $mechName  # (the body line is said once a gun a session: not needed) -and -not $unknown -and $held -match [regex]::Escape(($unlock -split '/')[1])
    $row = [pscustomobject]@{
        Gun = $name; Ok = $(if ($ok) { 'yes' } else { 'NO' }); Body = $bodyN; Recoil = $recoilName; Hands = $handsName; Mech = $mechName
        Server = $held; Unknown = $(if ($unknown) { Get-Cut $unknown.Line.Trim() 120 } else { '' }); Given = Get-Cut $given 90; Sight = $(if ($noUnlock) { $noUnlock } else { $sight })
    }
    $rows += $row
    Write-Output (("{0,-11} {1,-3} body {2,-6} recoil '{3}' hands '{4}' mech '{7}' server: {5}{6}" -f $name, $row.Ok, $bodyN, $recoilName, $handsName, $held,
        $(if ($row.Unknown) { "; $($row.Unknown)" } else { '' }), $mechName) + $(if ($Fit -or $FitSuffix) { " sight: '$sight'" } else { '' }))
    if ($given -notmatch 'now holds') { Write-Output "    give: $given" }
}

$md = @('| Gun | Drawn and known | Body (indices) | Recoil row | Hands row | Mechanics row | Server: gun rounds/spare, holds | Sight |', '|---|---|---|---|---|---|---|---|')
foreach ($r in $rows) {
    $sightCell = if ($r.Given -notmatch 'now holds') { 'not fitted: ' + $r.Given } else { $r.Sight }
    $md += "| $($r.Gun) | $(if ($r.Ok -eq 'yes') { 'yes' } else { 'no ' + $r.Unknown }) | $($r.Body) | $($r.Recoil) | $($r.Hands) | $($r.Mech) | $($r.Server) | $sightCell |"
}
if ($Out) { $md | Set-Content -Path $Out -Encoding utf8 }
Write-Output ("{0} of {1} guns drawn and known" -f @($rows | Where-Object { $_.Ok -eq 'yes' }).Count, $rows.Count)
