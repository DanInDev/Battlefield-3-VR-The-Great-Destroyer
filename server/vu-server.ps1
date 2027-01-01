# Your own Venice Unleashed (VU) dedicated server for BF3 VR together: private, unlisted, passworded, optionally with bots
# (README.md "Host your own server", docs/TOGETHER.md).
#   server\vu-server.ps1 setup [-KeyPath <server.key>] [-InstancePath <dir>]   copy server\instance-template into the
#                                                   instance folder, fill in random passwords, copy the server key
#   server\vu-server.ps1 easy [-KeyPath <server.key>]         all of it once (the launcher's Set up server): setup, bfvr-sync, fun-bots fetched
#                                                   from its own page and added. Run again it does only what is missing
#   server\vu-server.ps1 guid                                  the running server's ID, asked of it, into <instance>\server-guid.txt (host.ps1 does it)
#   server\vu-server.ps1 command [-Hz 30|60|120] [-Headless]   print the command line that start would run
#   server\vu-server.ps1 start   [-Hz 30|60|120] [-Headless]   start vu.exe -server -dedicated -unlisted
#   server\vu-server.ps1 stop                                  close the server (asks it first, force after 15 s)
#   server\vu-server.ps1 status                                process, instance files, key present, RCON serverInfo
#   server\vu-server.ps1 bots                                  add fun-bots to ModList.txt (after it is unpacked)
#   server\vu-server.ps1 squad [<bots>] | off               M1: players on US, fun-bots on RU only (after each start)
#   server\vu-server.ps1 difficulty [peaceful|easy|medium|hard|extreme]   the bots' difficulty (server\bot-difficulty.txt, #113);
#                                                   remembered in <instance>\Admin\bfvr-bot-difficulty.txt and set again after
#                                                   'rcon modList.ReloadExtensions' (fun-bots forgets it); alone: says the remembered one
#   server\vu-server.ps1 game [map <level>] [mode <mode>] [tickets <25-400>] [bots <0-120>] [round]  what is played: kept on the
#                                                   instance (MapList.txt, Admin\bfvr-game.txt) and set on a running server; the map, the
#                                                   mode and the tickets count from its next round, 'round' starts that now. Alone: says it
#   server\vu-server.ps1 game ports <game> <vu> <admin> | usual   the server's ports (UDP 25200, UDP 7948, TCP 47200 on this PC only), kept in
#                                                   Admin\bfvr-game.txt; only while it's stopped
#   server\vu-server.ps1 mod <name>                            copy server\mods\<name> into the instance and add it to
#                                                   ModList.txt (a restart or 'rcon modList.ReloadExtensions' loads it)
#   server\vu-server.ps1 rcon <word> [<word> ...]              one RCON command on 127.0.0.1:47200
#   server\vu-server.ps1 join [-RestartClient]                 start the VU client with vu://join/<guid>/<password>
#   server\vu-server.ps1 join -Mod <folder>                    ...and the VR mod's together injector from <folder> first
#   server\vu-server.ps1 invite                                the join link for invited VR players, into <instance>\invite.txt
#   server\vu-server.ps1 directory [off]                       the VR directory's heartbeat on (docs/MULTIPLAYER.md), from
#                                                   <instance>\Admin\bfvr-directory.txt (url=, join=open|invite, name=; the
#                                                   token= is made there once); the directory itself: server\vr-directory.ps1
#
# join reads the server GUID from <instance>\server-guid.txt ('guid' writes it; the server log prints it too: "Server GUID: ...").
# VU uses the password in a vu://join link only when the link starts the client; a link handed to a client
# that is already open reaches the server but drops the password (2026-11-12), hence -RestartClient.
#
# The server key is never read, printed or logged: the script only checks that the file exists and copies it.
# The passwords setup generates go into Admin\Startup.txt in the instance folder (outside the repository).

param(
	[Parameter(Position = 0)][ValidateSet('setup', 'easy', 'guid', 'command', 'start', 'stop', 'status', 'bots', 'mod', 'rcon', 'join', 'invite', 'directory', 'game', 'squad', 'difficulty')] [string]$Action = 'status',
	[Parameter(Position = 1, ValueFromRemainingArguments = $true)] [string[]]$Words,
	[string]$InstancePath = (Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Battlefield 3\Server'),
	[string]$KeyPath,
	[string]$VuPath = (Join-Path $env:LOCALAPPDATA 'VeniceUnleashed\client\vu.exe'),
	[string]$GamePath,
	[ValidateSet(30, 60, 120)] [int]$Hz = 30,
	[switch]$Headless,
	[switch]$AllowModDll,
	[switch]$RestartClient,
	[string]$Mod,
	[int]$RconPort = 47200
)

$ErrorActionPreference = 'Stop'
$template = Join-Path $PSScriptRoot 'instance-template'
$templateFiles = @('Admin\Startup.txt', 'Admin\MapList.txt', 'Admin\ModList.txt')
$startup = Join-Path $InstancePath 'Admin\Startup.txt'
$rconPortGiven = $PSBoundParameters.ContainsKey('RconPort')
$key = Join-Path $InstancePath 'server.key'
$gamePathGiven = $PSBoundParameters.ContainsKey('GamePath')
if (-not $GamePath) {
	$GamePath = (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\EA Games\Battlefield 3' -ErrorAction SilentlyContinue).'Install Dir'
	if (-not $GamePath) { $GamePath = 'E:\EA\Battlefield 3' }
}

function Assert-Safe {
	$guard = Get-Process | Where-Object { $_.ProcessName -match '^bf6|battlefield ?6|EasyAntiCheat|EAAntiCheat\.GameService' }
	if ($guard) { throw "Refused: $(($guard.ProcessName | Select-Object -Unique) -join ', ') is running (README.md, 'Safety')." }
}

# vu.exe / vu.com processes started with -server (the client is the same vu.exe without it).
function Get-VuServer {
	Get-CimInstance Win32_Process -Filter "Name = 'vu.exe' OR Name = 'vu.com'" |
		Where-Object { $_.CommandLine -match '(^|\s)-server(\s|$)' -and $_.CommandLine -notmatch '-crashserver' }
}

# Of these processes (ProcessId, CommandLine) the crash reporters of servers that are gone: a server's own line, -server, is in its reporter's
# too, so the client's are left alone. $Living holds the process ids there are.
function Select-DeadServerReporter($Processes, [int[]]$Living) {
	@($Processes | Where-Object { $_.CommandLine -match '(^|\s)-server(\s|$)' -and $_.CommandLine -match '-crashserver' -and
		$_.CommandLine -match '-crashpid\s+(\d+)' -and $Living -notcontains [int]$Matches[1] })
}

# Whether a server crashed and stands at its own error window ("encountered an unexpected problem and had to shut down"), its process still there: a living
# one is never without work, this one uses no processor time at all (2026-12-26, 18:49: "already running" was all the start said). $Before and $After:
# its processor time, seconds apart; $Title its window's.
function Test-StoppedServer([double]$Before, [double]$After, [string]$Title) { $After -eq $Before -and $Title -match '^(Venice Unleashed|VU Error)$' }

# VU's crash reporters (vu.exe ... -crashserver N -crashpid <pid>, no window) whose process is gone.
function Stop-OrphanReporter {
	foreach ($reporter in @(Get-CimInstance Win32_Process -Filter "Name = 'vu.exe'" | Where-Object { $_.CommandLine -match '-crashpid\s+(\d+)' })) {
		$null = $reporter.CommandLine -match '-crashpid\s+(\d+)'
		if (-not (Get-Process -Id ([int]$Matches[1]) -ErrorAction SilentlyContinue)) { Stop-Process -Id $reporter.ProcessId -Force -ErrorAction SilentlyContinue }
	}
}

function Test-KeyFile([string]$Path) {
	if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return $false }
	return (Get-Item -LiteralPath $Path).Length -gt 0
}

function New-Password {
	$alphabet = 'abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789'
	$bytes = New-Object byte[] 14
	$rng = [Security.Cryptography.RandomNumberGenerator]::Create()
	$rng.GetBytes($bytes); $rng.Dispose()
	-join ($bytes | ForEach-Object { $alphabet[$_ % $alphabet.Length] })
}

# The quoted value of a Startup.txt line such as: admin.password "..."
function Get-StartupValue([string]$Name) {
	if (-not (Test-Path -LiteralPath $startup)) { return $null }
	foreach ($line in [IO.File]::ReadAllLines($startup)) {
		$parts = $line.Trim() -split '\s+', 2
		if ($parts.Count -eq 2 -and $parts[0] -eq $Name) { return $parts[1].Trim().Trim('"') }
	}
	return $null
}

function Get-ModNames {
	$modList = Join-Path $InstancePath 'Admin\ModList.txt'
	if (-not (Test-Path -LiteralPath $modList)) { return @() }
	@([IO.File]::ReadAllLines($modList) | ForEach-Object { $_.Trim() } | Where-Object { $_ })
}

# fun-bots as tested with this mod: a commit, not a tag or a branch, so what is fetched can't change under it. It has no licence of its own, so it's
# never in our package: each host fetches it from its authors' page.
$funBots = @{ Version = '3.6.0'; Commit = 'ab0ae6e87a29239bd742bf96ef2e720a1f4f99f9' }

# A GitHub archive's entry to where it goes under fun-bots\: its top folder (<name>-<commit>/) cut, $null for what isn't needed (folders, its helper
# program, the developers' files) or would land outside.
function Get-BotsEntry([string]$Name) {
	$slash = $Name.IndexOf('/')
	if ($slash -lt 0) { return $null }
	$rest = $Name.Substring($slash + 1)
	if (-not $rest -or $rest.EndsWith('/') -or $rest -match '(^|/)\.\.(/|$)' -or $rest -match '[:\\]' -or $rest -match '^(fun-bots-helper|\.|docs/|tools/)') { return $null }
	return $rest.Replace('/', '\')
}

# The archive unpacked into $Destination, which appears only when whole: unpacked beside it first, and its mod.json looked at.
function Expand-Bots([string]$Zip, [string]$Destination, [string]$Version) {
	Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
	$half = "$Destination.new"
	if (Test-Path -LiteralPath $half) { Remove-Item -LiteralPath $half -Recurse -Force }
	$archive = [IO.Compression.ZipFile]::OpenRead($Zip)
	try {
		foreach ($entry in $archive.Entries) {
			$name = Get-BotsEntry $entry.FullName
			if (-not $name) { continue }
			$to = Join-Path $half $name
			[void][IO.Directory]::CreateDirectory((Split-Path $to))
			[IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $to, $true)
		}
	} finally { $archive.Dispose() }
	$json = Join-Path $half 'mod.json'
	$mod = if (Test-Path -LiteralPath $json) { [IO.File]::ReadAllText($json) | ConvertFrom-Json }
	if (-not $mod -or $mod.Name -ne 'fun-bots' -or $mod.Version -ne $Version) {
		if (Test-Path -LiteralPath $half) { Remove-Item -LiteralPath $half -Recurse -Force }
		throw "What came isn't fun-bots $Version."
	}
	Move-Item -LiteralPath $half -Destination $Destination
}

function Get-ServerArguments {
	$arguments = @('-server', '-dedicated', '-unlisted', '-serverInstancePath', "`"$($InstancePath.TrimEnd('\'))`"",
		'-RemoteAdminPort', "127.0.0.1:$RconPort")
	# VU finds BF3 by itself; -gamepath only when asked for.
	if ($script:gamePathGiven) { $arguments += @('-gamepath', "`"$($GamePath.TrimEnd('\'))`"") }
	$game = Get-Game
	if ($game.GamePort -ne $usualPorts[0]) { $arguments += @('-listen', "0.0.0.0:$($game.GamePort)") }
	if ($game.VuPort -ne $usualPorts[1]) { $arguments += @('-mHarmonyPort', "$($game.VuPort)") }
	if ($Hz -eq 60) { $arguments += '-high60' }
	if ($Hz -eq 120) { $arguments += '-high120' }
	$arguments += @('-maxPlayers', "$mostPlayers")  # (how high vars.maxPlayers may be set)
	if ($Headless) { $arguments += '-headless' }
	return $arguments
}

# ---- RCON (Frostbite remote administration protocol, as Procon speaks it) ----
# Packet: uint32 header (bit 31 = sent by the server, bit 30 = response, bits 0-29 = sequence), uint32 packet
# size, uint32 word count, then each word as uint32 length, UTF-8 bytes and a zero byte. Little endian.

function ConvertTo-RconPacket([long]$Sequence, [string[]]$PacketWords, [switch]$FromServer, [switch]$Response) {
	$header = $Sequence -band 0x3FFFFFFFL
	if ($FromServer) { $header = $header -bor 0x80000000L }
	if ($Response) { $header = $header -bor 0x40000000L }
	$body = New-Object IO.MemoryStream
	$writer = New-Object IO.BinaryWriter($body)
	foreach ($word in $PacketWords) {
		$bytes = [Text.Encoding]::UTF8.GetBytes($word)
		$writer.Write([uint32]$bytes.Length); $writer.Write($bytes); $writer.Write([byte]0)
	}
	$writer.Flush()
	$packet = New-Object IO.MemoryStream
	$out = New-Object IO.BinaryWriter($packet)
	$out.Write([uint32]$header); $out.Write([uint32](12 + $body.Length)); $out.Write([uint32]$PacketWords.Count)
	$out.Write($body.ToArray()); $out.Flush()
	return , $packet.ToArray()
}

function Read-Exact($Stream, [int]$Count) {
	$buffer = New-Object byte[] $Count
	$offset = 0
	while ($offset -lt $Count) {
		$read = $Stream.Read($buffer, $offset, $Count - $offset)
		if ($read -le 0) { throw 'RCON: connection closed by the server.' }
		$offset += $read
	}
	return , $buffer
}

# Returns @{ Header = <long>; Words = <string[]> }.
function Read-RconPacket($Stream) {
	$head = Read-Exact $Stream 12
	$size = [BitConverter]::ToUInt32($head, 4)
	$count = [BitConverter]::ToUInt32($head, 8)
	if ($size -lt 12 -or $size -gt 16MB) { throw "RCON: invalid packet size $size." }
	$body = if ($size -gt 12) { Read-Exact $Stream ([int]$size - 12) } else { New-Object byte[] 0 }
	$words = New-Object Collections.Generic.List[string]
	$offset = 0
	for ($i = 0; $i -lt $count; $i++) {
		$length = [int][BitConverter]::ToUInt32($body, $offset)
		$words.Add([Text.Encoding]::UTF8.GetString($body, $offset + 4, $length))
		$offset += 4 + $length + 1
	}
	return @{ Header = [long][BitConverter]::ToUInt32($head, 0); Words = $words.ToArray() }
}

function Invoke-Rcon([string[]]$CommandWords, [string]$Password, [string]$HostName = '127.0.0.1') {
	$client = New-Object Net.Sockets.TcpClient
	try {
		$connect = $client.BeginConnect($HostName, $RconPort, $null, $null)
		if (-not $connect.AsyncWaitHandle.WaitOne(5000) -or -not $client.Connected) { throw "RCON: no server on ${HostName}:$RconPort." }
		$client.EndConnect($connect)
		$stream = $client.GetStream()
		$stream.ReadTimeout = 10000
		$script:rconSequence = 0
		$send = {
			param([string[]]$SendWords)
			$script:rconSequence++
			$packet = ConvertTo-RconPacket $script:rconSequence $SendWords
			$stream.Write($packet, 0, $packet.Length)
			while ($true) {
				$answer = Read-RconPacket $stream
				$fromServer = ($answer.Header -band 0x80000000L) -ne 0
				$isResponse = ($answer.Header -band 0x40000000L) -ne 0
				if ($fromServer -and -not $isResponse) {
					# An event (player joined, ...): acknowledge it, it is not our answer.
					$ack = ConvertTo-RconPacket $answer.Header @('OK') -FromServer -Response
					$stream.Write($ack, 0, $ack.Length)
					continue
				}
				if ($isResponse -and ($answer.Header -band 0x3FFFFFFFL) -eq $script:rconSequence) { return , $answer.Words }
			}
		}
		$salt = & $send @('login.hashed')
		if ($salt.Count -lt 2 -or $salt[0] -ne 'OK') { throw "RCON login failed: $($salt -join ' ')" }
		$saltBytes = New-Object byte[] ($salt[1].Length / 2)
		for ($i = 0; $i -lt $saltBytes.Length; $i++) { $saltBytes[$i] = [Convert]::ToByte($salt[1].Substring(2 * $i, 2), 16) }
		$md5 = [Security.Cryptography.MD5]::Create()
		$hash = $md5.ComputeHash([byte[]]($saltBytes + [Text.Encoding]::UTF8.GetBytes($Password)))
		$md5.Dispose()
		$login = & $send @('login.hashed', (-join ($hash | ForEach-Object { $_.ToString('X2') })))
		if ($login[0] -ne 'OK') { throw "RCON login failed: $($login -join ' ') (wrong admin.password?)" }
		return , (& $send $CommandWords)
	} finally {
		$client.Close()
	}
}

function Get-RconPassword {
	$password = Get-StartupValue 'admin.password'
	if (-not $password -or $password -like 'CHANGE_ME*') { throw "No admin.password in $startup (run setup first)." }
	return $password
}

# The bots' difficulties (#113): server\bot-difficulty.txt's rows, "<level> <fun-bots setting> <value>", by level.
function Get-BotLevels {
	$file = Join-Path $PSScriptRoot 'bot-difficulty.txt'
	if (-not (Test-Path -LiteralPath $file)) { throw "Not found: $file" }
	$levels = [ordered]@{}
	foreach ($line in Get-Content -LiteralPath $file) {
		$t = $line.Trim()
		if (-not $t -or $t.StartsWith('#')) { continue }
		$parts = $t -split '\s+'
		if ($parts.Count -ne 3) { throw "bot-difficulty.txt: not '<level> <setting> <value>': $t" }
		if (-not $levels.Contains($parts[0])) { $levels[$parts[0]] = [ordered]@{} }
		$levels[$parts[0]][$parts[1]] = $parts[2]
	}
	return $levels
}

function Get-BotLevelFile { Join-Path $InstancePath 'Admin\bfvr-bot-difficulty.txt' }

# Sets a level's every setting over RCON; $null when all took, else what fun-bots refused.
function Set-BotLevel([string]$Level, [string]$Password) {
	$levels = Get-BotLevels
	if (-not $levels.Contains($Level)) { throw "No bot difficulty '$Level' (bot-difficulty.txt has: $($levels.Keys -join ', '))." }
	$bad = @()
	foreach ($name in $levels[$Level].Keys) {
		$answer = (Invoke-Rcon @("funbots.config.$name", $levels[$Level][$name]) $Password) -join ' '
		if ($answer -ne 'OK') { $bad += "$name $($levels[$Level][$name]): $answer" }
	}
	if ($bad) { return ($bad -join '; ') }
	return $null
}

# ---- What is played (the launcher's Host page, #69): MapList.txt's first line, and the tickets and the bots in Admin\bfvr-game.txt ----

$defaultTickets = 100  # percent of the mode's own (vars.gameModeCounter)
$defaultBots = 8
$mostPlayers = 127  # bots included: the most vars.maxPlayers takes (128: InvalidMaxPlayerCount, 2027-01-01)
$mostBots = 120     # leaves 7 places for players
$squadBots = 24     # up to here all the bots are the players' enemies; more are shared out over both teams
$usualPorts = 25200, 7948, 47200  # the game's and VU's (UDP, forwarded for players outside the network), RCON's (TCP, 127.0.0.1 only)

# "<level> <mode> <rounds>", the first such line of MapList.txt's.
function Select-FirstMap([string[]]$Lines) {
	foreach ($line in $Lines) {
		if ($line -match '^\s*([A-Za-z0-9_]+)\s+([A-Za-z0-9_]+)(?:\s+(\d+))?\s*$') {
			return @{ Map = $Matches[1]; Mode = $Matches[2]; Rounds = $(if ($Matches[3]) { [int]$Matches[3] } else { 1 }) }
		}
	}
	return $null
}

# The mode to play on a level, of those the bots have paths for there ($Known, empty: not known, any): the one asked for, else the one played
# now, else the first of the usual ones, else any. $null when the one asked for isn't there.
function Select-Mode([string]$Asked, [string]$Now, [string[]]$Known) {
	if ($Asked) { if (-not $Known.Count -or $Known -contains $Asked) { return $Asked } else { return $null } }
	if (-not $Known.Count -or $Known -contains $Now) { return $Now }
	foreach ($mode in 'RushLarge0', 'ConquestSmall0', 'ConquestAssaultSmall0', 'ConquestLarge0', 'TeamDeathMatch0') { if ($Known -contains $mode) { return $mode } }
	return $Known[0]
}

# The modes fun-bots has paths for on a level: its mapfiles\<level>_<mode>.map, without the empty ones.
function Get-BotModes([string]$Level) {
	$folder = Join-Path $InstancePath 'Admin\Mods\fun-bots\mapfiles'
	@(Get-ChildItem -Path $folder -Filter "${Level}_*.map" -ErrorAction SilentlyContinue | Where-Object { $_.Length -ge 2048 } |
		ForEach-Object { $_.BaseName.Substring($Level.Length + 1) })
}

function Get-GameFile { Join-Path $InstancePath 'Admin\bfvr-game.txt' }

function Get-Game {
	$maps = Join-Path $InstancePath 'Admin\MapList.txt'
	if (-not (Test-Path -LiteralPath $maps)) { throw "Missing $maps (run setup)." }
	$game = Select-FirstMap ([IO.File]::ReadAllLines($maps))
	if (-not $game) { $game = @{ Map = 'MP_Subway'; Mode = 'TeamDeathMatch0'; Rounds = 1 } }
	$game.Tickets = $defaultTickets; $game.Bots = $defaultBots
	$game.GamePort, $game.VuPort, $game.AdminPort = $usualPorts
	$file = Get-GameFile
	if (Test-Path -LiteralPath $file) {
		foreach ($line in [IO.File]::ReadAllLines($file)) {
			if ($line -match '^\s*tickets\s*=\s*(\d{1,3})\s*$') { $game.Tickets = [Math]::Max(25, [Math]::Min(400, [int]$Matches[1])) }
			if ($line -match '^\s*bots\s*=\s*(\d{1,3})\s*$') { $game.Bots = [Math]::Min($mostBots, [int]$Matches[1]) }
			if ($line -match '^\s*(game|vu|admin)_port\s*=\s*(\d{4,5})\s*$' -and [int]$Matches[2] -ge 1024 -and [int]$Matches[2] -le 65535) { $game["$($Matches[1])Port"] = [int]$Matches[2] }
		}
	}
	return $game
}

function Save-Game($Game) {
	$text = "tickets=$($Game.Tickets)`r`nbots=$($Game.Bots)`r`ngame_port=$($Game.GamePort)`r`nvu_port=$($Game.VuPort)`r`nadmin_port=$($Game.AdminPort)`r`n"
	[IO.File]::WriteAllText((Get-GameFile), $text, (New-Object Text.UTF8Encoding($false)))
}

# Three ports to use, or why not.
function Get-PortsProblem([string[]]$Ports) {
	if ($Ports.Count -ne 3) { return 'three ports: the game''s, VU''s and the admin''s' }
	foreach ($port in $Ports) { if ($port -notmatch '^\d{4,5}$' -or [int]$port -lt 1024 -or [int]$port -gt 65535) { return "a port is 1024 to 65535, not '$port'" } }
	if (@($Ports | Select-Object -Unique).Count -ne 3) { return 'three different ports' }
	return $null
}

function Invoke-Checked([string[]]$CommandWords, [string]$Password) {
	$answer = (Invoke-Rcon $CommandWords $Password) -join ' '
	if ($answer -notmatch '^OK') { throw "The server refused '$($CommandWords -join ' ')': $answer" }
}

# The players on US, fun-bots only on RU ('squad' below says how); what fun-bots refused, $null when all took. Room is made for them: the
# players' limit counts the bots, and fun-bots adds 2 a further player.
# The places a server needs for that many bots: four players' more, up to the most there can be.
function Get-Room([int]$Bots) { return [Math]::Min($mostPlayers, $Bots + $(if ($Bots -gt $squadBots) { 8 } else { 4 })) }

function Set-Squad([int]$Bots, [string]$Password) {
	$room = Get-Room $Bots
	$limit = @(Invoke-Rcon @('vars.maxPlayers') $Password | ForEach-Object { $_ })
	if ($limit.Count -ge 2 -and $limit[0] -eq 'OK' -and [int]$limit[1] -lt $room) { Invoke-Checked @('vars.maxPlayers', "$room") $Password }
	$settings = [ordered]@{}
	# (fun-bots' own limits are 5 to 32 a team, by mode)
	foreach ($mode in 'Default', 'Tdm', 'Tdmc', 'Cl', 'Cs', 'Cal', 'Cas', 'Rl', 'Ctf', 'D', 'Gm', 'S') { $settings["MaxBotsPerTeam$mode"] = '64' }
	$settings.BotTeam = '2'
	if ($Bots -le $squadBots) { $settings.SpawnInBothTeams = 'false'; $settings.SpawnMode = 'increment_with_players' }
	else { $settings.SpawnInBothTeams = 'true'; $settings.SpawnMode = 'fixed_number' }
	$settings.InitNumberOfBots = "$Bots"; $settings.NewBotsPerNewPlayer = '2'
	return Set-FunBots $settings $Password
}

function Set-FunBots($Settings, [string]$Password) {
	$bad = @()
	foreach ($name in $Settings.Keys) {
		$answer = (Invoke-Rcon @("funbots.config.$name", $Settings[$name]) $Password) -join ' '
		if ($answer -ne 'OK') { $bad += "$name $($Settings[$name]): $answer" }
	}
	if ($bad) { return ($bad -join '; ') }
	return $null
}

# (The instance's own admin port, unless one was given.)
if (-not $rconPortGiven -and (Test-Path -LiteralPath (Join-Path $InstancePath 'Admin\MapList.txt'))) { $RconPort = (Get-Game).AdminPort }

switch ($Action) {
	'setup' {
		if (-not (Test-Path -LiteralPath $template)) { throw "Template not found: $template" }
		if ($KeyPath) {
			if (-not (Test-KeyFile $KeyPath)) { throw "Key file not found or empty: $KeyPath" }
			if (Test-Path -LiteralPath $key) { throw "Refused: $key already exists. Nothing was changed." }
		}
		$existing = @($templateFiles | Where-Object { Test-Path -LiteralPath (Join-Path $InstancePath $_) })
		if ($KeyPath -and $existing.Count -eq $templateFiles.Count) {
			# An instance made earlier without a key: add only the key.
			Copy-Item -LiteralPath $KeyPath -Destination $key
			Write-Host "Instance already set up; server.key copied into $InstancePath ($((Get-Item -LiteralPath $key).Length) bytes, contents not read)."
			break
		}
		if ($existing.Count) { throw "Refused: $InstancePath already has $($existing -join ', '). Nothing was changed; move them away first." }
		New-Item -ItemType Directory -Force (Join-Path $InstancePath 'Admin\Mods') | Out-Null
		foreach ($file in $templateFiles) { Copy-Item -LiteralPath (Join-Path $template $file) -Destination (Join-Path $InstancePath $file) }
		$text = [IO.File]::ReadAllText($startup)
		$text = $text.Replace('"CHANGE_ME_RCON"', "`"$(New-Password)`"").Replace('"CHANGE_ME"', "`"$(New-Password)`"")
		[IO.File]::WriteAllText($startup, $text, (New-Object Text.UTF8Encoding($false)))
		Write-Host "Instance written: $InstancePath"
		Write-Host "  Admin\Startup.txt   unlisted server, game password and RCON password generated (vars.gamePassword, admin.password)"
		Write-Host "  Admin\MapList.txt   $([IO.File]::ReadAllText((Join-Path $InstancePath 'Admin\MapList.txt')).Trim())"
		Write-Host '  Admin\ModList.txt   empty (server\vu-server.ps1 bots adds fun-bots once it is unpacked)'
		if ($KeyPath) {
			Copy-Item -LiteralPath $KeyPath -Destination $key
			Write-Host "  server.key          copied ($((Get-Item -LiteralPath $key).Length) bytes, contents not read)"
		} elseif (Test-KeyFile $key) {
			Write-Host '  server.key          present'
		} else {
			Write-Warning "No server.key in $InstancePath. Create one at https://veniceunleashed.net/keys and run setup -KeyPath, or copy it there as server.key."
		}
	}
	'easy' {
		# The launcher shows the last line: what went wrong in one, with a ! before it.
		try {
			if (-not (Test-Path -LiteralPath $VuPath)) { throw 'Venice Unleashed is not installed yet.' }
			if (@(Get-VuServer).Count) { throw 'Stop the server first.' }
			$missing = @($templateFiles | Where-Object { -not (Test-Path -LiteralPath (Join-Path $InstancePath $_)) })
			if (-not (Test-KeyFile $key)) {
				if (-not $KeyPath) { throw 'Pick your server key first (veniceunleashed.net/keys).' }
				Write-Host '1/3 Making the server'
				& $PSCommandPath setup -InstancePath $InstancePath -KeyPath $KeyPath
			} elseif ($missing.Count) {
				Write-Host '1/3 Making the server'
				& $PSCommandPath setup -InstancePath $InstancePath
			} else { Write-Host '1/3 The server is there already' }
			$bots = Join-Path $InstancePath 'Admin\Mods\fun-bots'
			if (Test-Path -LiteralPath (Join-Path $bots 'mod.json')) { Write-Host '2/3 The bots are there already' }
			else {
				if (Test-Path -LiteralPath $bots) { throw "$bots is there but has no mod.json: move it away first." }
				Write-Host "2/3 Fetching the bots (fun-bots $($funBots.Version), github.com/Joe91/fun-bots)"
				$zip = Join-Path ([IO.Path]::GetTempPath()) "bfvr-fun-bots-$PID.zip"
				try {
					[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
					$ProgressPreference = 'SilentlyContinue'  # (its bar makes the download many times slower in Windows PowerShell)
					try { Invoke-WebRequest -UseBasicParsing "https://github.com/Joe91/fun-bots/archive/$($funBots.Commit).zip" -OutFile $zip -TimeoutSec 120 }
					catch { throw 'The bots could not be fetched from GitHub. Check your connection and press it again.' }
					Expand-Bots $zip $bots $funBots.Version
				} finally { if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force } }
			}
			# (after the bots: the launcher takes the VR part in ModList.txt as set up, so a fetch that failed leaves its button as it was)
			Write-Host '3/3 Adding VR'
			& $PSCommandPath mod bfvr-sync -InstancePath $InstancePath
			& $PSCommandPath bots -InstancePath $InstancePath
			Write-Host 'Your server is ready: press Start session.'
		} catch {
			Write-Host "!$($_.Exception.Message)"
			exit 1
		}
	}
	'guid' {
		[string[]]$answer = Invoke-Rcon @('bfvr.sync', 'guid') (Get-RconPassword)
		if ($answer.Count -lt 2 -or $answer[0] -ne 'OK' -or $answer[1] -notmatch '^[0-9a-f]{32}$') { throw 'The server did not tell its ID (bfvr-sync 0.2.48 or newer does).' }
		$file = Join-Path $InstancePath 'server-guid.txt'
		$had = if (Test-Path -LiteralPath $file) { ([IO.File]::ReadAllText($file).Trim() -replace '-', '').ToLowerInvariant() } else { '' }
		if ($had -eq $answer[1]) { Write-Host "The server's ID is saved already." }
		else {
			[IO.File]::WriteAllText($file, "$($answer[1])`r`n", (New-Object Text.UTF8Encoding($false)))
			Write-Host "The server's ID is saved (server-guid.txt)."
		}
	}
	'command' {
		Write-Host "`"$VuPath`" $((Get-ServerArguments) -join ' ')"
	}
	'start' {
		Assert-Safe
		if (-not (Test-Path -LiteralPath $VuPath)) { throw "VU not found: $VuPath (install the VU client first)." }
		foreach ($file in $templateFiles) {
			if (-not (Test-Path -LiteralPath (Join-Path $InstancePath $file))) { throw "Missing $file in $InstancePath (run setup)." }
		}
		if (-not (Test-KeyFile $key)) { throw "Missing server.key in $InstancePath (https://veniceunleashed.net/keys, then setup -KeyPath)." }
		if ([IO.File]::ReadAllText($startup) -match 'CHANGE_ME') { throw "Startup.txt still has a CHANGE_ME placeholder: $startup" }
		# (No password at all only when its line says so, vars.gamePassword "": the launcher's checkbox, the owner's call of 2027-01-01.)
		$gamePassword = Get-StartupValue 'vars.gamePassword'
		if ($null -eq $gamePassword) { throw "Refused: no vars.gamePassword line in $startup (vars.gamePassword `"`" is a server without one)." }
		if (-not $gamePassword) { Write-Warning 'No game password: anyone who finds this server can join. BF3 VR Multiplayer is in early development, without security guarantees.' }
		elseif ($gamePassword.Length -lt 12) { throw "Refused: vars.gamePassword in $startup is shorter than 12 characters." }
		foreach ($mod in Get-ModNames) {
			if (-not (Test-Path -LiteralPath (Join-Path $InstancePath "Admin\Mods\$mod\mod.json"))) { throw "ModList.txt names '$mod' but Admin\Mods\$mod\mod.json does not exist." }
		}
		$modDll = Join-Path $GamePath 'dinput8.dll'
		if ((Test-Path -LiteralPath $modDll) -and -not $AllowModDll) {
			throw "Refused: $modDll is in the game folder. A build with hooks needs the guard first (README.md, 'Safety'); remove it or pass -AllowModDll."
		}
		foreach ($server in @(Get-VuServer)) {
			$process = Get-Process -Id $server.ProcessId -ErrorAction SilentlyContinue
			if (-not $process) { continue }
			$before = $process.TotalProcessorTime.TotalSeconds; Start-Sleep 3; $process.Refresh()
			if ($process.HasExited -or -not (Test-StoppedServer $before $process.TotalProcessorTime.TotalSeconds $process.MainWindowTitle)) { continue }
			Stop-Process -Id $server.ProcessId -Force -ErrorAction SilentlyContinue
			[void]$process.WaitForExit(5000)
			Write-Host "Closed a server that had crashed and stood at its error window (pid $($server.ProcessId))."
		}
		$running = @(Get-VuServer)
		if ($running.Count) { throw "A VU server is already running (pid $($running.ProcessId -join ', '))." }
		# A crashed server's "VU Error" window held the next server's start up until it was closed (2026-12-26, #144).
		$vuProcesses = @(Get-CimInstance Win32_Process -Filter "Name = 'vu.exe' OR Name = 'vu.com'")
		foreach ($reporter in @(Select-DeadServerReporter $vuProcesses @(Get-Process | ForEach-Object { $_.Id }))) {
			Stop-Process -Id $reporter.ProcessId -Force -ErrorAction SilentlyContinue
			Write-Host "Closed the error window of a server that crashed (pid $($reporter.ProcessId))."
		}
		if (Get-Process bf4 -ErrorAction SilentlyContinue) { Write-Warning 'bf4.exe is running: both games on one PC may be slow.' }
		# Room for the bots before the level loads: fun-bots reads the number of places then, and only then.
		$room = Get-Room (Get-Game).Bots
		$places = 0; [void][int]::TryParse((Get-StartupValue 'vars.maxPlayers'), [ref]$places)
		if ($places -lt $room) {
			$text = [IO.File]::ReadAllText($startup)
			$line = [regex]'(?m)^[ \t]*vars\.maxPlayers\b[^\r\n]*'
			$text = if ($line.IsMatch($text)) { $line.Replace($text, "vars.maxPlayers $room", 1) } else { $text.TrimEnd() + "`r`nvars.maxPlayers $room`r`n" }
			[IO.File]::WriteAllText($startup, $text, (New-Object Text.UTF8Encoding($false)))
			Write-Host "vars.maxPlayers $room in Startup.txt (bots included)."
		}
		$process = Start-Process -FilePath $VuPath -ArgumentList (Get-ServerArguments) -WorkingDirectory (Split-Path $VuPath) -PassThru
		Write-Host "VU server started (pid $($process.Id)), unlisted, RCON on 127.0.0.1:$RconPort. Logs: $(Join-Path $InstancePath 'logs')"
		Write-Host "Join from the VU client console: connect <server GUID> <vars.gamePassword from $startup>"
	}
	'stop' {
		$running = @(Get-VuServer)
		if (-not $running.Count) { Write-Host 'No VU server running.'; break }
		foreach ($server in $running) {
			$process = Get-Process -Id $server.ProcessId -ErrorAction SilentlyContinue
			if ($process -and $process.MainWindowHandle -ne 0) { [void]$process.CloseMainWindow() }
		}
		$deadline = (Get-Date).AddSeconds(15)
		while ((Get-Date) -lt $deadline -and @(Get-VuServer).Count) { Start-Sleep -Milliseconds 500 }
		foreach ($server in @(Get-VuServer)) {
			$children = Get-CimInstance Win32_Process -Filter "ParentProcessId = $($server.ProcessId)"
			foreach ($child in $children) { Stop-Process -Id $child.ProcessId -Force -ErrorAction SilentlyContinue }
			Stop-Process -Id $server.ProcessId -Force -ErrorAction SilentlyContinue
			Write-Host "Forced pid $($server.ProcessId) to close."
		}
		Start-Sleep -Milliseconds 500
		Stop-OrphanReporter
		Write-Host 'VU server stopped.'
	}
	'status' {
		$running = @(Get-VuServer)
		if ($running.Count) { foreach ($server in $running) { Write-Host "Server: pid $($server.ProcessId) $($server.CommandLine)" } }
		else { Write-Host 'Server: not running' }
		Write-Host "VU client: $(if (Test-Path -LiteralPath $VuPath) { $VuPath } else { 'not installed' })"
		Write-Host "Instance: $InstancePath"
		foreach ($file in $templateFiles) { Write-Host ("  {0,-18} {1}" -f $file, $(if (Test-Path -LiteralPath (Join-Path $InstancePath $file)) { 'present' } else { 'missing' })) }
		Write-Host ("  {0,-18} {1}" -f 'server.key', $(if (Test-KeyFile $key) { 'present' } else { 'missing' }))
		Write-Host ("  {0,-18} {1}" -f 'mods', $((Get-ModNames) -join ', '))
		Write-Host "Mod DLL in game folder: $(Test-Path -LiteralPath (Join-Path $GamePath 'dinput8.dll'))"
		if ($running.Count) {
			try {
				Write-Host "RCON serverInfo: $((Invoke-Rcon @('serverInfo') (Get-RconPassword)) -join ' | ')"
				# The live server's game password, compared with Startup.txt and never printed: a server started some other way
				# (VU's own launcher, another instance folder) may run without it.
				[string[]]$live = Invoke-Rcon @('vars.gamePassword') (Get-RconPassword)  # one array (return , words): never wrap in @()
				$want = Get-StartupValue 'vars.gamePassword'
				$verdict = if (($live.Count -lt 2 -or -not $live[1]) -and $want -eq '') { 'off, as in Startup.txt: anyone who finds the server can join' }
					elseif ($live.Count -lt 2 -or -not $live[1]) { 'NONE: anyone who finds the server can join; stop it' }
					elseif ($live[1] -ceq $want) { "set ($($want.Length) characters, as in Startup.txt)" }
					else { 'set, but not the one in Startup.txt (started from another instance?)' }
				Write-Host "Game password on the live server: $verdict"
			}
			catch { Write-Host "RCON: $($_.Exception.Message)" }
		}
	}
	'bots' {
		$modJson = Join-Path $InstancePath 'Admin\Mods\fun-bots\mod.json'
		if (-not (Test-Path -LiteralPath $modJson)) { throw "fun-bots is not unpacked: $modJson does not exist (docs/TOGETHER.md, 'Bots')." }
		if ((Get-ModNames) -contains 'fun-bots') { Write-Host 'fun-bots is already in ModList.txt.'; break }
		$modList = Join-Path $InstancePath 'Admin\ModList.txt'
		$lines = @(Get-ModNames) + 'fun-bots'
		[IO.File]::WriteAllText($modList, (($lines -join "`r`n") + "`r`n"), (New-Object Text.UTF8Encoding($false)))
		Write-Host "ModList.txt now loads: $($lines -join ', '). Restart the server to load it."
	}
	'mod' {
		if (-not $Words -or $Words.Count -ne 1 -or $Words[0] -notmatch '^[A-Za-z0-9_-]+$') { throw 'Usage: server\vu-server.ps1 mod <folder name under server\mods>' }
		$name = $Words[0]
		$source = Join-Path $PSScriptRoot "mods\$name"
		if (-not (Test-Path -LiteralPath (Join-Path $source 'mod.json'))) { throw "No server\mods\$name\mod.json in the repository." }
		$destination = Join-Path $InstancePath "Admin\Mods\$name"
		if (Test-Path -LiteralPath $destination) { Remove-Item -LiteralPath $destination -Recurse -Force }
		Copy-Item -LiteralPath $source -Destination $destination -Recurse
		$names = @(Get-ModNames)
		if ($names -notcontains $name) {
			$modList = Join-Path $InstancePath 'Admin\ModList.txt'
			$names += $name
			[IO.File]::WriteAllText($modList, (($names -join "`r`n") + "`r`n"), (New-Object Text.UTF8Encoding($false)))
		}
		Write-Host "Copied $name into $destination; ModList.txt loads: $($names -join ', '). Restart the server (or rcon modList.ReloadExtensions)."
	}
	'squad' {
		# M1 (docs/MULTIPLAYER.md): the VR players together on one team, fun-bots only on the other. fun-bots 3.6 does it with its own
		# settings: BotTeam 2 moves a human who picks the bots' team back (BotSpawner:OnTeamChange), and increment_with_players with
		# SpawnInBothTeams false kills any bot on the players' team and keeps <bots> + 2 a further player on the other. Its RCON settings
		# are not saved (SettingsManager:Apply without persist), so this runs after each start. 'squad off': fun-bots' own defaults.
		if (-not ((Get-ModNames) -contains 'fun-bots')) { throw 'fun-bots is not in ModList.txt (server\vu-server.ps1 bots, docs/TOGETHER.md "Bots").' }
		$off = $Words -and $Words[0] -eq 'off'
		$bots = 8
		if ($Words -and -not $off -and -not [int]::TryParse($Words[0], [ref]$bots)) { throw 'Usage: server\vu-server.ps1 squad [<bots, 8>] | off' }
		$password = Get-RconPassword
		$bad = if ($off) {
			Set-FunBots ([ordered]@{ SpawnMode = 'balanced_teams'; SpawnInBothTeams = 'true'; BotTeam = '0'; InitNumberOfBots = '20'; NewBotsPerNewPlayer = '1.6' }) $password
		} else { Set-Squad $bots $password }
		if ($bad) { Write-Host "fun-bots refused: $bad"; exit 1 }
		if ($off) { Write-Host 'fun-bots back to its defaults (bots in both teams, balanced).' }
		else { Write-Host "Squad against bots: players on US (team 1), $(if ($bots -le $squadBots) { "$bots bots on RU (team 2) and 2 more a further player" } else { "$bots bots shared out over both teams" }). A player already on RU switches team once." }
	}
	'difficulty' {
		$file = Get-BotLevelFile
		if (-not $Words -or -not $Words.Count) {
			$was = if (Test-Path -LiteralPath $file) { "$(Get-Content -LiteralPath $file -Raw)".Trim() } else { '' }
			Write-Host $(if ($was) { "The bots' difficulty: $was (set again after a mod reload)." } else { "No bot difficulty set: fun-bots as it is (its own, or the squad's)." })
			break
		}
		if (-not ((Get-ModNames) -contains 'fun-bots')) { throw 'fun-bots is not in ModList.txt (server\vu-server.ps1 bots, docs/TOGETHER.md "Bots").' }
		$level = $Words[0].ToLowerInvariant()
		$bad = Set-BotLevel $level (Get-RconPassword)
		if ($bad) { Write-Host "fun-bots refused: $bad"; exit 1 }
		[IO.File]::WriteAllText($file, $level, (New-Object Text.UTF8Encoding($false)))
		Write-Host "The bots' difficulty: $level ($((Get-BotLevels)[$level].Count) fun-bots settings set)."
	}
	'game' {
		$game = Get-Game
		if ($Words -and $Words[0] -eq 'ports') {
			[string[]]$ports = if ($Words.Count -eq 2 -and $Words[1] -eq 'usual') { $usualPorts } else { $Words | Select-Object -Skip 1 }
			$problem = Get-PortsProblem $ports
			if ($problem) { throw "Nothing changed: $problem." }
			if (@(Get-VuServer).Count) { throw 'Stop the server first: its ports are set when it starts.' }
			$game.GamePort, $game.VuPort, $game.AdminPort = $ports | ForEach-Object { [int]$_ }
			Save-Game $game
			Write-Host "From the next start: UDP $($game.GamePort) and $($game.VuPort) (forward both for players outside your network), admin TCP $($game.AdminPort) on this PC only."
			break
		}
		$asked = @{}; $round = $false
		for ($i = 0; $i -lt @($Words).Count -and $Words; $i++) {
			$word = $Words[$i].ToLowerInvariant()
			if ($word -eq 'round') { $round = $true; continue }
			if ($word -notin 'map', 'mode', 'tickets', 'bots' -or $i + 1 -ge $Words.Count) { throw 'Usage: server\vu-server.ps1 game [map <level>] [mode <mode>] [tickets <25-400>] [bots <0-120>] [round]' }
			$asked[$word] = $Words[++$i]
		}
		foreach ($word in 'map', 'mode') { if ($asked.ContainsKey($word) -and $asked[$word] -notmatch '^[A-Za-z0-9_]+$') { throw "Not a $word's name: $($asked[$word])" } }
		$n = 0
		if ($asked.ContainsKey('tickets') -and (-not [int]::TryParse($asked.tickets, [ref]$n) -or $n -lt 25 -or $n -gt 400)) { throw 'The tickets are 25 to 400 (percent of the mode''s own).' }
		if ($asked.ContainsKey('bots') -and (-not [int]::TryParse($asked.bots, [ref]$n) -or $n -lt 0 -or $n -gt $mostBots)) { throw "The bots are 0 to $mostBots." }
		if ($asked.ContainsKey('map') -or $asked.ContainsKey('mode')) {
			if ($asked.map) { $game.Map = $asked.map }
			$known = @(Get-BotModes $game.Map)
			if ($asked.map -and -not $known.Count -and (Test-Path -LiteralPath (Join-Path $InstancePath 'Admin\Mods\fun-bots\mapfiles'))) { throw "fun-bots has no paths on '$($asked.map)': nothing changed." }
			$mode = Select-Mode $asked.mode $game.Mode $known
			if (-not $mode) { throw "fun-bots has no paths for $($asked.mode) on $($game.Map) (it has: $($known -join ', ')): nothing changed." }
			$game.Mode = $mode
			[IO.File]::WriteAllText((Join-Path $InstancePath 'Admin\MapList.txt'), "$($game.Map) $($game.Mode) $($game.Rounds)`r`n", (New-Object Text.UTF8Encoding($false)))
		}
		if ($asked.tickets) { $game.Tickets = [int]$asked.tickets }
		if ($asked.bots) { $game.Bots = [int]$asked.bots }
		if ($asked.tickets -or $asked.bots) { Save-Game $game }
		$line = "$($game.Map) $($game.Mode), tickets $($game.Tickets)%, $($game.Bots) bots"
		if (-not $asked.Count -and -not $round) { Write-Host "The game: $line"; break }
		if (-not @(Get-VuServer).Count) { Write-Host "From the next start: $line"; break }
		$password = Get-RconPassword
		if ($asked.map -or $asked.mode) {
			Invoke-Checked @('mapList.clear') $password
			Invoke-Checked @('mapList.add', $game.Map, $game.Mode, "$($game.Rounds)") $password
			Invoke-Checked @('mapList.setNextMapIndex', '0') $password
		}
		if ($asked.tickets) { Invoke-Checked @('vars.gameModeCounter', "$($game.Tickets)") $password }
		$more = ''
		if ($asked.bots -and (Get-ModNames) -contains 'fun-bots') {
			# (fun-bots reads the number of places as a level loads: raised now, the last bots come with the next round)
			$places = 0; [void][int]::TryParse("$(@(Invoke-Rcon @('vars.maxPlayers') $password | ForEach-Object { $_ })[1])", [ref]$places)
			if ($places -lt (Get-Room $game.Bots)) { $more = ' (all of them from the next round)' }
			$bad = Set-Squad $game.Bots $password
			if ($bad) { Write-Host "fun-bots refused: $bad"; exit 1 }
		}
		if ($round) { Invoke-Checked @('mapList.runNextRound') $password; Write-Host "New round: $line" }
		elseif ($asked.map -or $asked.mode -or $asked.tickets) { Write-Host "From the next round: $line" }
		else { Write-Host "Set: $line$more" }
	}
	'rcon' {
		if (-not $Words -or -not $Words.Count) { throw 'Usage: server\vu-server.ps1 rcon <command> [<argument> ...]' }
		$password = Get-RconPassword
		(Invoke-Rcon $Words $password) -join ' '
		# A mod reload resets fun-bots' settings (#66, #113): the remembered difficulty again once it has loaded.
		$file = Get-BotLevelFile
		if ($Words[0] -eq 'modList.ReloadExtensions' -and (Test-Path -LiteralPath $file)) {
			$level = "$(Get-Content -LiteralPath $file -Raw)".Trim()
			if ($level) {
				Start-Sleep -Seconds 15
				$bad = Set-BotLevel $level $password
				Write-Host $(if ($bad) { "The bots' difficulty ($level) not set again: $bad" } else { "The bots' difficulty ($level) set again after the reload." })
			}
		}
	}
	'directory' {
		# The VR directory's heartbeat (docs/MULTIPLAYER.md): bfvr-sync told over RCON where to send it. The file is the host's, in the
		# instance's Admin folder (never the repository); its token is made once here and never printed. A server listed "open" must
		# run without vars.gamePassword (anyone with its GUID may join); "invite" keeps the password and needs the host's link.
		if ($Words -and $Words[0] -eq 'off') { (Invoke-Rcon @('bfvr.sync', 'directory', 'off') (Get-RconPassword)) -join ' '; break }
		$file = Join-Path $InstancePath 'Admin\bfvr-directory.txt'
		if (-not (Test-Path -LiteralPath $file)) {
			$text = "# The VR directory (docs/MULTIPLAYER.md): where this server says it is up. Never commit or share this file (the token).`r`n" +
				"url=http://127.0.0.1:47300`r`njoin=invite`r`nname=BF3 VR`r`n"
			[IO.File]::WriteAllText($file, $text, (New-Object Text.UTF8Encoding($false)))
			Write-Host "Made $file (url=http://127.0.0.1:47300, join=invite, name=BF3 VR): change url= to the directory's address."
		}
		$settings = @{}
		foreach ($line in [IO.File]::ReadAllLines($file)) { if ($line -match '^\s*(url|token|join|name)\s*=\s*(.*?)\s*$') { $settings[$matches[1]] = $matches[2] } }
		if (-not $settings['token']) {
			$bytes = New-Object byte[] 24
			[Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
			$settings['token'] = ([BitConverter]::ToString($bytes) -replace '-', '').ToLowerInvariant()
			[IO.File]::AppendAllText($file, "token=$($settings['token'])`r`n")
			Write-Host "A token for this server made in $file (kept there; never printed)."
		}
		$guidFile = Join-Path $InstancePath 'server-guid.txt'
		if (-not (Test-Path -LiteralPath $guidFile)) { throw "Missing ${guidFile} (start the server once and copy its GUID there)." }
		$guid = ([IO.File]::ReadAllText($guidFile).Trim() -replace '-', '')
		$join = if ($settings['join'] -eq 'open' -or (Get-StartupValue 'vars.gamePassword') -eq '') { 'open' } else { 'invite' }
		if ($join -eq 'open' -and (Get-StartupValue 'vars.gamePassword')) { throw "join=open, but $startup sets vars.gamePassword: remove it (an open server has none) or use join=invite." }
		$name = @("$($settings['name'])" -split '\s+' | Where-Object { $_ })
		(Invoke-Rcon (@('bfvr.sync', 'directory', $settings['url'], $guid, $settings['token'], $join) + $name) (Get-RconPassword)) -join ' '
	}
	'invite' {
		# The join link for invited VR players (their "Join BF3 VR.bat" takes it), written to a file in the instance folder for the
		# host to pass on privately; never printed, never in the repository.
		$guidFile = Join-Path $InstancePath 'server-guid.txt'
		if (-not (Test-Path -LiteralPath $guidFile)) { throw "Missing ${guidFile} (start the server once and copy its GUID there)." }
		$guid = ([IO.File]::ReadAllText($guidFile).Trim() -replace '-', '')
		$password = Get-StartupValue 'vars.gamePassword'
		if ($null -eq $password -or $password -notmatch '^([A-Za-z0-9]{12,})?$') { throw "vars.gamePassword in $startup is missing, short, or has characters a link can't carry." }
		$file = Join-Path $InstancePath 'invite.txt'
		$text = "BF3 VR Multiplayer: paste this into Join BF3 VR.bat (unlisted server$(if ($password) { ', password inside; share privately' })).`r`nvu://join/$guid$(if ($password) { "/$password" })`r`n"
		[IO.File]::WriteAllText($file, $text, (New-Object Text.UTF8Encoding($false)))
		Write-Host "Invite link written to $file$(if ($password) { ' (it holds the server password: send it privately, never post it)' })."
	}
	'join' {
		Assert-Safe
		$guidFile = Join-Path $InstancePath 'server-guid.txt'
		if (-not (Test-Path -LiteralPath $guidFile)) { throw "Missing ${guidFile}: copy the 32 hex digits after 'Server GUID:' from the server window into it." }
		$guid = ([IO.File]::ReadAllText($guidFile).Trim() -replace '-', '')
		if ($guid -notmatch '^[0-9a-fA-F]{32}$') { throw "$guidFile does not hold a 32-digit GUID." }
		$password = Get-StartupValue 'vars.gamePassword'
		if ($null -eq $password) { throw "No vars.gamePassword in $startup." }
		if ($password -notmatch '^[A-Za-z0-9]*$') { throw 'vars.gamePassword has characters a vu:// link may not carry; use letters and digits.' }
		if (-not @(Get-VuServer).Count) { throw 'No VU server running (server\vu-server.ps1 start).' }
		$modDll = Join-Path $GamePath 'dinput8.dll'
		if ((Test-Path -LiteralPath $modDll) -and -not $AllowModDll) {
			throw "Refused: $modDll is in the game folder and the VU client would load it (README.md, 'Safety')."
		}
		# The client starts a crash reporter, another vu.exe with -crashserver and no window (2026-11-30): not a client, and
		# CloseMainWindow cannot close it. Once its client is gone it is stopped too.
		$all = @(Get-CimInstance Win32_Process -Filter "Name = 'vu.exe'" | Where-Object { $_.CommandLine -notmatch '(^|\s)-server(\s|$)' })
		$clients = @($all | Where-Object { $_.CommandLine -notmatch '-crashserver' })
		foreach ($reporter in @($all | Where-Object { $_.CommandLine -match '-crashpid\s+(\d+)' })) {
			$null = $reporter.CommandLine -match '-crashpid\s+(\d+)'
			if (-not ($clients | Where-Object { $_.ProcessId -eq [int]$Matches[1] })) { Stop-Process -Id $reporter.ProcessId -Force -ErrorAction SilentlyContinue }
		}
		if ($clients.Count) {
			if (-not $RestartClient) { throw "The VU client is open (pid $($clients.ProcessId -join ', ')): a join link would drop the password. Close it or pass -RestartClient." }
			foreach ($client in $clients) {
				$process = Get-Process -Id $client.ProcessId -ErrorAction SilentlyContinue
				if ($process) { [void]$process.CloseMainWindow(); if (-not $process.WaitForExit(20000)) { throw "VU client pid $($client.ProcessId) did not close in 20 s." } }
			}
		}
		if ($Mod) {
			# The VR fork in together mode (docs/TOGETHER.md): its injector loads it only into a client joining a server
			# named in [together] servers of the bf3vr.ini beside it, so that list must hold this server.
			foreach ($file in 'injector.exe', 'bf3vr.dll', 'bf3vr.ini') {
				if (-not (Test-Path -LiteralPath (Join-Path $Mod $file))) { throw "Missing $file in $Mod." }
			}
			$listed = Select-String -LiteralPath (Join-Path $Mod 'bf3vr.ini') -Pattern '^\s*servers\s*=(.*)$' | Select-Object -First 1
			if (-not $listed -or ($listed.Matches[0].Groups[1].Value -replace '-', '') -notmatch $guid) { throw "bf3vr.ini in $Mod has no [together] servers line naming this server." }
			$injector = Join-Path $Mod 'injector.exe'
			$running = Get-CimInstance Win32_Process -Filter "Name = 'injector.exe'" | Where-Object { $_.ExecutablePath -eq $injector }
			if (-not $running) {
				$started = Start-Process -FilePath $injector -ArgumentList '--together' -WorkingDirectory $Mod -WindowStyle Minimized -PassThru
				Write-Host "Together injector started (pid $($started.Id)); its log: $(Join-Path $Mod 'injector-together.log')"
			}
			# Battlefield 3's graphics from the gamesettings.txt beside the mod (#65: the together launch never set them; post AA blurred
			# the headset), while no client is open (it was closed above): tools\gamesettings.ps1's GsSetProfile.
			$gs = Join-Path $PSScriptRoot '..\tools\gamesettings.ps1'
			if (-not (Test-Path -LiteralPath $gs)) { $gs = Join-Path $PSScriptRoot '..\gamesettings.ps1' }  # (in the together package)
			if (Test-Path -LiteralPath $gs) {
				. $gs
				foreach ($l in (GsSetProfile (Join-Path $Mod 'gamesettings.txt'))) { Write-Host $l }
			}
		}
		$process = Start-Process -FilePath $VuPath -ArgumentList "vu://join/$guid$(if ($password) { "/$password" })" -WorkingDirectory (Split-Path $VuPath) -PassThru
		Write-Host "VU client started (pid $($process.Id)) with a join link to $guid. Watch: server\vu-server.ps1 rcon admin.listPlayers all"
	}
}
