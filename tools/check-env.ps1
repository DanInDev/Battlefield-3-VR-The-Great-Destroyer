# Reports what an unattended run needs on this PC (docs/UNATTENDED.md). Read-only: installs and changes nothing.
#   tools\check-env.ps1
# Exit code: the number of MISSING lines (a WARN doesn't count).

. (Join-Path $PSScriptRoot 'agent\common.ps1')
$root = Get-RepoRoot
$results = New-Object System.Collections.Generic.List[object]
function Add-Result([string]$item, [string]$state, [string]$detail) { $results.Add([pscustomobject]@{ Item = $item; State = $state; Detail = $detail }) }

foreach ($tool in 'git', 'gh') {
	$c = Get-Command $tool -ErrorAction SilentlyContinue
	Add-Result $tool $(if ($c) { 'OK' } else { 'MISSING' }) $(if ($c) { $c.Source } else { '' })
}
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path $vswhere) { & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath }
Add-Result 'MSVC x86 (build.bat, the gate)' $(if ($vs) { 'OK' } else { 'MISSING' }) "$vs"
if ($vs) {
	$cmake = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
	Add-Result 'cmake + ninja (Visual Studio''s)' $(if (Test-Path $cmake) { 'OK' } else { 'MISSING' }) $cmake
}

# gh must answer for this fork: with no default it picks the original repository (upstream) by itself.
$default = "$(& gh repo set-default --view 2>$null)".Trim()
Add-Result 'gh default repository' $(if ($default -eq $script:OwnRepo) { 'OK' } else { 'MISSING' }) $(if ($default) { $default } else { "none: gh repo set-default $($script:OwnRepo)" })
& gh auth status *> $null
Add-Result 'gh signed in' $(if ($LASTEXITCODE -eq 0) { 'OK' } else { 'MISSING' }) ''
$labels = @(& gh label list -R $script:OwnRepo --limit 100 --json name --jq '.[].name' 2>$null)
foreach ($label in 'agent-ready', 'agent-blocked', 'ready-for-check', 'priority:high') {
	Add-Result "label $label" $(if ($label -in $labels) { 'OK' } else { 'MISSING' }) ''
}

$hooks = "$(& git -C $root config core.hooksPath)".Trim()
Add-Result 'git hooks (no dumps in a commit)' $(if ($hooks -eq 'tools/githooks') { 'OK' } else { 'MISSING' }) $(if ($hooks) { $hooks } else { 'git config core.hooksPath tools/githooks' })
$branch = "$(& git -C $root branch --show-current)".Trim()
$dirty = @(& git -C $root status --porcelain).Count
Add-Result 'branch / uncommitted files' $(if ($dirty) { 'WARN' } else { 'OK' }) "$branch, $dirty uncommitted"

$bf3 = 'E:\EA\Battlefield 3\bf3.exe'
Add-Result 'BF3 (campaign checks)' $(if (Test-Path $bf3) { 'OK' } else { 'WARN' }) $bf3
$vu = Join-Path $env:LOCALAPPDATA 'VeniceUnleashed\client\vu.exe'
Add-Result 'Venice Unleashed client (bench)' $(if (Test-Path $vu) { 'OK' } else { 'WARN' }) $vu
$instance = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Battlefield 3\Server'
Add-Result 'our VU server instance (bench)' $(if (Test-Path $instance) { 'OK' } else { 'WARN' }) $instance
$test = Join-Path $env:LOCALAPPDATA 'bf3vr-together'
Add-Result 'together test install (bench)' $(if (Test-Path $test) { 'OK' } else { 'WARN' }) $test
$mem = Join-Path $root 'build\bf3_mem.exe'
Add-Result 'memory image build\bf3_mem.exe (the campaign''s; tests SKIP without it)' $(if (Test-Path $mem) { 'OK' } else { 'WARN' }) ''

Add-Result 'memory image build\vu_mem.exe (VU''s client: tools\vuimagecheck.ps1)' $(if (Test-Path (Join-Path $root 'build\vu_mem.exe')) { 'OK' } else { 'WARN' }) ''

$guard = Get-AntiCheatProcesses
Add-Result 'no Battlefield 6 / EasyAntiCheat running' $(if ($guard) { 'MISSING' } else { 'OK' }) ($guard -join ', ')
$game = Get-GameProcesses
Add-Result 'BF3 / VU running now' $(if ($game) { 'WARN' } else { 'OK' }) $(if ($game) { "$($game -join ', '): the owner may be using it" } else { 'none' })

$results | Format-Table -AutoSize | Out-String -Width 200
exit @($results | Where-Object State -eq 'MISSING').Count
