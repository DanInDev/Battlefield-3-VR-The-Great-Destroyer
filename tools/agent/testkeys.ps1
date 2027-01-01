# What each test program depends on, as one hash a test (tools\gate.ps1 runs a test again only when its hash changed since it last passed).
# A test's hash covers: its .exe (so every header and source compiled in), and every file its own sources name in a string: a tracked file by its
# name ("skin.cpp", "bf3vr.ini"; one in tools\, or a list, *_tables.h, with what it names itself), a built program (not the DLL, linked anew at every build: only buildinfotest reads it, and the gate always runs that), a dump or recording in build\ by its folder's or file's name (told by size and time). A test that lists folders
# itself depends on all of src, server, release, together and injector. Naming too much only runs a test once more; so a name is matched anywhere.
function Get-TestKeys([string]$Root, [string]$Out, [string[]]$Tests, [switch]$Show) {
	$sha = [Security.Cryptography.SHA1]::Create()
	$hashes = @{}
	$hashFile = {
		param($path)
		if (-not $hashes.ContainsKey($path)) {
			$hashes[$path] = if ([IO.File]::Exists($path)) { [BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($path))) } else { 'none' }
		}
		$hashes[$path]
	}
	# The tracked files and the new ones not ignored, by name.
	$byName = @{}; $listed = New-Object Collections.Generic.List[string]
	foreach ($file in & git -C $Root -c core.quotepath=off ls-files --cached --others --exclude-standard) {
		$name = ($file -split '/')[-1].ToLowerInvariant()
		if (-not $byName.ContainsKey($name)) { $byName[$name] = New-Object Collections.Generic.List[string] }
		$byName[$name].Add($file)
		if ($file -match '^(src|server|release|together|injector)/') { $listed.Add($file) }
	}
	# What the game left in build\ (dumps, recordings): by name, as sizes and times. Objects and logs aren't data (a program is: the game's image, bf3_mem.exe).
	$data = @{}
	$build = Join-Path $Root 'build'
	if (Test-Path $build) {
		foreach ($item in Get-ChildItem -LiteralPath $build) {
			if ($item.PSIsContainer) {
				if ($item.Name -in 'CMakeFiles', '_deps') { continue }
				$data[$item.Name.ToLowerInvariant()] = (Get-ChildItem -LiteralPath $item.FullName -Recurse -File | Where-Object { $_.Extension -ne '.log' } | ForEach-Object { "$($_.Name):$($_.Length):$($_.LastWriteTimeUtc.Ticks)" }) -join '|'
			} elseif ($item.Extension -notin '.obj', '.pdb', '.ilk', '.lib', '.exp', '.log') { $data[$item.Name.ToLowerInvariant()] = "$($item.Length):$($item.LastWriteTimeUtc.Ticks)" }
		}
	}
	$loose = ($data.GetEnumerator() | Where-Object { $_.Key -match '\.(bin|dds|raw|dat|csv|rec)$' } | Sort-Object Key | ForEach-Object { "$($_.Key)=$($_.Value)" }) -join '|'
	# The programs' own sources in tools\, from CMakeLists.txt, and the tools\ files those include.
	$cmake = [IO.File]::ReadAllText((Join-Path $Root 'CMakeLists.txt'))
	$targets = @{}
	foreach ($m in [regex]::Matches($cmake, 'add_executable\((\w+)\s+([^)]*)\)')) { $targets[$m.Groups[1].Value] = @([regex]::Matches($m.Groups[2].Value, 'tools/[\w./-]+') | ForEach-Object { $_.Value }) }
	$words = @{}  # a tools\ file's: its strings' names, its includes, whether it lists folders
	$read = {
		param($file)
		if (-not $words.ContainsKey($file)) {
			$text = [IO.File]::ReadAllText((Join-Path $Root $file))
			$names = New-Object Collections.Generic.HashSet[string]
			foreach ($m in [regex]::Matches($text, '"((?:[^"\\\r\n]|\\.)*)"|''([\w.\\/-]+\.\w+)''')) { foreach ($part in ($m.Groups[1].Value + $m.Groups[2].Value).ToLowerInvariant() -split '[\\/\s*?<>|:;,()]+') { if ($part) { [void]$names.Add($part) } } }
			$words[$file] = @{
				Names = $names
				Includes = @([regex]::Matches($text, '(?m)^\s*#\s*include\s+"(?:\.\./tools/)?([\w./-]+)"') | ForEach-Object { "tools/$($_.Groups[1].Value)" } | Where-Object { [IO.File]::Exists((Join-Path $Root $_)) })
				Lists = $text -match 'directory_iterator|FindFirstFile|Get-ChildItem'
			}
		}
		$words[$file]
	}
	$keys = @{}
	$all = $null
	foreach ($test in $Tests) {
		$exe = Join-Path $Out "$test.exe"
		if (-not [IO.File]::Exists($exe)) { continue }
		$parts = New-Object Collections.Generic.SortedSet[string]
		[void]$parts.Add("exe " + (& $hashFile $exe))
		$todo = New-Object Collections.Queue; $seen = @{}
		foreach ($s in $targets[$test]) { $todo.Enqueue($s) }
		if (-not $todo.Count) { continue }  # (its sources not found: no key, so it always runs)
		while ($todo.Count) {
			$file = $todo.Dequeue()
			if ($seen[$file] -or -not [IO.File]::Exists((Join-Path $Root $file))) { continue }
			$seen[$file] = $true
			$w = & $read $file
			foreach ($i in $w.Includes) { $todo.Enqueue($i) }
			foreach ($name in $w.Names) {
				if ($byName.ContainsKey($name)) { foreach ($f in $byName[$name]) { [void]$parts.Add("$f " + (& $hashFile (Join-Path $Root $f))); if ($f -match '^tools/.*\.(ps1|bat|h|cpp|py)$|_tables\.h$') { $todo.Enqueue($f) } } }
				if ($name -match '\.(exe|dll)$' -and $name -notin "$test.exe", 'bf3vr.dll' -and [IO.File]::Exists((Join-Path $Out $name))) { [void]$parts.Add("built $name " + (& $hashFile (Join-Path $Out $name))) }
				if ($name -match '%.*\.(bin|dds|raw|dat|csv|rec)$|^mesh_\w*%') { [void]$parts.Add("loose $loose") }  # (a dump's name made by a format: mesh_%d_...)
				if ($data.ContainsKey($name)) { [void]$parts.Add("build $name $($data[$name])") }
			}
			if ($w.Lists) {
				if ($null -eq $all) { $all = ($listed | ForEach-Object { "$_ " + (& $hashFile (Join-Path $Root $_)) }) -join '|' }
				[void]$parts.Add("all $all")
			}
		}
		if ($Show) { $keys[$test] = @($parts); continue }  # (what it found, to look at)
		$keys[$test] = [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes(($parts -join "`n")))) -replace '-', ''
	}
	return $keys
}
