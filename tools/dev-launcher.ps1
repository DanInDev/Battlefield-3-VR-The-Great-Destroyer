# The owner's launcher kept on the dev branch (the owner, 2026-12-06: "easily bootable ... up to date with the current dev branch"): from a checkout
# of origin's dev of its own (a detached worktree beside this one, so a task branch checked out here never reaches it), each start fetches dev,
# builds what the package needs, stages the together package into %LOCALAPPDATA%\bf3vr-dev (that folder's bf3vr.ini and the live files kept: only the
# programs, scripts and templates are replaced) and opens the launcher there. The desktop shortcut "BF3 VR (dev)" runs it.
# Usage: tools\dev-launcher.ps1 [-Setup] [-NoUpdate]
#   -Setup     make the worktree (..\bf3-vr-dev at origin/dev) and the desktop shortcut, then start as below
#   -NoUpdate  start from what is staged, no fetch and no build
# Nothing while Battlefield 6 or EasyAntiCheat runs (docs/SAFETY.md). Never pushes, never touches dev itself.
param([switch]$Setup, [switch]$NoUpdate)

$ErrorActionPreference = 'Stop'
$here = Split-Path $PSScriptRoot
$stage = Join-Path $env:LOCALAPPDATA 'bf3vr-dev'

$blocked = Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -match '^(bf6|bf6event|EasyAntiCheat.*|Battlefield ?6.*)$' }
if ($blocked) { throw "Battlefield 6 or EasyAntiCheat is running ($(($blocked.ProcessName | Sort-Object -Unique) -join ', ')): close it first." }

if ($Setup) {
	$dev = Join-Path (Split-Path $here) 'bf3-vr-dev'
	if (-not (Test-Path -LiteralPath $dev)) {
		git -C $here fetch origin dev
		if ($LASTEXITCODE) { throw 'git fetch failed' }
		git -C $here worktree add --detach $dev origin/dev
		if ($LASTEXITCODE) { throw 'git worktree add failed' }
	}
	$link = Join-Path ([Environment]::GetFolderPath('Desktop')) 'BF3 VR (dev).lnk'
	$shell = New-Object -ComObject WScript.Shell
	$s = $shell.CreateShortcut($link)
	$s.TargetPath = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
	$s.Arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$(Join-Path $dev 'tools\dev-launcher.ps1')`""
	$s.WorkingDirectory = $dev
	if (Test-Path -LiteralPath (Join-Path $stage 'bf3vr_launcher.exe')) { $s.IconLocation = Join-Path $stage 'bf3vr_launcher.exe' }
	$s.Description = 'The BF3 VR launcher, built from dev'
	$s.Save()
	Write-Host "Shortcut: $link"
	& (Join-Path $dev 'tools\dev-launcher.ps1') -NoUpdate:$NoUpdate
	return
}

if (-not $NoUpdate) {
	if (git -C $here status --porcelain) { throw "$here has changes of its own: this checkout only follows origin's dev." }
	git -C $here fetch origin dev
	if ($LASTEXITCODE) { throw 'git fetch failed' }
	git -C $here checkout -q --detach FETCH_HEAD
	if ($LASTEXITCODE) { throw 'git checkout failed' }
	Write-Host "dev at $(git -C $here log -1 --format='%h %s' | Select-Object -First 1)"
	Write-Host 'Building (the first time takes a few minutes)...'
	& cmd /c "`"$(Join-Path $here 'tools\make.bat')`" bf3vr injector gamesounds bf3vr_launcher"
	if ($LASTEXITCODE) { throw 'The build failed (see above).' }
	$fresh = Join-Path $here 'build\bf3vr-dev-package'
	if (Test-Path -LiteralPath $fresh) { Remove-Item -LiteralPath $fresh -Recurse -Force }
	& (Join-Path $here 'tools\package-together.ps1') -Out $fresh | Out-Null
	if (Get-Process bf3vr_launcher -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$stage\*" }) {
		throw 'The launcher from the dev folder is open: close it, then start again.'
	}
	New-Item -ItemType Directory -Force $stage | Out-Null
	# The player's own files in the stage stay: its settings and the live files the mod writes or the player edits.
	$keep = 'bf3vr.ini', 'weapon.txt', 'depth3d.txt', 'freehands.txt', 'holsters.txt', 'pistol.txt', 'pickups.txt'
	foreach ($f in Get-ChildItem -LiteralPath $fresh -File) {
		$to = Join-Path $stage $f.Name
		if ($keep -contains $f.Name -and (Test-Path -LiteralPath $to)) { continue }
		Copy-Item -LiteralPath $f.FullName -Destination $to -Force
	}
	# The host's scripts (nothing of the player's is in there).
	if (Test-Path -LiteralPath (Join-Path $stage 'server')) { Remove-Item -LiteralPath (Join-Path $stage 'server') -Recurse -Force }
	Copy-Item -LiteralPath (Join-Path $fresh 'server') -Destination $stage -Recurse
	Remove-Item -LiteralPath $fresh -Recurse -Force
	Remove-Item -LiteralPath "$fresh.zip" -Force -ErrorAction SilentlyContinue
	Write-Host "Staged into $stage"
}

$exe = Join-Path $stage 'bf3vr_launcher.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Nothing staged yet: run without -NoUpdate." }
Start-Process -FilePath $exe -WorkingDirectory $stage
