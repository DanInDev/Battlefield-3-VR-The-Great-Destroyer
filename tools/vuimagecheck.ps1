# The tests of the game's code, run against Venice Unleashed's client (build\vu_mem.exe) in place of build\bf3_mem.exe (the campaign's image, which only the
# original author has: without it they SKIP their code checks on this PC). VU's client is BF3's own image at the same place, so each address the mod rests on is
# looked at in the very program this fork runs in. Where VU has put a hook of its own over the code the check differs: tools\vuimage-known.txt says which and why.
#   tools\vuimagecheck.ps1            every *test whose source names bf3_mem.exe (built in build-gate\)
#   tools\vuimagecheck.ps1 -Build build   those in build\
# Nothing of the project is written: the tests run in build-gate\vuimage\, where the image goes by both names. Exit code: how many differ from the known list.
param([string]$Build = 'build-gate')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$image = Join-Path $root 'build\vu_mem.exe'
if (-not (Test-Path $image)) { 'SKIP: no build\vu_mem.exe (tools\dumpimage.ps1 -Process vu -Out build\vu_mem.exe, with the client running)'; exit 0 }

$place = Join-Path $root 'build-gate\vuimage'
foreach ($dir in $place, "$place\build", "$place\build-gate") { New-Item -ItemType Directory -Force $dir | Out-Null }
foreach ($copy in "$place\build\bf3_mem.exe", "$place\build\vu_mem.exe", "$place\build-gate\bf3_mem.exe", "$place\build-gate\vu_mem.exe") {
	$there = Get-Item $copy -ErrorAction SilentlyContinue
	$now = Get-Item $image
	if (-not $there -or $there.Length -ne $now.Length -or $there.LastWriteTime -ne $now.LastWriteTime) { Copy-Item $image $copy -Force }
}
# (the sources some of them read: links to the project's own folders)
foreach ($name in 'src', 'tools', 'docs', 'release', 'server', 'together', 'injector') {
	if (-not (Test-Path "$place\$name")) { New-Item -ItemType Junction -Path "$place\$name" -Target (Join-Path $root $name) | Out-Null }
}
Copy-Item (Join-Path $root 'CMakeLists.txt') $place -Force

$known = @{}
foreach ($line in Get-Content (Join-Path $PSScriptRoot 'vuimage-known.txt')) {
	if ($line -match '^\s*([A-Za-z0-9_]+test)\s+(\S+)\s+(.+)$') { $known[$matches[1]] = [pscustomobject]@{ Checks = @($matches[2] -split ','); Why = $matches[3] } }
}
$tests = @(Get-ChildItem (Join-Path $PSScriptRoot '*test.cpp') | Where-Object { Select-String -Path $_.FullName -Pattern 'bf3_mem\.exe' -Quiet } | ForEach-Object { $_.BaseName } |
	Where-Object { Test-Path (Join-Path $root "$Build\$_.exe") })
if (-not $tests) { "no test that reads the image is built in $Build\"; exit 1 }

$wrong = @(); $skipped = 0; $running = @()
$queue = New-Object Collections.Queue; $tests | ForEach-Object { $queue.Enqueue($_) }
$results = @()
while ($queue.Count -or $running.Count) {
	while ($queue.Count -and $running.Count -lt 4) {
		$test = $queue.Dequeue()
		Copy-Item (Join-Path $root "$Build\$test.exe") "$place\build-gate\$test.exe" -Force
		$psi = New-Object Diagnostics.ProcessStartInfo "$place\build-gate\$test.exe"
		$psi.WorkingDirectory = $place; $psi.UseShellExecute = $false; $psi.CreateNoWindow = $true
		$psi.RedirectStandardOutput = $true; $psi.RedirectStandardError = $true
		$p = [Diagnostics.Process]::Start($psi)
		$running += [pscustomobject]@{ Test = $test; Process = $p; Out = $p.StandardOutput.ReadToEndAsync(); Err = $p.StandardError.ReadToEndAsync(); Started = Get-Date }
	}
	[void]$running[0].Process.WaitForExit(20)
	foreach ($one in @($running | Where-Object { -not $_.Process.HasExited -and ((Get-Date) - $_.Started).TotalSeconds -gt 120 })) { $one.Process.Kill() }
	$results += @($running | Where-Object { $_.Process.HasExited })
	$running = @($running | Where-Object { -not $_.Process.HasExited })
}
foreach ($one in $results | Sort-Object Test) {
	$one.Process.WaitForExit()
	$text = $one.Out.Result + $one.Err.Result
	[IO.File]::WriteAllText("$place\$($one.Test).txt", $text)
	# (a check's name stands before or after the word: "FAIL T11 ..." or "p8   FAIL  ...", with a colon or none)
	$failed = @([regex]::Matches($text, '(?m)^\s*(?:FAIL\s+([A-Za-z]*\d+[A-Za-z0-9]*)|([A-Za-z]*\d+[A-Za-z0-9]*):?\s+FAIL)\b') | ForEach-Object { $_.Groups[1].Value + $_.Groups[2].Value } | Select-Object -Unique)
	$skipped += [regex]::Matches($text, '(?m)^.{0,8}\bSKIP\b.*bf3_mem\.exe').Count
	$allowed = @(if ($known[$one.Test]) { $known[$one.Test].Checks })
	$new = @($failed | Where-Object { $_ -notin $allowed })
	$gone = @($allowed | Where-Object { $_ -notin $failed })
	if ($new) { $wrong += "$($one.Test): $($new -join ', ') not as read in VU's client" }
	elseif ($one.Process.ExitCode -ne 0 -and $one.Process.ExitCode -ne $failed.Count) { $wrong += "$($one.Test): exit $($one.Process.ExitCode), $($failed.Count) failed checks found in its lines" }
	if ($gone) { "$($one.Test): $($gone -join ', ') passes now: take it out of tools\vuimage-known.txt" }
}
$wrong
"$($results.Count) tests against VU's client: $($wrong.Count) differ from what is known ($($known.Count) tests have checks VU's own hooks change), $skipped checks skipped; logs build-gate\vuimage\<test>.txt"
exit $wrong.Count
