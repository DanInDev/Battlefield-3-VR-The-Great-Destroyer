# Shared by tools\gate.ps1 and the Claude Code hooks (docs/UNATTENDED.md). Ported from bf4-vr's tools/agent.
# The root is the hook's project folder or the current folder.

$ErrorActionPreference = 'Continue'

# This fork's own GitHub repository. Issues, labels and pull requests go here, never to the original (upstream).
$script:OwnRepo = 'DanInDev/Battlefield-3-VR-The-Great-Destroyer'
$script:UpstreamOwner = 'criminalvictory'
$script:WorkBranch = 'vu/main'

function Get-RepoRoot([string]$hint) {
	foreach ($candidate in @($hint, $env:CLAUDE_PROJECT_DIR, (Get-Location).Path)) {
		if (-not $candidate -or -not (Test-Path $candidate)) { continue }
		$root = & git -C $candidate rev-parse --show-toplevel 2>$null
		if ($LASTEXITCODE -eq 0 -and $root) { return ([string]$root).Trim() }
	}
	throw 'Not inside a git repository.'
}

function Get-RunMarkerPath([string]$root) { Join-Path $root '.claude\run-active.json' }
function Get-GateStampPath([string]$root) { Join-Path $root '.claude\gate.json' }
function Test-RunActive([string]$root) { Test-Path (Get-RunMarkerPath $root) }

# Files that must never be in the repository (docs/SAFETY.md): dumps, executables, game files, screenshots, logs, the
# server's key and passwords, the join link. pictures/ and docs/img/ hold the project's own chosen pictures; src/launcher/art/ the
# launcher's (the owner's wallpaper and icon, 2026-12-06), beside launcher.rc that embeds them.
$script:ForbiddenPattern = '(?i)\.(dmp|exe|dll|pdb|gpr|i64|idb|rdc|bmp|dds|ebx|res|chunk|sb|toc|cas|cat)$|(^|/)(screenshots|dumps|survey)/|^build[^/]*/|(^|/)bf3_mem|\.log$|(^|/)(server\.key|invite\.txt)$|(^|/)Instance/|(^|/)BF3 VR report\.txt$|^(?!pictures/|docs/img/|src/launcher/art/).*\.(png|jpe?g)$'

function Get-ForbiddenFiles([string]$root) {
	$files = & git -C $root ls-files --cached --others --exclude-standard 2>$null
	@($files | Where-Object { $_ -match $script:ForbiddenPattern })
}

# One hash over every file that can change the build or the tests. It does not change when a commit is made or when
# only documents change, so a green gate stays valid across those.
function Get-SourceState([string]$root) {
	$paths = @('src', 'tools', 'injector', 'server', 'together', 'release', 'CMakeLists.txt', 'build.bat') |
		Where-Object { Test-Path (Join-Path $root $_) }
	if (-not $paths) { return 'no-sources' }
	$files = @(& git -C $root ls-files --cached --others --exclude-standard -- $paths 2>$null |
		Where-Object { Test-Path (Join-Path $root $_) -PathType Leaf } | Sort-Object)
	if (-not $files) { return 'no-sources' }
	# (The paths go to git as arguments, 200 at a time, never through a pipe: Windows PowerShell 5.1 put a byte-order mark before
	# the first path piped to --stdin-paths, even with a BOM-less $OutputEncoding; git couldn't open that file and gave no hashes
	# at all, so the state was the file names alone and an edited file stayed "matches the sources" (the review of #27,
	# 2026-12-02). A hash missing for any file is a state that never matches.)
	$hashes = @()
	for ($i = 0; $i -lt $files.Count; $i += 200) {
		$chunk = $files[$i..([math]::Min($i + 199, $files.Count - 1))]
		$hashes += @(& git -C $root hash-object -- @chunk 2>$null)
	}
	if ($hashes.Count -ne $files.Count -or @($hashes | Where-Object { $_ -notmatch '^[0-9a-f]{40}$' }).Count) {
		return "unhashed-$([guid]::NewGuid().ToString('N'))"
	}
	$text = ($files -join "`n") + "`n" + ($hashes -join "`n")
	$sha = [Security.Cryptography.SHA1]::Create()
	-join ($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text)) | ForEach-Object { $_.ToString('x2') })
}

# Battlefield 6 and EasyAntiCheat games: no game, server or reverse-engineering tool may run beside them. The EA app's own
# EACefSubProcess is not EasyAntiCheat (docs/HANDOVER.md).
function Get-AntiCheatProcesses {
	@(Get-Process | Where-Object { $_.ProcessName -match '^bf6|battlefield ?6|EasyAntiCheat|EAAntiCheat\.GameService' } |
		Select-Object -ExpandProperty ProcessName -Unique)
}

# BF3 or a Venice Unleashed client or server running now.
function Get-GameProcesses {
	@(Get-Process | Where-Object { $_.ProcessName -match '^(bf3|vu|vuclient|vuserver|venice.*)$' } |
		Select-Object -ExpandProperty ProcessName -Unique)
}

# Visual Studio's 32-bit compiler environment in this PowerShell process (what build.bat's vcvarsall x86 gives cmd).
function Enter-VsX86 {
	if ($env:VSCMD_ARG_TGT_ARCH -eq 'x86' -and (Get-Command cl.exe -ErrorAction SilentlyContinue)) { return }
	$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
	if (-not (Test-Path $vswhere)) { throw 'vswhere.exe not found: Visual Studio with "Desktop development with C++" is needed.' }
	$vs = & $vswhere -latest -products * -property installationPath
	$env:PATH = "$(Split-Path $vswhere);$env:PATH"  # vcvarsall calls vswhere itself (build.bat does the same)
	$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'
	$lines = & cmd.exe /c "`"$vcvars`" x86 >nul && set"
	if ($LASTEXITCODE -ne 0) { throw "vcvarsall x86 failed ($vcvars)." }
	foreach ($line in $lines) { if ($line -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($matches[1])" -Value $matches[2] } }
	$env:PATH = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;$env:PATH"
}
