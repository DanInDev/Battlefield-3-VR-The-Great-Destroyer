# mk11burst.ps1 <kick> <spread> <suppression>: the Mk11 with the ACOG, two hands, its scope at the eye, nine single shots a quarter second apart; each round's flight
param([string]$Kick='0',[string]$Spread='0',[string]$Supp='0')
$b = Join-Path $PSScriptRoot 'together-bench.ps1'
$null = & $b rcon bfvr.sync gamekick $Kick; $null = & $b rcon bfvr.sync spread $Spread; $null = & $b rcon bfvr.sync suppression $Supp
$me = 'Morsien'
$null = & $b rcon bfvr.sync give $me Weapons/MK11/U_MK11 0 Weapons/MK11/U_MK11_ACOG
$null = & $b sim -Sim '0 head 0 0 0 0 0 0' '0 right trigger 0' '0 left squeeze 0' '0 right squeeze 0' '0 left -0.30 -0.45 -0.25 0 0 0' '0 right 0.10 -0.50 -0.12 0 -20 0 over 0.2' '0.9 right squeeze 1 over 0.1' '1.2 right 0.085 -0.20 -0.05 0 0 0 over 0.3' '1.7 left 0.093 -0.18 -0.43 0 0 0 over 0.3' '2.1 left squeeze 1' '2.5 save mkeye' '2.6 say ready'
Start-Sleep -Milliseconds 2800
$null = & $b rcon bfvr.sync shots on
$script = @(); for ($i=0; $i -lt 9; $i++) { $t=$i*0.25; $script += ('{0:n2} right trigger 1' -f $t); $script += ('{0:n2} right trigger 0' -f ($t+0.1)) }
$script += '2.4 say shot'
$null = & $b sim -Sim @script
Start-Sleep -Milliseconds 2700
$t = "$(& $b rcon bfvr.sync shots)"
$m = [regex]::Matches($t,'flew (-?[\d.]+) right (-?[\d.]+) up')
"kick $Kick spread $Spread supp $Supp : $($m.Count) rounds; " + (@($m | % { $_.Groups[1].Value + '/' + $_.Groups[2].Value }) -join ' ')
