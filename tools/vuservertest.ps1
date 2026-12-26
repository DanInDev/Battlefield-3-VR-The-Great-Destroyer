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
exit $script:failed
