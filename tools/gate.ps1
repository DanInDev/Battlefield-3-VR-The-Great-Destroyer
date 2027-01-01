# The gate: what must hold before any task is called done (docs/UNATTENDED.md). Ported from bf4-vr's tools\gate.ps1.
#   tools\gate.ps1            forbidden files, the 32-bit Release build warning-free, the *test programs something changed for, the PowerShell tools parse
#   tools\gate.ps1 -All       every *test program, changed or not: before a release and after merging the original mod's updates
#   tools\gate.ps1 -Status    the last result and whether it still matches the sources
#   tools\gate.ps1 -Only magtest,posewiretest   run only these tests after the build (a quick look; not stamped)
# It builds into build-gate\ (git-ignored), never build\: the game may hold build\bf3vr.dll, and build\ is what the owner plays.
# The tests run from the project's folder, so the dumps and recordings they read from build\ are found (each SKIPs without them).
# Exit code 0 = green. The result is stamped in .claude\gate.json; the stop hook reads that stamp.

param([switch]$Status, [switch]$All, [string[]]$Only, [int]$TestTimeoutSeconds = 600)
# (powershell -File passes "a,b" as one string: split it, or -Only ran no test at all and said PASS; the review of #27, 2026-12-02)
$Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })

. (Join-Path $PSScriptRoot 'agent\common.ps1')
$root = Get-RepoRoot
$stampPath = Get-GateStampPath $root

if ($Status) {
	if (-not (Test-Path $stampPath)) { 'gate: never run'; exit 1 }
	$stamp = Get-Content $stampPath -Raw | ConvertFrom-Json
	$fresh = $stamp.state -eq (Get-SourceState $root)
	"gate: $($stamp.result) at $($stamp.time), " + $(if ($fresh) { 'matches the sources' } else { 'STALE: sources changed since' })
	if ($stamp.failed) { "failed: $($stamp.failed -join '; ')" }
	exit $(if ($fresh -and $stamp.result -eq 'pass') { 0 } else { 1 })
}

# One gate at a time on this PC, whichever checkout or copy it runs in (issue #52): the tests' timing checks have wide margins (m320test 20 takes
# 1.55 us a frame against its 20), but four gates at once (the run's verifiers each run one) made it 21.5 us, and recoilruntest 21e failed alongside.
# A second gate waits for the first (said once). The lock is let go at every way out, by the finally round the gate's body below: its end, an
# error, Ctrl+C or a stop (run in an open PowerShell window, CLAUDE.md's loop, the thread lives on and a lock not let go held every later gate for its
# 30 minutes: the reviews of #52). Only a killed process leaves it abandoned, which the next gate simply takes. Global\: every logon session on the
# PC (a scheduled task's, another user's), not only this one.
$gateLock = New-Object System.Threading.Mutex($false, 'Global\bf3vr-gate')
$haveLock = $false
try { $haveLock = $gateLock.WaitOne(0) } catch [System.Threading.AbandonedMutexException] { $haveLock = $true }
if (-not $haveLock) {
	Write-Host 'GATE: another gate is running on this PC: waiting for it (one at a time, so its timing checks have the PC to themselves)'
	try { $haveLock = $gateLock.WaitOne([TimeSpan]::FromMinutes(30)) } catch [System.Threading.AbandonedMutexException] { $haveLock = $true }
	if (-not $haveLock) { Write-Host 'GATE: FAIL (another gate held the PC for 30 minutes)'; exit 1 }
}
# Every way out of the gate from here (its end, -Only, a test not known, an error, Ctrl+C or a stop in an open window) goes through the finally
# below, which lets the lock go: PowerShell runs it on exit, on a throw and on a stop alike (the third review of #52: a stop in an open window,
# whose thread lives on, kept the lock otherwise).
function Exit-Gate([int]$code) { exit $code }

try {

	$failed = New-Object System.Collections.Generic.List[string]
	function Step([string]$name, [scriptblock]$body) {
		$started = Get-Date
		# (An error thrown inside a step, as the build's vcvars or vswhere can: that step's FAIL, never the gate's end with its lock held.)
		$problem = try { & $body } catch { "error: $($_.Exception.Message)" }
		$seconds = [int]((Get-Date) - $started).TotalSeconds
		if ($problem) { "FAIL  $name (${seconds}s)"; $problem | ForEach-Object { "      $_" }; $failed.Add($name) }
		else { "PASS  $name (${seconds}s)" }
	}

	$out = Join-Path $root 'build-gate'
	$state = Get-SourceState $root  # taken before the run: a change made while it runs makes the stamp stale, not green

	Step 'no dumps, executables, game files, screenshots, logs or server secrets' {
		Get-ForbiddenFiles $root | Select-Object -First 10
	}

	$script:built = $false
	Step 'build x86 Release (build-gate), warning-free' {
		try { Enter-VsX86 } catch { return "$_" }
		if (-not (Test-Path (Join-Path $out 'build.ninja'))) {
			$config = & cmake -S $root -B $out -G Ninja -DCMAKE_BUILD_TYPE=Release 2>&1 | ForEach-Object { "$_" }
			if ($LASTEXITCODE -ne 0) { return @($config | Select-Object -Last 8) + "cmake configure: exit code $LASTEXITCODE" }
		}
		$output = & cmake --build $out 2>&1 | ForEach-Object { "$_" }
		$output | Set-Content (Join-Path $out 'gate-build.txt') -Encoding UTF8
		if ($LASTEXITCODE -ne 0) {
			return @($output | Select-String -Pattern '\berror\b' | Select-Object -First 8 | ForEach-Object { $_.Line.Trim() }) + "exit code $LASTEXITCODE (build-gate\gate-build.txt)"
		}
		$script:built = $true
		# Ninja shows a file's warnings only when it compiles that file: a warning stays caught on the run that brings it in.
		$output | Select-String -Pattern '\bwarning\s+[A-Z]+\d+' | Select-Object -First 8 | ForEach-Object { $_.Line.Trim() }
	}

	# Every program CMakeLists.txt names *test is a test that exits with its count of failures. Left out: xrtest (makes an OpenXR
	# instance: a runtime's diagnostic, not a test) and playtest (plays the reload sounds out loud).
	$notTests = @('xrtest', 'playtest')
	$tests = @([regex]::Matches((Get-Content (Join-Path $root 'CMakeLists.txt') -Raw), 'add_executable\(([A-Za-z0-9_]+test)\b') |
		ForEach-Object { $_.Groups[1].Value } | Where-Object { $_ -notin $notTests } | Select-Object -Unique)
	if ($Only) {
		$unknown = @($Only | Where-Object { $_ -notin $tests })
		if ($unknown) { Write-Host "GATE: no such test: $($unknown -join ', ')"; Exit-Gate 1 }
		$tests = @($tests | Where-Object { $_ -in $Only })
	}
	$testArgs = @{ buildinfotest = @("build-gate\bf3vr.dll") }
	# (72 pictures a second, answers one late: what counts. -All adds 40 and 90 and how it was before, eight minutes of it; deskguntest's the same way.)
	if (-not $All) { $testArgs.guntopstest = $testArgs.deskguntest = @('quick') }

	# tools\gate-known.txt: tests that fail on dev for a reason of this PC, each with its issue. "<test> <most failures> #<issue> <why>":
	# up to that count it shows as KNOWN and passes; one failure more is red. A fixed test's line is removed in the fix's own branch.
	$known = @{}
	$knownFile = Join-Path $PSScriptRoot 'gate-known.txt'
	if (Test-Path $knownFile) {
		foreach ($line in Get-Content $knownFile) {
			if ($line -match '^\s*([A-Za-z0-9_]+)\s+(\d+)\s+(.*)$') { $known[$matches[1]] = [pscustomobject]@{ Max = [int]$matches[2]; Why = $matches[3].Trim() } }
		}
	}

	# A test whose program and files are as they were when it last passed isn't run again (-All: every one). 290 of them are the original campaign
	# mod's, and a change here seldom touches what they test. What a test reads is taken from its sources' own words, rather too much than too little.
	$passedPath = Join-Path $out 'gate-passed.json'
	$passed = @{}
	if (Test-Path $passedPath) { try { (Get-Content $passedPath -Raw | ConvertFrom-Json).PSObject.Properties | ForEach-Object { $passed[$_.Name] = $_.Value } } catch { $passed = @{} } }
	$keys = @{}

	if ($script:built) {
		. (Join-Path $PSScriptRoot 'agent\testkeys.ps1')
		$keys = Get-TestKeys $root $out $tests
		$keys.Remove('buildinfotest')  # (it reads the DLL just built: always run)
		$every = $tests.Count
		if (-not $All -and -not $Only) { $tests = @($tests | Where-Object { -not ($keys[$_] -and $passed[$_] -and $passed[$_].key -eq $keys[$_]) }) }
		Step "tests ($($tests.Count) of $every programs$(if ($tests.Count -lt $every -and -not $Only) { '; the rest unchanged since they passed' }))" {
			$problems = @()
			$logDir = Join-Path $out 'gate-tests'
			New-Item -ItemType Directory -Force $logDir | Out-Null
			# Side by side where that can't change a result: tests that neither time anything nor write a file run a few at once, those that write files
			# one after another beside them (two never share a file at one time), and those that time something alone at the end. Told by each one's source.
			$source = @{}
			foreach ($m in [regex]::Matches((Get-Content (Join-Path $root 'CMakeLists.txt') -Raw), 'add_executable\(([A-Za-z0-9_]+test)\s+(tools/\S+?\.cpp)')) { $source[$m.Groups[1].Value] = $m.Groups[2].Value }
			# Named here: minutes of simulated walking whose clock can't fail them beside others. slideguntest only prints its time; guntopstest T1 takes the
			# least of 40 turns against 1500 us. Begun first, so the short ones fill the lanes beside them.
			$beside = @('slideguntest', 'guntopstest')
			$tests = @($tests | Where-Object { $_ -in $beside }) + @($tests | Where-Object { $_ -notin $beside })
			$lane = @{}
			foreach ($test in $tests) {
				$text = if ($source[$test]) { Get-Content (Join-Path $root $source[$test]) -Raw } else { '' }
				$lane[$test] = if ($test -in $beside) { 'free' }
					elseif (-not $text -or $text -match 'loadscale\.h|steady_clock|high_resolution_clock|QueryPerformanceCounter|GetTickCount|timeGetTime|\bSleep\(|sleep_for') { 'alone' }
					elseif ($text -match 'fopen(_s)?\([^;]*"[wa]|ofstream|CreateFile|CreateProcess|CreateDirectory|create_director|MoveFile|WriteAll|remove\(|DeleteFile|CopyFile|_putenv|SetEnvironment|CreateMutex|CreateEvent|CreateNamedPipe|\bbind\(|system\(') { 'files' }
					else { 'free' }
			}
			$atOnce = [Math]::Max(1, [Math]::Min(4, [int]([Environment]::ProcessorCount / 4)))
			$run = {
				param($test)
				$exe = Join-Path $out "$test.exe"
				if (-not (Test-Path $exe)) { return $null }
				$psi = New-Object Diagnostics.ProcessStartInfo $exe
				$psi.WorkingDirectory = $root
				$psi.UseShellExecute = $false
				$psi.RedirectStandardOutput = $true
				$psi.RedirectStandardError = $true
				$psi.Arguments = (@($testArgs[$test]) | Where-Object { $_ } | ForEach-Object { "`"$_`"" }) -join ' '
				$p = [Diagnostics.Process]::Start($psi)
				[pscustomobject]@{ Test = $test; Lane = $lane[$test]; Process = $p; Out = $p.StandardOutput.ReadToEndAsync(); Err = $p.StandardError.ReadToEndAsync(); Started = Get-Date; Killed = $false }
			}
			$queue = @{}
			foreach ($l in 'free', 'files', 'alone') { $queue[$l] = New-Object Collections.Queue; $tests | Where-Object { $lane[$_] -eq $l } | ForEach-Object { $queue[$l].Enqueue($_) } }
			$running = @(); $done = @{}
			while ($queue['free'].Count + $queue['files'].Count + $queue['alone'].Count + $running.Count) {
				$start = @()
				if (-not ($running | Where-Object { $_.Lane -eq 'alone' })) {
					if ($queue['files'].Count -and -not ($running | Where-Object { $_.Lane -eq 'files' })) { $start += $queue['files'].Dequeue() }
					$room = $atOnce - @($running | Where-Object { $_.Lane -eq 'free' }).Count
					while ($room-- -gt 0 -and $queue['free'].Count) { $start += $queue['free'].Dequeue() }
					if (-not $start -and -not $running -and $queue['alone'].Count) { $start += $queue['alone'].Dequeue() }
				}
				foreach ($test in $start) {
					$one = & $run $test
					if ($one) { $running += $one } else { $problems += "$test : not built" }
				}
				if ($running) { [void]$running[0].Process.WaitForExit(15) }
				$still = @()
				foreach ($one in $running) {
					if (-not $one.Process.HasExited) {
						if (((Get-Date) - $one.Started).TotalSeconds -lt $TestTimeoutSeconds) { $still += $one; continue }
						try { $one.Process.Kill() } catch { }
						$one.Killed = $true
					}
					$one | Add-Member Seconds ([math]::Round(((Get-Date) - $one.Started).TotalSeconds, 1))
					$done[$one.Test] = $one
				}
				$running = $still
			}
			foreach ($test in $tests) {
				$one = $done[$test]
				if (-not $one) { continue }  # (not built: said above)
				if ($one.Killed) { $problems += "$test : no end after $TestTimeoutSeconds s (killed)"; continue }
				$one.Process.WaitForExit()
				$text = $one.Out.Result + $one.Err.Result
				[IO.File]::WriteAllText((Join-Path $logDir "$test.txt"), $text)
				$code = $one.Process.ExitCode
				if ($code -eq 0 -and $keys[$test]) { $passed[$test] = [pscustomobject]@{ key = $keys[$test]; seconds = $one.Seconds; lane = $one.Lane } } else { $passed.Remove($test) }
				$k = $known[$test]
				if ($code -ne 0 -and $k -and $code -le $k.Max) {
					Write-Host "      KNOWN $test : exit $code (at most $($k.Max)) $($k.Why)"
				} elseif ($code -ne 0) {
					$last = @($text -split "`r?`n" | Where-Object { $_.Trim() } | Select-Object -Last 2) -join ' | '
					$problems += "$test : exit $code ($($one.Seconds)s)$(if ($k) { " (known at most $($k.Max))" }) $last"
				} elseif ($k) {
					Write-Host "      $test passes now: remove its line from tools\gate-known.txt ($($k.Why))"
				}
			}
			[pscustomobject]$passed | ConvertTo-Json | Set-Content $passedPath -Encoding UTF8
			$slow = @($done.Values | Sort-Object Seconds -Descending | Select-Object -First 10 | ForEach-Object { "$($_.Test) $($_.Seconds)" })
			Write-Host "      slowest, seconds: $($slow -join ', ')"
			if ($problems) { $problems + "logs: build-gate\gate-tests\<test>.txt" }
		}
	}

	Step 'PowerShell tools parse' {
		$scripts = Get-ChildItem -Path (Join-Path $root 'tools'), (Join-Path $root 'server'), (Join-Path $root 'together') -Recurse -Include *.ps1 -ErrorAction SilentlyContinue
		foreach ($script in $scripts) {
			$tokens = $null; $errors = $null
			[void][Management.Automation.Language.Parser]::ParseFile($script.FullName, [ref]$tokens, [ref]$errors)
			foreach ($e in @($errors | Select-Object -First 2)) { "$($script.FullName.Substring($root.Length + 1)):$($e.Extent.StartLineNumber) $($e.Message)" }
		}
	}

	Step 'the documents agree (links, headset rows, the ranked list)' {
		$said = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'docscheck.ps1')
		if ($LASTEXITCODE -ne 0) { $said }
	}

	# The tests of the game's code once more against VU's client (build\vu_mem.exe, git-ignored; passed over without it): ten seconds.
	if (-not $Only -and $script:built) {
		Step "the game's code as VU's client has it (tools\vuimagecheck.ps1)" {
			$said = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'vuimagecheck.ps1')
			if ($LASTEXITCODE -ne 0) { $said } else { Write-Host "      $($said | Select-Object -Last 1)" }
		}
	}

	# The PowerShell tests that need no game (each exits with its count of failures). The others (selftest, lifttest, weapontest ...) need
	# BF3 running and are never run here.
	if (-not $Only) {
		Step 'PowerShell tests (the VR directory, the session report, a server start)' {
			foreach ($name in 'vrdirectorytest', 'sessionreporttest', 'vuservertest') {
				$log = Join-Path $out "gate-tests\$name.txt"
				& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "$name.ps1") *> $log
				if ($LASTEXITCODE -ne 0) { "$name : exit $LASTEXITCODE, log build-gate\gate-tests\$name.txt" }
			}
		}
	}

	$result = if ($failed.Count) { 'fail' } else { 'pass' }
	if ($Only) { "GATE (only $($Only -join ', '), not stamped): $($result.ToUpper())"; Exit-Gate $failed.Count }
	New-Item -ItemType Directory -Force (Split-Path $stampPath) | Out-Null
	[pscustomobject]@{ result = $result; failed = @($failed); state = $state; all = [bool]$All; time = (Get-Date).ToString('s') } |
		ConvertTo-Json | Set-Content $stampPath -Encoding UTF8
	"GATE: $($result.ToUpper())"
	Exit-Gate $failed.Count
} finally {
	$gateLock.ReleaseMutex()
	$gateLock.Dispose()
}
