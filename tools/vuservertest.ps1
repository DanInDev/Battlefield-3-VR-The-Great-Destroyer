# server/vu-server.ps1's choice of the crash reporters to close before a start (#144), on made-up processes: no server, nothing stopped.
# Each check prints PASS or FAIL; the exit code is the number failed.
# Usage: powershell -File tools\vuservertest.ps1
$ErrorActionPreference = 'Stop'
$script:failed = 0
function Check([bool]$ok, [string]$what) { Write-Host ("  {0}  {1}" -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $what); if (-not $ok) { $script:failed++ } }

# The function alone: the script itself would act.
$path = Join-Path $PSScriptRoot '..\server\vu-server.ps1'
$tree = [Management.Automation.Language.Parser]::ParseFile((Resolve-Path $path), [ref]$null, [ref]$null)
$found = $tree.FindAll({ param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq 'Select-DeadServerReporter' }, $true)
. ([scriptblock]::Create($found[0].Extent.Text))

function Made([int]$id, [string]$line) { [pscustomobject]@{ ProcessId = $id; CommandLine = $line } }
$all = @(
	(Made 10 '"C:\VU\vu.exe" -server -dedicated -unlisted'),
	(Made 11 '"C:\VU\vu.exe" -server -dedicated -unlisted -crashserver 1 -crashpid 10'),
	(Made 21 '"C:\VU\vu.exe" -server -dedicated -unlisted -crashserver 2 -crashpid 20'),
	(Made 30 '"C:\VU\vu.exe" vu://join/x'),
	(Made 41 '"C:\VU\vu.exe" vu://join/x -crashserver 3 -crashpid 40'))
$picked = @(Select-DeadServerReporter $all @(10, 11, 21, 30, 41))
Check ($picked.Count -eq 1 -and $picked[0].ProcessId -eq 21) "1  only the gone server's reporter: not a living server's, not the client's, no server"
Check (@(Select-DeadServerReporter $all @(10, 20, 30, 40)).Count -eq 0) '2  every process alive: none'
Check (@(Select-DeadServerReporter @() @(10)).Count -eq 0) '3  no processes at all: none'
$stopped = $tree.FindAll({ param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq 'Test-StoppedServer' }, $true)
. ([scriptblock]::Create($stopped[0].Extent.Text))
Check (Test-StoppedServer 4563.0 4563.0 'Venice Unleashed') '5  no processor time in seconds and the error window up: a server that crashed'
Check (-not (Test-StoppedServer 4563.0 4563.2 'Venice Unleashed')) '6  one that works is let be'
Check (-not (Test-StoppedServer 4563.0 4563.0 'Venice Unleashed Server')) '7  another window: let be'
$text = [IO.File]::ReadAllText((Resolve-Path $path))
Check ($text.IndexOf('(Select-DeadServerReporter') -gt $text.IndexOf('A VU server is already running') -and
	$text.IndexOf('(Select-DeadServerReporter') -lt $text.IndexOf('$process = Start-Process -FilePath $VuPath')) '4  start asks before it starts one, after the check for a running server'
# What is played ('game'): the map list's first line, the mode kept or chosen on another map.
foreach ($name in 'Select-FirstMap', 'Select-Mode', 'Get-PortsProblem') {
	$f = $tree.FindAll({ param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name }, $true)
	. ([scriptblock]::Create($f[0].Extent.Text))
}
$first = Select-FirstMap @('', '# a note here too', 'MP_Subway RushLarge0 2', 'MP_001 TeamDeathMatch0 1')
Check ($first.Map -eq 'MP_Subway' -and $first.Mode -eq 'RushLarge0' -and $first.Rounds -eq 2 -and $null -eq (Select-FirstMap @('', 'one'))) '8  MapList.txt: its first map line, none in an empty one'
$known = 'ConquestLarge0', 'RushLarge0', 'TeamDeathMatch0'
Check ((Select-Mode '' 'TeamDeathMatch0' $known) -eq 'TeamDeathMatch0' -and (Select-Mode '' 'Domination0' $known) -eq 'RushLarge0' -and (Select-Mode '' 'RushLarge0' @('Domination0')) -eq 'Domination0') '9  another map: the mode kept where the bots know it, else a usual one, else any'
Check ((Select-Mode 'ConquestLarge0' 'RushLarge0' $known) -eq 'ConquestLarge0' -and $null -eq (Select-Mode 'Domination0' 'RushLarge0' $known) -and (Select-Mode 'Domination0' 'RushLarge0' @()) -eq 'Domination0') '10 a mode asked for: taken, refused where the bots do not know it, any without fun-bots'
Check ($null -eq (Get-PortsProblem @('25300', '7950', '47300')) -and (Get-PortsProblem @('25300', '7950')) -and (Get-PortsProblem @('80', '7950', '47300')) -and
	(Get-PortsProblem @('25300', '25300', '47300')) -and (Get-PortsProblem @('25300', '70000', '47300'))) '10b ports: three different ones from 1024 to 65535'
# (A server without a password has to say so, and its link and directory entry follow.)
$text = [IO.File]::ReadAllText($path)
Check ($text -match 'if \(\$null -eq \$gamePassword\) \{ throw' -and $text -match "-maxPlayers'") '10c start: no password only when Startup.txt says so; room for 127'
# The whole action on a made-up instance (no server of its own is asked anything when none runs).
$made = Join-Path ([IO.Path]::GetTempPath()) "bfvr-gametest-$PID"
try {
	New-Item -ItemType Directory -Force (Join-Path $made 'Admin') | Out-Null
	[IO.File]::WriteAllText((Join-Path $made 'Admin\MapList.txt'), "MP_Subway TeamDeathMatch0 1`r`n")
	$says = { param([string[]]$w) $ErrorActionPreference = 'Continue'; (& powershell -NoProfile -ExecutionPolicy Bypass -File $path game @w -InstancePath $made 2>&1 | ForEach-Object { "$_" }) -join ' ' }
	$before = & $says @()
	$bad = & $says @('tickets', '900')
	Check ($before -match 'MP_Subway TeamDeathMatch0, tickets 100%, 8 bots' -and $bad -match '25 to 400' -and -not (Test-Path (Join-Path $made 'Admin\bfvr-game.txt'))) '11 game: says the defaults; tickets out of range refused, nothing written'
	if (Get-CimInstance Win32_Process -Filter "Name = 'vu.exe' OR Name = 'vu.com'" | Where-Object { $_.CommandLine -match '-server' }) { Write-Host '  SKIP  12 a server runs here: not written to' }
	else {
		$null = & $says @('map', 'MP_001', 'mode', 'RushLarge0', 'tickets', '50', 'bots', '0')
		$after = & $says @()
		Check ($after -match 'MP_001 RushLarge0, tickets 50%, 0 bots') '12 game: map, mode, tickets and no bots kept on the instance'
		$line = { (& powershell -NoProfile -ExecutionPolicy Bypass -File $path command -InstancePath $made 2>&1 | ForEach-Object { "$_" }) -join '' }
		$plain = & $line
		$null = & $says @('ports', '25300', '7950', '47201')
		$moved = & $line
		$null = & $says @('bots', '4')
		$kept = & $line
		$null = & $says @('ports', 'usual')
		Check ($plain -notmatch '-listen|-mHarmonyPort' -and $plain -match '127\.0\.0\.1:47200' -and $moved -match '-listen 0\.0\.0\.0:25300' -and $moved -match '-mHarmonyPort 7950' -and
			$moved -match '127\.0\.0\.1:47201' -and $kept -eq $moved -and (& $line) -eq $plain) '13 game ports: in the start line, kept by another setting, back to the usual; RCON stays on this PC'
	}
} finally { if (Test-Path -LiteralPath $made) { Remove-Item -LiteralPath $made -Recurse -Force } }
# The launcher's Set up server ('easy'): the bots' archive unpacked, and a made-up instance with its bots already there, so nothing is fetched.
foreach ($name in 'Get-BotsEntry', 'Expand-Bots') {
	$f = $tree.FindAll({ param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name }, $true)
	. ([scriptblock]::Create($f[0].Extent.Text))
}
Check ((Get-BotsEntry 'fun-bots-ab0/ext/Server/a.lua') -eq 'ext\Server\a.lua' -and $null -eq (Get-BotsEntry 'fun-bots-ab0/') -and $null -eq (Get-BotsEntry 'fun-bots-ab0/../../x.lua') -and
	$null -eq (Get-BotsEntry 'fun-bots-ab0/fun-bots-helper/h.exe') -and $null -eq (Get-BotsEntry 'fun-bots-ab0/C:/x.lua') -and $null -eq (Get-BotsEntry 'loose.txt')) '14 the archive: its top folder cut; the helper program and anything that would land outside left out'
$made = Join-Path ([IO.Path]::GetTempPath()) "bfvr-easytest-$PID"
try {
	Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
	[void][IO.Directory]::CreateDirectory($made)
	function New-Zip([string]$Path, [string]$Version) {
		$zip = [IO.Compression.ZipFile]::Open($Path, 'Create')
		foreach ($e in @(@('fun-bots-ab0/mod.json', "{`"Name`":`"fun-bots`",`"Version`":`"$Version`"}"), @('fun-bots-ab0/ext/a.lua', 'x'), @('fun-bots-ab0/../../out.txt', 'x'))) {
			$w = New-Object IO.StreamWriter($zip.CreateEntry($e[0]).Open()); $w.Write($e[1]); $w.Dispose()
		}
		$zip.Dispose()
	}
	New-Zip "$made\good.zip" '3.6.0'; New-Zip "$made\other.zip" '9.9.9'
	Expand-Bots "$made\good.zip" "$made\good" '3.6.0'
	$refused = try { Expand-Bots "$made\other.zip" "$made\other" '3.6.0'; $false } catch { $true }
	Check ((Test-Path "$made\good\ext\a.lua") -and -not (Test-Path "$made\good.new") -and $refused -and -not (Test-Path "$made\other") -and -not (Test-Path "$made\other.new") -and
		-not (Test-Path (Join-Path (Split-Path $made) 'out.txt'))) '15 unpacked whole or not at all: another version refused and nothing left of it'
	if (Get-CimInstance Win32_Process -Filter "Name = 'vu.exe' OR Name = 'vu.com'" | Where-Object { $_.CommandLine -match '-server' }) { Write-Host '  SKIP  16-17 a server runs here' }
	else {
		$instance = Join-Path $made 'Server'
		[IO.File]::WriteAllText("$made\made.key", 'not a key')
		$easy = { param([string[]]$more) $ErrorActionPreference = 'Continue'; @(& powershell -NoProfile -ExecutionPolicy Bypass -File $path easy -InstancePath $instance -VuPath "$made\good.zip" @more 2>&1 | ForEach-Object { "$_" }) }
		$none = @(& $easy @())
		Check ($none[-1] -match '^!Pick your server key' -and -not (Test-Path $instance)) '16 easy without a key: says so in its last line, nothing made'
		[void][IO.Directory]::CreateDirectory("$instance\Admin\Mods"); Copy-Item "$made\good" "$instance\Admin\Mods\fun-bots" -Recurse
		$first = @(& $easy @('-KeyPath', "$made\made.key"))
		$startup = [IO.File]::ReadAllText("$instance\Admin\Startup.txt"); $mods = [IO.File]::ReadAllText("$instance\Admin\ModList.txt")
		$again = @(& $easy @())
		Check ($first[-1] -match '^Your server is ready' -and $again[-1] -match '^Your server is ready' -and $startup -notmatch 'CHANGE_ME' -and $startup -eq [IO.File]::ReadAllText("$instance\Admin\Startup.txt") -and
			$mods -match 'bfvr-sync\s+fun-bots' -and $mods -eq [IO.File]::ReadAllText("$instance\Admin\ModList.txt") -and (Test-Path "$instance\server.key")) '17 easy: key, passwords, VR and bots in one go; again: nothing changed'
	}
} finally { if (Test-Path -LiteralPath $made) { Remove-Item -LiteralPath $made -Recurse -Force } }
exit $script:failed
