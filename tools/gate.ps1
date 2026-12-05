# The gate: what must hold before any task is called done (docs/UNATTENDED.md). Ported from bf4-vr's tools\gate.ps1.
#   tools\gate.ps1            forbidden files, the 32-bit Release build warning-free, every *test program, the PowerShell tools parse
#   tools\gate.ps1 -Status    the last result and whether it still matches the sources
#   tools\gate.ps1 -Only magtest,posewiretest   run only these tests after the build (a quick look; not stamped)
# It builds into build-gate\ (git-ignored), never build\: the game may hold build\bf3vr.dll, and build\ is what the owner plays.
# The tests run from the project's folder, so the dumps and recordings they read from build\ are found (each SKIPs without them).
# Exit code 0 = green. The result is stamped in .claude\gate.json; the stop hook reads that stamp.

param([switch]$Status, [string[]]$Only, [int]$TestTimeoutSeconds = 600)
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

	# tools\gate-known.txt: tests that fail on vu/main for a reason of this PC, each with its issue. "<test> <most failures> #<issue> <why>":
	# up to that count it shows as KNOWN and passes; one failure more is red. A fixed test's line is removed in the fix's own branch.
	$known = @{}
	$knownFile = Join-Path $PSScriptRoot 'gate-known.txt'
	if (Test-Path $knownFile) {
		foreach ($line in Get-Content $knownFile) {
			if ($line -match '^\s*([A-Za-z0-9_]+)\s+(\d+)\s+(.*)$') { $known[$matches[1]] = [pscustomobject]@{ Max = [int]$matches[2]; Why = $matches[3].Trim() } }
		}
	}

	if ($script:built) {
		Step "tests ($($tests.Count) programs, from the project's folder)" {
			$problems = @()
			$logDir = Join-Path $out 'gate-tests'
			New-Item -ItemType Directory -Force $logDir | Out-Null
			foreach ($test in $tests) {
				$exe = Join-Path $out "$test.exe"
				if (-not (Test-Path $exe)) { $problems += "$test : not built"; continue }
				$log = Join-Path $logDir "$test.txt"
				$started = Get-Date
				$psi = New-Object Diagnostics.ProcessStartInfo $exe
				$psi.WorkingDirectory = $root
				$psi.UseShellExecute = $false
				$psi.RedirectStandardOutput = $true
				$psi.RedirectStandardError = $true
				$psi.Arguments = (@($testArgs[$test]) | Where-Object { $_ } | ForEach-Object { "`"$_`"" }) -join ' '
				$p = [Diagnostics.Process]::Start($psi)
				$stdout = $p.StandardOutput.ReadToEndAsync()
				$stderr = $p.StandardError.ReadToEndAsync()
				if (-not $p.WaitForExit($TestTimeoutSeconds * 1000)) {
					try { $p.Kill() } catch { }
					$problems += "$test : no end after $TestTimeoutSeconds s (killed)"
					continue
				}
				$p.WaitForExit()
				$text = $stdout.Result + $stderr.Result
				[IO.File]::WriteAllText($log, $text)
				$seconds = [int]((Get-Date) - $started).TotalSeconds
				$k = $known[$test]
				if ($p.ExitCode -ne 0 -and $k -and $p.ExitCode -le $k.Max) {
					Write-Host "      KNOWN $test : exit $($p.ExitCode) (at most $($k.Max)) $($k.Why)"
				} elseif ($p.ExitCode -ne 0) {
					$last = @($text -split "`r?`n" | Where-Object { $_.Trim() } | Select-Object -Last 2) -join ' | '
					$problems += "$test : exit $($p.ExitCode) (${seconds}s)$(if ($k) { " (known at most $($k.Max))" }) $last"
				} elseif ($k) {
					Write-Host "      $test passes now: remove its line from tools\gate-known.txt ($($k.Why))"
				}
			}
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

	# The PowerShell tests that need no game (each exits with its count of failures). The others (selftest, lifttest, weapontest ...) need
	# BF3 running and are never run here.
	if (-not $Only) {
		Step 'PowerShell tests (the VR directory, the session report)' {
			foreach ($name in 'vrdirectorytest', 'sessionreporttest') {
				$log = Join-Path $out "gate-tests\$name.txt"
				& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "$name.ps1") *> $log
				if ($LASTEXITCODE -ne 0) { "$name : exit $LASTEXITCODE, log build-gate\gate-tests\$name.txt" }
			}
		}
	}

	$result = if ($failed.Count) { 'fail' } else { 'pass' }
	if ($Only) { "GATE (only $($Only -join ', '), not stamped): $($result.ToUpper())"; Exit-Gate $failed.Count }
	New-Item -ItemType Directory -Force (Split-Path $stampPath) | Out-Null
	[pscustomobject]@{ result = $result; failed = @($failed); state = $state; time = (Get-Date).ToString('s') } |
		ConvertTo-Json | Set-Content $stampPath -Encoding UTF8
	"GATE: $($result.ToUpper())"
	Exit-Gate $failed.Count
} finally {
	$gateLock.ReleaseMutex()
	$gateLock.Dispose()
}
