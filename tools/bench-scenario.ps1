# The bench's checks written down once and run again after any change (issue #25): each file in tools\scenarios is one, played in the simulated headset
# (tools\simxr) on a client started by "tools\together-bench.ps1 start -Sim".
#
#   tools\bench-scenario.ps1 all                  every scenario, in their names' order
#   tools\bench-scenario.ps1 paddles holsters     these alone
#   tools\bench-scenario.ps1 list                 their titles
#
# A scenario is text, one thing a line, '#' starting a comment:
#   title <words>                what it shows
#   bench <action> ...           together-bench.ps1's own: bench key 4, bench set "gadgethand 1"
#   rcon <words>                 the server's; {me} is the player
#   answer <regex>               the last rcon's answer matches
#   fewer <n> <regex>            the last rcon's answer matches, and its (groups), numbers added up, are n less than in the answer or fewer before it
#   needs ini|server <regex>     bf3vr.ini, or the server's serverInfo, has it; else the scenario is skipped, and the end says so
#   sim <line>                   a line of a movement script (tools\simxr\simtrack.h); sim lines one after another are one script, played to its end;
#                                a time earlier than the line before it begins the next
#   wait <s>
#   mark                         from here on: what the logs said before no longer counts (after a wait: a line a second tells of the second before it)
#   log <s> <regex>              bf3vr.log says it within that long of the last thing done (sim, bench, rcon); a failure if it doesn't
#   never <s> <regex>            bf3vr.log doesn't say it in that long
#   simlog <s> <regex>           the same of the simulated headset's own log: the buzzes, the frames
#
# Pictures a script saves are beside the DLL (build\simbench\<name>_left.bmp): looked at by whoever runs it, checked by nothing here.
# The exit code is the checks that failed.

param([Parameter(Mandatory = $true, Position = 0, ValueFromRemainingArguments = $true)][string[]]$Names)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$bench = Join-Path $PSScriptRoot 'together-bench.ps1'
$install = Join-Path $root 'build\simbench'
$folder = Join-Path $PSScriptRoot 'scenarios'
$files = @(Get-ChildItem $folder -Filter '*.txt' | Sort-Object Name)
if ($Names[0] -eq 'list') {
	foreach ($f in $files) { '{0,-14} {1}' -f $f.BaseName, ((Select-String -LiteralPath $f.FullName -Pattern '^title\s+(.*)$' | Select-Object -First 1).Matches[0].Groups[1].Value) }
	exit 0
}
if ($Names[0] -ne 'all') {
	$files = @(foreach ($n in $Names) { $f = $files | Where-Object { $_.BaseName -eq $n }; if (-not $f) { throw "No scenario '$n' (tools\bench-scenario.ps1 list)." }; $f })
}

# A log's length now, and what it got since (the game and the runtime hold them open).
function Get-LogEnd([string]$Name) { $p = Join-Path $install $Name; if (Test-Path $p) { (Get-Item $p).Length | Out-Null; $s = [IO.File]::Open($p, 'Open', 'Read', 'ReadWrite'); try { $s.Length } finally { $s.Dispose() } } else { 0 } }
function Read-Since([string]$Name, [long]$From) {
	$s = [IO.File]::Open((Join-Path $install $Name), 'Open', 'Read', 'ReadWrite')
	try { [void]$s.Seek($From, 'Begin'); $r = New-Object IO.StreamReader($s); @($r.ReadToEnd() -split "`r?`n" | Where-Object { $_ }) } finally { $s.Dispose() }
}

$failed = 0; $checked = 0; $skipped = @()
$inv = [Globalization.CultureInfo]::InvariantCulture
$me = $null
# (the one player who is neither a bot nor the stand-in: the bench's own status line says it)
function Get-Sum($Groups) { $n = @($Groups.Keys | Where-Object { $_ -ne 0 -and $Groups[$_] -match '^\d+$' } | ForEach-Object { [int]$Groups[$_] }); if ($n.Count) { ($n | Measure-Object -Sum).Sum } }
function Get-Me { [regex]::Match("$(& $bench status -Sim)", 'player: (\S+)').Groups[1].Value }
# Alive with a gun in the hands: deployed if not, again for up to two minutes (at a round's end the deploy screen takes no click for a while, 2026-12-24).
function Confirm-Alive {
	for ($try = 0; "$(& $bench rcon -Sim bfvr.sync ammo $me)" -match 'no gun in hand'; $try++) {
		if ($try -ge 8) { throw 'Nobody alive: not deployed in two minutes.' }
		if ($try) { Start-Sleep 12 }
		try { $null = & $bench deploy -Sim } catch { }
		Start-Sleep 3
	}
}
$again = $null  # the scenario played a second time, a round having ended in its first
for ($n = 0; $n -lt $files.Count; $n++) {
	$file = $files[$n]
	$lines = @(Get-Content -LiteralPath $file.FullName | ForEach-Object { ($_ -replace '(^|\s)#.*$', '').Trim() } | Where-Object { $_ })
	$script:mark = @{ 'bf3vr.log' = (Get-LogEnd 'bf3vr.log'); 'simxr.log' = (Get-LogEnd 'simxr.log') }
	$began = $script:mark['bf3vr.log']; $failedBefore = $failed; $checkedBefore = $checked; $counted = $null
	# (Nobody alive after the one before, a round's end say: three scenarios ran with nobody alive, 2026-12-24.)
	if (-not $me) { $me = Get-Me }
	Confirm-Alive
	function Set-Mark { foreach ($n in 'bf3vr.log', 'simxr.log') { $script:mark[$n] = Get-LogEnd $n } }
	:lines for ($i = 0; $i -lt $lines.Count; $i++) {
		$word, $rest = $lines[$i] -split '\s+', 2
		switch ($word) {
			'mark' { Set-Mark }
			'title' { "== $($file.BaseName): $rest" }
			'wait' { Start-Sleep -Milliseconds ([int](1000 * [double]::Parse($rest, $inv))) }
			'bench' {
				Set-Mark
				$a = @([regex]::Matches($rest, '"([^"]*)"|(\S+)') | ForEach-Object { if ($_.Groups[1].Success) { $_.Groups[1].Value } else { $_.Groups[2].Value } })
				# (Its words an array even when there's one: a lone string splatted went letter by letter, "lyinghost 0" a line a letter, 2026-12-21.)
				$action = $a[0]
				$words = @($a | Select-Object -Skip 1)
				$null = & $bench $action -Sim @words
			}
			'rcon' {
				Set-Mark
				$words = ($rest -replace '\{me\}', $me) -split '\s+'
				$answer = "$(& $bench rcon -Sim @words)"
			}
			'needs' {
				$of, $pattern = $rest -split '\s+', 2
				$has = switch ($of) {
					'ini' { Get-Content (Join-Path $install 'bf3vr.ini') | Where-Object { $_ -notmatch '^\s*[;#]' } }
					'server' { "$(& $bench rcon -Sim serverInfo)" }
					default { throw "$($file.Name): needs ini or server, not '$of'" }
				}
				if (-not @(@($has) -match $pattern).Count) { $skipped += $file.BaseName; "  SKIP needs $rest"; break lines }
			}
			'fewer' {
				$by, $pattern = $rest -split '\s+', 2
				$sum = if ($answer -match $pattern) { Get-Sum $Matches } else { $null }
				$ok = $null -ne $counted -and $null -ne $sum -and $sum -eq $counted - [int]$by
				$counted = $sum
				$checked++; if (-not $ok) { $failed++ }
				"  $(if ($ok) { 'ok  ' } else { 'FAIL' }) fewer $rest`n         $($answer.Substring(0, [math]::Min(190, $answer.Length)))"
			}
			'answer' {
				$ok = $answer -match $rest
				$counted = if ($ok) { Get-Sum $Matches } else { $null }
				$checked++; if (-not $ok) { $failed++ }
				"  $(if ($ok) { 'ok  ' } else { 'FAIL' }) answer $rest`n         $($answer.Substring(0, [math]::Min(190, $answer.Length)))"
			}
			'sim' {
				$script = @($rest)
				$at = if ($rest -match '^([\d.]+)\s') { [double]::Parse($Matches[1], $inv) } else { 0 }
				while ($i + 1 -lt $lines.Count -and $lines[$i + 1] -match '^sim\s+((\+?)([\d.]+)\s.*)$') {
					if (-not $Matches[2] -and [double]::Parse($Matches[3], $inv) -lt $at) { break }
					$script += $Matches[1]; $i++
					if (-not $Matches[2]) { $at = [double]::Parse($Matches[3], $inv) }
				}
				Set-Mark
				$null = & $bench sim @script
			}
			{ $_ -in 'log', 'never', 'simlog' } {
				$within, $pattern = $rest -split '\s+', 2
				$name = if ($word -eq 'simlog') { 'simxr.log' } else { 'bf3vr.log' }
				$deadline = (Get-Date).AddSeconds([double]::Parse($within, $inv))
				do { $hit = Read-Since $name $script:mark[$name] | Where-Object { $_ -match $pattern } | Select-Object -First 1; if (-not $hit) { Start-Sleep -Milliseconds 200 } } while (-not $hit -and (Get-Date) -lt $deadline)
				$ok = [bool]$hit -xor ($word -eq 'never')
				$checked++; if (-not $ok) { $failed++ }
				"  $(if ($ok) { 'ok  ' } else { 'FAIL' }) $word $pattern$(if ($hit) { "`n         $($hit.Substring(0, [math]::Min(190, $hit.Length)))" })"
			}
			default { throw "$($file.Name): not understood: $($lines[$i])" }
		}
	}
	# (With another window in front the game fires nothing and takes no key: the checks failed for that, not for the mod; 2026-12-16.)
	if ($failed -gt $failedBefore -and (Read-Since 'bf3vr.log' $began | Where-Object { $_ -match "Focus: the game's window is not in front" })) {
		"  NOTE the game's window lost the front during this one (somebody at the PC?): run $($file.BaseName) again before believing the failure"
	}
	if ($failed -gt $failedBefore -and (Read-Since 'bf3vr.log' $began | Where-Object { $_ -match 'the round is over' })) {
		if ($again -ne $file.BaseName) {
			"  NOTE the round ended during this one: $($failed - $failedBefore) failed, not counted; played once more"
			$again = $file.BaseName; $failed = $failedBefore; $checked = $checkedBefore; $n--
			Start-Sleep 30
			continue
		}
		"  NOTE the round ended during this one again: run $($file.BaseName) by itself before believing the failure"
	}
}
if ($skipped) { "skipped, what they need not there: $($skipped -join ', ')" }
"$failed of $checked checks failed"
exit $failed
