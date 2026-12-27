# The start window's watch on Steam, on a newer start of the mod, and the report's verdict (tools\startwatch.ps1), offline: on made-up logs in a folder of its
# own under %TEMP% (its name with a space, brackets and an accent). Never starts Steam, the game, the EA app, SteamVR or an injector.
#   w1  the scripts parse; startwatch.ps1 holds functions alone; it's packed and looked for in the zip; both scripts load it
#   w2  Steam's log: a healthy start says nothing, a second's pause nothing; a wait not answered within 5 s is told once, again at 60 s, and its end; another
#       step's wait too; another game's never; the log growing in pieces, half a line, a new file begun, read while Steam holds it open
#   w3  a wait left from an earlier start: told when Steam takes this start's asking without beginning it; not when it begins; not after a new Steam
#   w4  WHOLE STARTS: tools\launch_vr.ps1 itself, a copy in that folder, run with stand-ins for everything it would start or ask Windows for, and a clock of
#       its own (nothing real is started, a 10-minute wait takes a second): a healthy start, Steam waiting and answered, never answered, with VDXR, a start
#       taken over (by one that started Steam again too), an injector truly stopped, one without startwatch.ps1. What the window says of each is printed
#   w5  a younger window of the launcher's found among this PC's processes (a script of that name that only sleeps), an older one and a -Check not
#   w6  the report's verdict on made-up logs: the mod in the last start or not, started since without it (each once, however Steam writes it), closed, crashed, not answering, Steam waiting or
#       not, a -Check looked past, nothing there at all
#   w7  the EA app's harmless lines: marked, others kept; the report's own section on a made-up log
#   w8  a key for what the mod presses and the game's controls have none for (tools\gamesettings.ps1 GsKeysApply): the empty place filled, a taken key not
#       taken again, an action on the mouse alone, nothing touched where nothing's missing, the same actions and keys as src\keybind.h
#   tools\startwatchtest.ps1 [-Words]   (from anywhere; -Words prints every line of the windows in w4). The exit code is the number failed.
param([switch]$Words)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$script:failed = 0
$script:checks = 0
function Check([string]$id, [bool]$ok, [string]$what) {
    $script:checks++
    if (-not $ok) { $script:failed++ }
    Write-Output ('{0} {1} {2}' -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $id, $what)
}
$utf8 = New-Object Text.UTF8Encoding $false
$inv = [Globalization.CultureInfo]::InvariantCulture
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('bf3vr startwatch [test] ' + [char]0xE9 + ' ' + $PID)
$null = [IO.Directory]::CreateDirectory($tmp)

# Steam's own lines (as its console_log.txt has them), at a time.
function Asks([datetime]$t) { '[{0}] ExecCommandLine: ""C:\Steam\steam.exe" -- steam://rungameid/1238820"' -f (Stamp $t); '[{0}] ExecuteSteamURL: "steam://rungameid/1238820"' -f (Stamp $t) }
function Stamp([datetime]$t) { $t.ToString('yyyy-MM-dd HH:mm:ss', $inv) }
function Act([datetime]$t, [int]$id, [string]$does, [int]$app = 1238820) { '[{0}] GameAction [AppID {1}, ActionID {2}] : LaunchApp {3}' -f (Stamp $t), $app, $id, $does }
function Before([datetime]$t, [int]$id) {
    foreach ($s in 'CheckShaderDepotManifest', 'RunningInstallScript', 'SynchronizingStats', 'ShowInterstitials') { Act $t $id ('changed task to {0} with ""' -f $s) }
}
function Waits([datetime]$t, [int]$id, [string]$step = 'ShowInterstitials') { Act $t $id ('waiting for user response to {0} ""' -f $step) }
function GoesOn([datetime]$t, [int]$id, [string]$step = 'ShowInterstitials') { Act $t $id ('continues with user response "{0}"' -f $step) }
function Rest([datetime]$t, [int]$id) {
    Act $t $id 'changed task to CreatingProcess with ""'
    Waits $t $id 'CreatingProcess'; GoesOn $t $id 'CreatingProcess'
    '[{0}] Game process added : AppID 1238820 ""steam2ea://launchgame/1238820?platform=steam&theme=bf3"", ProcID 11540, IP 0.0.0.0:0' -f (Stamp $t)
    Act $t $id 'changed task to Completed with ""'
}
function Game([datetime]$t, [int]$process = 888, [string]$how = 'added') { '[{0}] Game process {1} : AppID 1238820 ""C:\Program Files\Electronic Arts\EA Desktop\EA Desktop\EASteamLauncher.exe" "steam2ea://launchgame/1238820?platform=steam&source=localhost"", ProcID {2}, IP 0.0.0.0:0' -f (Stamp $t), $how, $process }

try {
    # w1
    $bad = @(); $trees = @{}
    foreach ($name in 'startwatch.ps1', 'launch_vr.ps1', 'report.ps1', 'package.ps1') {
        $k = $null; $e = $null
        $trees[$name] = [System.Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot $name), [ref]$k, [ref]$e)
        if ($e.Count) { $bad += ('{0} line {1}: {2}' -f $name, $e[0].Extent.StartLineNumber, $e[0].Message) }
    }
    $loose = @($trees['startwatch.ps1'].EndBlock.Statements | Where-Object { $_ -isnot [System.Management.Automation.Language.FunctionDefinitionAst] })
    $plain = @([IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'startwatch.ps1')) | Where-Object { $_ -gt 126 }).Count
    $text = @{}; foreach ($name in $trees.Keys) { $text[$name] = [IO.File]::ReadAllText((Join-Path $PSScriptRoot $name)) }
    $packed = $text['package.ps1'].Contains("'report.ps1', 'startwatch.ps1')") -and $text['package.ps1'].Contains("'tools/startwatch.ps1')")
    $loaded = $text['launch_vr.ps1'].Contains('. $watchScript') -and $text['report.ps1'].Contains('. $repWatch')
    Check 'w1' (-not $bad.Count -and -not $loose.Count -and -not $plain -and $packed -and $loaded) ('the scripts parse ({0}); startwatch.ps1: functions alone {1}, plain letters {2}; packed and looked for in the zip {3}; loaded by the launcher and the report {4}' -f
        $(if ($bad.Count) { $bad -join '; ' } else { 'all four' }), (-not $loose.Count), (-not $plain), $packed, $loaded)
    . (Join-Path $PSScriptRoot 'startwatch.ps1')

    # w2: the log written piece by piece, the window's look each second of a made-up clock.
    $console = Join-Path $tmp 'console_log.txt'
    $t0 = [datetime]'2026-12-19T23:00:07'
    function Put([string[]]$lines) { [IO.File]::AppendAllText($console, ($lines -join "`r`n") + "`r`n", $utf8) }
    # $script lines at seconds after the asking; what's said, each with its second.
    function Play([hashtable]$at, [int]$seconds, [bool]$vdxr = $false, [string[]]$earlier = @(), [bool]$steamRuns = $true) {
        [IO.File]::WriteAllText($console, '', $utf8)
        if ($earlier.Count) { Put $earlier }
        $watch = SteamWatchBegin $console $steamRuns $t0
        for ($s = 0; $s -le $seconds; $s++) {
            if ($at.ContainsKey($s)) { Put @(& $at[$s] $t0.AddSeconds($s)) }
            SteamWatchTake $watch @(WatchLines $watch) $t0.AddSeconds($s)
            foreach ($l in @(SteamWatchSays $watch $t0.AddSeconds($s) $vdxr)) { '{0}|{1}' -f $s, $l }
        }
        '-|' + (SteamWatchLast $watch)
    }
    function Said($out) { @($out | Where-Object { $_ -notmatch '^-\|' }) }
    function Last($out) { ([string]@($out)[-1]).Substring(2) }
    $healthy = Play @{ 0 = { param($t) Asks $t; Before $t 5; Waits $t 5; GoesOn $t 5; Rest $t 5; Game $t.AddSeconds(19) } } 90
    $slow = Play @{ 0 = { param($t) Asks $t; Before $t 5; Waits $t 5 }; 4 = { param($t) GoesOn $t 5; Rest $t 5 } } 90
    $stuck = Play @{ 0 = { param($t) Asks $t; Before $t 21 }; 1 = { param($t) Waits $t 21 } } 200
    $late = Play @{ 0 = { param($t) Asks $t; Before $t 21 }; 1 = { param($t) Waits $t 21 }; 30 = { param($t) GoesOn $t 21; Rest $t 21 } } 90
    $times = { param($out) (@(Said $out) | ForEach-Object { ($_ -split '\|')[0] } | Select-Object -Unique) -join ',' }
    Check 'w2a' (-not (Said $healthy).Count -and -not (Last $healthy) -and -not (Said $slow).Count) ('a healthy start: {0} lines said; one answered after 4 s: {1}' -f (Said $healthy).Count, (Said $slow).Count)
    Check 'w2b' ((& $times $stuck) -eq '6,61' -and @(Said $stuck).Count -eq 6 -and ($stuck -join ' ') -match 'VR Theater Screen' -and (Last $stuck) -match 'Steam was still waiting') (
        'the player''s start, the wait at second 1 and no answer: said at the seconds {0} (6 and 61), {1} lines; the last words "{2}"' -f (& $times $stuck), (Said $stuck).Count, (Last $stuck).Trim())
    Check 'w2c' ((& $times $late) -eq '6,30' -and (@(Said $late)[-1]) -match 'the start goes on by itself' -and -not (Last $late)) ('answered after 29 s: said at the seconds {0}, the last "{1}"' -f (& $times $late), (@(Said $late)[-1]))
    $eula = Play @{ 0 = { param($t) Asks $t; Waits $t 3 'ShowEula' } } 8; $cloud = Play @{ 0 = { param($t) Asks $t; Waits $t 3 'SynchronizingCloud' } } 8; $new = Play @{ 0 = { param($t) Asks $t; Waits $t 3 'SomethingNew' } } 8
    Check 'w2d' (@($eula, $cloud, $new | Where-Object { ($_ -join ' ') -match 'WAITING FOR YOUR CLICK' -and ($_ -join ' ') -notmatch 'VR Theater|only once' }).Count -eq 3 -and ($eula -join ' ') -match 'licence agreement' -and ($new -join ' ') -match 'SomethingNew') (
        'every other step''s wait is told too, without the VR page''s name: "{0}" / "{1}" / "{2}"' -f @($eula, $cloud, $new | ForEach-Object { ((@(Said $_)[0]) -split 'before it\. ')[1] }))
    $two = Play @{ 0 = { param($t) Asks $t; Waits $t 3 }; 10 = { param($t) GoesOn $t 3; Waits $t 3 'ShowLaunchOption' } } 20
    Check 'w2e' ((& $times $two) -eq '5,10,15') ('one wait answered and the next one of the same start waiting: said at the seconds {0}' -f (& $times $two))
    $other = Play @{ 0 = { param($t) Act $t 1 'waiting for user response to ShowInterstitials ""' 250820; Act $t 2 'waiting for user response to ShowInterstitials ""' 12388200 } } 90
    Check 'w2f' (-not (Said $other).Count) 'another game''s wait (SteamVR''s, a longer number''s): nothing said'
    # Half a line, a new file, and the file held open for writing as Steam does.
    [IO.File]::WriteAllText($console, "[x] an old line`r`n" * 50, $utf8)
    $watch = SteamWatchBegin $console $true $t0
    $line = (Waits $t0 7) + "`r`n"
    $hold = New-Object IO.FileStream($console, [IO.FileMode]::Append, [IO.FileAccess]::Write, [IO.FileShare]'ReadWrite, Delete')
    $b = $utf8.GetBytes($line); $hold.Write($b, 0, 40); $hold.Flush()
    SteamWatchTake $watch @(WatchLines $watch) $t0; $half = $watch.Open
    $hold.Write($b, 40, $b.Length - 40); $hold.Flush()
    SteamWatchTake $watch @(WatchLines $watch) $t0; $whole = $watch.Open
    $hold.Dispose()
    [IO.File]::WriteAllText($console, (GoesOn $t0 7) + "`r`n", $utf8)
    SteamWatchTake $watch @(WatchLines $watch) $t0; $fresh = $watch.Open
    $gone = SteamWatchBegin (Join-Path $tmp 'no\such.txt') $true $t0; SteamWatchTake $gone @(WatchLines $gone) $t0
    $none = SteamWatchBegin '' $true $t0; SteamWatchTake $none @(WatchLines $none) $t0
    Check 'w2g' (-not $half -and $whole -and $whole.Action -eq '7' -and -not $fresh -and -not $gone.Open -and -not $none.Open) 'half a line waits for its other half, read while it is held open for writing; a new, shorter file is read from its start; no log, no Steam: nothing'

    # w3
    $before = @(Asks $t0.AddMinutes(-6)) + @(Before $t0.AddMinutes(-6) 21) + @(Waits $t0.AddMinutes(-6) 21)
    $ignored = Play @{ 0 = { param($t) Asks $t } } 90 $false $before
    $begun = Play @{ 0 = { param($t) Asks $t; Before $t 23; Waits $t 23; GoesOn $t 23; Rest $t 23 } } 90 $false $before
    $again = Play @{ 0 = { param($t) Asks $t; Before $t 23; Waits $t 23 } } 90 $false $before
    $notAsked = Play @{} 90 $false $before
    $newSteam = Play @{ 0 = { param($t) Asks $t } } 90 $false (@($before) + @('[2026-12-19 22:59:00] Client version: 1797451042'))
    $off = Play @{ 3 = { param($t) '[{0}] Client version: 1797451042' -f (Stamp $t); Asks $t; Before $t 1; Waits $t 1; GoesOn $t 1; Rest $t 1 } } 90 $false $before $false
    $exited = Play @{ 0 = { param($t) Asks $t; Waits $t 21 }; 20 = { param($t) '[{0}] Client version: 1797451042' -f (Stamp $t) } } 90
    Check 'w3a' ((& $times $ignored) -eq '5,60' -and ($ignored -join ' ') -match 'has waited since 2026-12-19 22:54:07, over an earlier start') ('Steam waiting since an earlier start and not beginning this one: said at the seconds {0}; "{1}"' -f (& $times $ignored), (@(Said $ignored)[3] -replace '^\d+\|'))
    Check 'w3b' (-not (Said $begun).Count -and -not (Said $notAsked).Count -and -not (Said $newSteam).Count -and -not (Said $off).Count) ('... nothing when Steam begins this one ({0}), when it wasn''t asked ({1}), after Steam was started again ({2}) or wasn''t running ({3})' -f (Said $begun).Count, (Said $notAsked).Count, (Said $newSteam).Count, (Said $off).Count)
    Check 'w3c' ((& $times $again) -eq '5,60' -and ($again -join ' ') -match 'waiting since 2026-12-19 23:00:07') ('... and this one waiting too is told as this one''s: at the seconds {0}' -f (& $times $again))
    $oldVdxr = Play @{ 0 = { param($t) Asks $t } } 90 $true $before
    Check 'w3e' ((& $times $oldVdxr) -eq '5,60' -and (@(Said $oldVdxr)[0]) -match 'from an earlier start, most likely its page "VR Theater Screen"') ('... the same with VDXR, the earlier start perhaps with SteamVR: "{0}"' -f (@(Said $oldVdxr)[0] -replace '^\d+\|'))
    $way = @(Said $stuck | Where-Object { $_ -match '^61\|' })
    Check 'w3f' ($way.Count -eq 2 -and -not @($way | Where-Object { $_ -notmatch '(?i)exit Steam completely.*close this window.*double-click "Start BF3 VR( \(VDXR\))?\.bat"' }).Count) ('each way out names every step, Steam''s exit first: "{0}"' -f (($way -replace '^\d+\|') -join ' / '))
    Check 'w3d' ((& $times $exited) -eq '5,20' -and (@(Said $exited)[-1]) -match 'Steam was started again') ('Steam closed and started again while it waited: "{0}"' -f (@(Said $exited)[-1] -replace '^\d+\|'))

    # w4: the launcher's own script, whole, in a folder with a space, brackets and an accent; what it starts and asks Windows for stood in for by functions
    # (they go before the commands of the same names in the script it runs), the time by a clock that Start-Sleep moves.
    $mod = Join-Path $tmp 'mod'; $steam = Join-Path $tmp 'Steam'; $game = Join-Path $steam 'steamapps\common\Battlefield 3'
    foreach ($d in "$mod\build", "$mod\tools", "$steam\logs", "$steam\steamapps\common\SteamVR\bin\win64", $game) { $null = [IO.Directory]::CreateDirectory($d) }
    foreach ($f in "$mod\build\injector.exe", "$mod\build\bf3vr.dll", "$mod\build\gamesettings.txt", "$steam\steam.exe", "$game\bf3.exe", "$steam\steamapps\common\SteamVR\bin\win64\vrserver.exe", "$steam\steamapps\appmanifest_1238820.acf") { [IO.File]::WriteAllText($f, '') }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'gamesettings.ps1') (Join-Path $mod 'tools')
    [IO.File]::WriteAllText("$mod\tools\report.ps1", 'function MakeReport([string]$why, [string]$note = "") { $global:swReports += @($why); "made" }')
    [IO.File]::WriteAllText("$mod\tools\resume.ps1", 'exit 0')
    [IO.File]::WriteAllText("$mod\build\launcher_state.txt", 'played')
    $body = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'launch_vr.ps1'))
    # (Its window's title and the profile's place aside, which are this PC's, the script runs as it is.)
    $body = $body.Replace('$Host.UI.RawUI.WindowTitle = ''BF3 VR launcher''', '').Replace("([Environment]::GetFolderPath('MyDocuments'))", '$global:swRoot').Replace("([Environment]::GetFolderPath('LocalApplicationData'))", '$global:swRoot').Replace('& powershell -NoProfile', '& Resumed -NoProfile')
    [IO.File]::WriteAllText("$mod\tools\launch_vr.ps1", $body, $utf8)
    $null = [IO.Directory]::CreateDirectory((Join-Path $tmp 'Battlefield 3\settings'))
    [IO.File]::WriteAllText((Join-Path $tmp 'Battlefield 3\settings\PROF_SAVE_profile'), "GstRender.FullscreenEnabled 0`r`n")
    $global:swRoot = $tmp
    # One start: $at the second after the injector's own start => what happens then; back: the window's lines, its exit code, how long it ran.
    function Start-Pretended([hashtable]$at, [switch]$Vdxr, [switch]$NoWatch, [string[]]$earlier = @()) {
        $watchCopy = "$mod\tools\startwatch.ps1"
        if ($NoWatch) { Remove-Item -LiteralPath $watchCopy -ErrorAction SilentlyContinue } else { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'startwatch.ps1') $watchCopy -Force }
        foreach ($f in 'bf3vr.log', 'injector.log', 'launch.log') { Remove-Item -LiteralPath "$mod\build\$f" -ErrorAction SilentlyContinue }
        [IO.File]::WriteAllText("$steam\logs\console_log.txt", (($earlier + '') -join "`r`n"), $utf8)
        $global:swReports = @(); $global:swLines = New-Object System.Collections.Generic.List[string]; $global:swStarted = @()
        $global:swClock = Get-Date '2026-12-19T23:00:00'; $global:swInject = $null; $global:swExit = $null; $global:swBf3 = $false; $global:swOther = $false; $global:swYounger = $false; $global:swSince = $null; $global:swAt = $at
        $global:swLog = "$steam\logs\console_log.txt"; $global:swBuild = "$mod\build"; $global:swSteam = $steam; $global:swDone = @{}
        & {
            function Get-Date { param($Format) if ($Format) { $global:swClock.ToString($Format) } else { $global:swClock } }
            function Happen {
                if ($null -eq $global:swSince) { return }
                foreach ($s in @($global:swAt.Keys | Sort-Object)) {
                    if (-not $global:swDone[$s] -and ($global:swClock - $global:swSince).TotalSeconds -ge $s) { $global:swDone[$s] = $true; $null = & $global:swAt[$s] $global:swClock }
                }
            }
            function Start-Sleep { param([double]$Seconds, [int]$Milliseconds) $global:swClock = $global:swClock.AddSeconds($Seconds).AddMilliseconds($Milliseconds); Happen }
            function Write-Host { param($Object) $global:swLines.Add([string]$Object) }
            function Read-Host { param($Prompt) $global:swLines.Add("<$Prompt>") ; '' }
            function Unblock-File { process {} }
            function Get-NetAdapter {} ; function Get-PnpDevice {}
            function Get-CimInstance { if ($global:swYounger -and $args[0] -eq 'Win32_Process') { New-Object PSObject -Property @{ ProcessId = 702; CommandLine = 'powershell -File "C:\mod\tools\launch_vr.ps1"'; CreationDate = $global:swClock } } }
            function Resumed { $global:LASTEXITCODE = 0 }
            function Get-ItemProperty { param($Path) if ("$Path" -eq 'HKCU:\Software\Valve\Steam') { New-Object PSObject -Property @{ SteamPath = $global:swSteam } } }
            function Stop-Process { param($Id, [switch]$Force) if ($Id -eq 700) { $global:swExit = -1 } }
            function Get-Process {
                param($Name, $Id)
                if ($Id -eq $PID) { return (New-Object PSObject -Property @{ StartTime = $global:swClock.AddMinutes(-1) }) }
                foreach ($n in $Name) {
                    if ($n -in 'steam', 'vrserver', 'vrcompositor' -and -not ($Vdxr -and $n -ne 'steam')) { New-Object PSObject -Property @{ Id = 5; ProcessName = $n; StartTime = $global:swClock } }
                    if ($n -eq 'bf3' -and $global:swBf3) { New-Object PSObject -Property @{ Id = 900; ProcessName = $n; HasExited = $false; Handle = 1 } }
                    if ($n -eq 'injector' -and $global:swOther) { New-Object PSObject -Property @{ Id = 701; ProcessName = $n; Path = "$global:swBuild\injector.exe"; HasExited = $false } }
                }
            }
            function Start-Process {
                param($FilePath, $ArgumentList, $WorkingDirectory, $WindowStyle, [switch]$PassThru)
                $global:swStarted += "$FilePath"
                if ("$FilePath" -like '*injector.exe') {
                    $global:swSince = $global:swClock
                    $global:swInject = New-Object PSObject -Property @{ Id = 700; Handle = 1 }
                    $global:swInject | Add-Member ScriptProperty HasExited { $null -ne $global:swExit }
                    $global:swInject | Add-Member ScriptProperty ExitCode { $global:swExit }
                    return $global:swInject
                }
                if ("$FilePath" -eq 'powershell.exe') { return (New-Object PSObject -Property @{ Id = 9; PriorityClass = '' }) }
                Happen
            }
            $ErrorActionPreference = 'Continue'
            $params = @{}; if ($Vdxr) { $params.VDXR = $true }
            & "$mod\tools\launch_vr.ps1" @params
        } | Out-Null
        New-Object PSObject -Property @{ Lines = @($global:swLines); Exit = $global:LASTEXITCODE; Reports = @($global:swReports); Started = @($global:swStarted); Seconds = $(if ($global:swSince) { [int]($global:swClock - $global:swSince).TotalSeconds } else { -1 })
                                         Log = [IO.File]::ReadAllText("$mod\build\launcher.log"); Prev = $(if ([IO.File]::Exists("$mod\build\launcher.prev.log")) { [IO.File]::ReadAllText("$mod\build\launcher.prev.log") } else { '' }) }
    }
    function global:swPut([string[]]$lines) { [IO.File]::AppendAllText($global:swLog, ($lines -join "`r`n") + "`r`n") }
    function global:swIn([datetime]$t) { $f = "$global:swBuild\bf3vr.log"; [IO.File]::WriteAllText($f, "[{0:HH:mm:ss}.000] bf3vr loaded (x86 build)`r`n" -f $t); [IO.File]::SetLastWriteTime($f, $t.AddSeconds(1)) }
    function Show([string]$name, $run) { if ($Words) { Write-Output "---- $name (exit $($run.Exit), $($run.Seconds) s after the injector's start)"; $run.Lines | ForEach-Object { Write-Output "    $_" } } }
    $newLines = 'STEAM IS WAITING|Steam is still waiting|Steam has its answer|Steam was started again|newer start of the mod took over|Steam was still waiting'
    $vdxrThere = [bool]([Environment]::GetEnvironmentVariable('ProgramW6432')) -and [IO.File]::Exists((Join-Path $env:ProgramW6432 'Virtual Desktop Streamer\OpenXR\virtualdesktop-openxr-32.json'))

    $go = { param($t) $global:swBf3 = $true }
    $fine = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Before $t 5) + @(Waits $t 5) + @(GoesOn $t 5) + @(Rest $t 5)) }; 20 = $go; 24 = { param($t) swIn $t } }
    Show 'a healthy start' $fine
    $without = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Before $t 5) + @(Waits $t 5) + @(GoesOn $t 5) + @(Rest $t 5)) }; 20 = $go; 24 = { param($t) swIn $t } } -NoWatch
    Check 'w4a' ($fine.Exit -eq 0 -and ($fine.Lines -join "`n") -match 'The mod is in\.' -and -not @($fine.Lines | Where-Object { $_ -match $newLines -or $_ -match 'Something went wrong' }).Count -and
                 ($fine.Lines -join "`n") -ceq ($without.Lines -join "`n") -and $fine.Started.Count -eq 3) (
        'a healthy start of the whole launcher: exit {0}, no word of Steam; line for line ({1}) what it says without startwatch.ps1: {2}; started (stand-ins): {3}' -f
        $fine.Exit, $fine.Lines.Count, (($fine.Lines -join "`n") -ceq ($without.Lines -join "`n")), (($fine.Started | ForEach-Object { $_ -replace '^.*\\', '' }) -join ', '))

    $answered = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Before $t 21) + @(Waits $t 21)) }; 590 = { param($t) swPut (@(GoesOn $t 21) + @(Rest $t 21)) }; 640 = $go; 645 = { param($t) swIn $t } }
    Show 'Steam waits, answered after 590 s, the game 50 s later' $answered
    $a = $answered.Lines -join "`n"
    Check 'w4b' ($answered.Exit -eq 0 -and $a -match '(?s)STEAM IS WAITING.*Steam is still waiting.*Steam has its answer.*The mod is in\.' -and [regex]::Matches($a, 'STEAM IS WAITING').Count -eq 1 -and $answered.Seconds -gt 640) (
        'Steam waiting, answered shortly before the window''s 10 minutes are over: told once, once more, its answer said, and the window waits on: the mod in after {0} s, exit {1}' -f $answered.Seconds, $answered.Exit)

    $never = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Before $t 21) + @(Waits $t 21)) } }
    Show 'Steam waits and is never answered' $never
    $n = $never.Lines -join "`n"
    Check 'w4c' ($never.Exit -eq 1 -and $n -match 'didn''t start within 10 minutes\..*Steam was still waiting for your click' -and $never.Reports.Count -eq 1 -and $never.Seconds -ge 600 -and $never.Seconds -le 610) (
        'never answered: the window stops after {0} s as before, its last words naming Steam''s message; one report' -f $never.Seconds)

    $old = @(Asks ([datetime]'2026-12-19T22:54:00')) + @(Before ([datetime]'2026-12-19T22:54:00') 21) + @(Waits ([datetime]'2026-12-19T22:54:00') 21)
    $second = Start-Pretended @{ 0 = { param($t) swPut (Asks $t) }; 40 = { param($t) swPut (@(GoesOn $t 21) + @(Rest $t 21)) }; 60 = $go; 64 = { param($t) swIn $t } } -earlier $old
    Show 'a second start while Steam still waits over the first' $second
    Check 'w4d' ($second.Exit -eq 0 -and ($second.Lines -join "`n") -match '(?s)STEAM IS WAITING.*has waited since 2026-12-19 22:54:00.*Steam has its answer.*The mod is in\.') 'a second start that Steam takes no notice of, waiting over the first: told all the same'

    if ($vdxrThere) {
        $vd = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Waits $t 21)) }; 100 = { param($t) swPut (@(GoesOn $t 21) + @(Rest $t 21)) }; 120 = $go; 124 = { param($t) swIn $t } } -Vdxr
        Show 'Steam waits, with VDXR' $vd
        $v = ($vd.Lines | Where-Object { $_ -match 'STEAM IS|Where to look|still waiting|close this window' }) -join "`n"
        Check 'w4e' ($vd.Exit -eq 0 -and $v -match 'STEAM IS WAITING' -and $v -match 'Start BF3 VR \(VDXR\)\.bat" again' -and $v -notmatch 'SteamVR|VR Theater') 'with VDXR: no word of SteamVR or its page, and its own start file named'
    } else { Write-Output 'SKIP w4e with VDXR: Virtual Desktop''s runtime isn''t on this PC' }

    # Taken over: the injector stopped with -1, another one of the mod's a moment later; the newer window has turned the logs over.
    $over = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Rest $t 5)) }; 33 = {
            param($t)
            Move-Item -LiteralPath "$global:swBuild\launcher.log" "$global:swBuild\launcher.prev.log" -Force
            [IO.File]::WriteAllText("$global:swBuild\launcher.log", "BF3 VR launcher, the newer one`r`n"); $global:swExit = -1 }; 35 = { param($t) $global:swOther = $true } }
    Show 'taken over by a newer start' $over
    $o = $over.Lines -join "`n"
    Check 'w4f' ($over.Exit -eq 0 -and $o -match 'A newer start of the mod took over from this one' -and $o -notmatch 'antivirus|injector stopped|exit code' -and -not $over.Reports.Count -and
                 $over.Log -notmatch 'took over' -and $over.Prev -match 'took over') (
        'a newer start took over: "{0}"; no word of an antivirus or an exit code, no report over the newer start''s; written into this start''s own log (launcher.prev.log by then): {1}' -f
        (@($over.Lines | Where-Object { $_ -match 'took over' })[0]), ($over.Prev -match 'took over' -and $over.Log -notmatch 'took over'))

    # The player exits Steam as told, leaves the window open and double-clicks again: the new window starts Steam, and only later stops this one's injector.
    $both = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Before $t 21) + @(Waits $t 21)) }; 70 = { param($t) $global:swYounger = $true; swPut ('[{0}] Client version: 1797451042' -f (Stamp $t)) }; 130 = { $global:swExit = -1 } }
    Show 'Steam exited, and started again by a newer start' $both
    $alone = Start-Pretended @{ 0 = { param($t) swPut (@(Asks $t) + @(Before $t 21) + @(Waits $t 21)) }; 70 = { param($t) swPut ('[{0}] Client version: 1797451042' -f (Stamp $t)) } }
    Check 'w4h' ($both.Exit -eq 0 -and ($both.Lines -join "`n") -match '(?s)Steam is still waiting.*newer start of the mod took over' -and ($both.Lines -join "`n") -notmatch 'Steam was started again|antivirus' -and ($alone.Lines -join "`n") -match 'Steam was started again') (
        'Steam started again by a newer start: the first window asks for no third one, and says it was taken over after {0} s; started again with no newer window there: said as before' -f $both.Seconds)

    $killed = Start-Pretended @{ 10 = { param($t) $global:swExit = -1 } }
    Show 'the injector stopped by something else' $killed
    $died = Start-Pretended @{ 10 = { param($t) $global:swOther = $true; $global:swExit = 1; [IO.File]::WriteAllText("$global:swBuild\injector.log", "[23:00:10] OpenProcess failed (87). Try running as administrator.`r`n"); [IO.File]::SetLastWriteTime("$global:swBuild\injector.log", $t) } }
    Check 'w4g' ($killed.Exit -eq 1 -and ($killed.Lines -join "`n") -match 'The mod''s injector stopped before the mod was in \(exit code -1\)\. Close Battlefield 3 .* If your antivirus stopped' -and $killed.Reports.Count -eq 1 -and
                 $died.Exit -eq 1 -and ($died.Lines -join "`n") -match 'injector stopped before the mod was in \(exit code 1\): OpenProcess failed') 'no newer start there: what it said before, antivirus and all; an injector that ended by itself (exit code 1): its own words as before'
    foreach ($n in 'swPut', 'swIn') { Remove-Item "function:global:$n" -ErrorAction SilentlyContinue }

    # w5: a script named launch_vr.ps1 that only sleeps.
    $null = [IO.Directory]::CreateDirectory((Join-Path $tmp 'other'))
    $sleeper = Join-Path $tmp 'other\launch_vr.ps1'
    [IO.File]::WriteAllText($sleeper, "param([switch]`$Check)`r`nStart-Sleep 60", $utf8)
    function Sleeper([string]$more) { Start-Process powershell.exe -WindowStyle Hidden -PassThru -ArgumentList ('-NoProfile -ExecutionPolicy Bypass -File "{0}"{1}' -f $sleeper, $more) }
    $mine = (Get-Process -Id $PID).StartTime
    $was = YoungerLauncher $PID $mine
    $p = Sleeper ' -Check'
    try { Start-Sleep -Milliseconds 700; $checkOnly = YoungerLauncher $PID $mine } finally { if (-not $p.HasExited) { $p.Kill() } }
    $p = Sleeper ''
    try { Start-Sleep -Milliseconds 700; $younger = YoungerLauncher $PID $mine; $older = YoungerLauncher $PID (Get-Date).AddMinutes(1) } finally { if (-not $p.HasExited) { $p.Kill() } }
    if ($was) { Write-Output 'SKIP w5 a start of the mod is running on this PC right now' } else {
    Check 'w5' ($younger -and -not $older -and -not $checkOnly) ('a younger window of the launcher''s: found {0}; an older one: {1}; one that only checks (-Check): {2}' -f $younger, $older, $checkOnly) }

    # w6: the verdict.
    $b = Join-Path $tmp 'verdict'; $null = [IO.Directory]::CreateDirectory($b)
    $steamLog = Join-Path $b 'console.txt'
    function Files([string]$launcher, [string]$modLog, $modWritten, [string[]]$steamLines, [string]$prev = '') {
        foreach ($f in 'launcher.log', 'launcher.prev.log', 'bf3vr.log', 'console.txt') { Remove-Item -LiteralPath (Join-Path $b $f) -ErrorAction SilentlyContinue }
        if ($launcher) { [IO.File]::WriteAllText("$b\launcher.log", $launcher, (New-Object Text.UTF8Encoding $true)) }
        if ($prev) { [IO.File]::WriteAllText("$b\launcher.prev.log", $prev, (New-Object Text.UTF8Encoding $true)) }
        if ($modLog) { [IO.File]::WriteAllText("$b\bf3vr.log", $modLog, $utf8); [IO.File]::SetLastWriteTime("$b\bf3vr.log", [datetime]$modWritten) }
        if ($steamLines) { [IO.File]::WriteAllText($steamLog, ($steamLines -join "`r`n") + "`r`n", $utf8) }
    }
    function Verdict([string]$now, [bool]$steamRuns = $true, [bool]$gameRuns = $false, $crashes = @(), $from = [datetime]'2026-12-12') {
        @(StartVerdict @{ Build = $b; SteamLog = $steamLog; SteamRuns = $steamRuns; GameRuns = $gameRuns; Crashes = $crashes; CrashesFrom = $from; Now = [datetime]$now })
    }
    function Told([string]$id, $v, [string[]]$want, [string[]]$not = @()) {
        $all = $v -join "`n"
        $missing = @($want | Where-Object { $all -notmatch $_ }); $extra = @($not | Where-Object { $all -match $_ })
        Check $id (-not $missing.Count -and -not $extra.Count) ((($v | ForEach-Object { $_.Trim() }) -join ' | ') + $(if ($missing.Count) { '  MISSING: ' + ($missing -join ' ; ') } else { '' }) + $(if ($extra.Count) { '  NOT WANTED: ' + ($extra -join ' ; ') } else { '' }))
    }
    function Head([string]$t, [string]$with = 'no options') { "BF3 VR launcher, started $t with: $with`r`n" }
    # The player's own evening: the mod in at 22:46, five starts without it, then Steam waiting over the last start.
    $modLog = "[22:46:27.932] bf3vr loaded (x86 build)`r`n[22:53:40.728] Exit: the game is closing`r`n"
    $evening = @(22, 24, 26, 27, 28 | ForEach-Object { Game ([datetime]'2026-12-19T22:30:37').AddMinutes($_) (1000 + $_) })
    Files ((Head '2026-12-19 23:12:00') + "[23:12:03] The mod is waiting for the game.`r`n") $modLog '2026-12-19T22:53:40' (@(Game ([datetime]'2026-12-19T22:46:22')) + $evening + @(Asks ([datetime]'2026-12-19T23:06:35')) + @(Waits ([datetime]'2026-12-19T23:06:36') 23) + @(Asks ([datetime]'2026-12-19T23:12:03')))
    Told 'w6a' (Verdict '2026-12-19T23:12:27') @('NOT IN IT: Battlefield 3 hadn''t come', 'last game with the mod in it: 2026-12-19 22:46:27', 'without the mod in it, 5 times, the last at 2026-12-19 22:58:37', 'closed normally', 'STEAM WAITS FOR AN ANSWER since 2026-12-19 23:06:36 \(ShowInterstitials, most likely "VR Theater Screen"\)') @('CRASHED')
    Told 'w6b' (Verdict '2026-12-19T23:12:27' $false) @('Steam waited for an answer .* at 2026-12-19 23:06:36', 'isn''t running now') @('STEAM WAITS')
    # Three starts within a minute as Steam wrote them (the starter before still running: "updated"), one line written twice, the mod's own game first.
    $three = @((Game ([datetime]'2026-12-19T22:46:22') 24680), (Game ([datetime]'2026-12-19T22:57:37') 21156), (Game ([datetime]'2026-12-19T22:58:18') 13700 'updated'), (Game ([datetime]'2026-12-19T22:58:19') 13700 'updated'), (Game ([datetime]'2026-12-19T22:58:37') 9788 'updated'))
    Files ((Head '2026-12-19 22:46:00') + "[22:46:28] The mod is in.`r`n") $modLog '2026-12-19T22:53:40' $three
    Told 'w6m' (Verdict '2026-12-19T23:00:00') @('THE MOD WAS IN IT', 'without the mod in it, 3 times, the last at 2026-12-19 22:58:37')
    # A good evening, past midnight.
    $healthyLog = @(Asks ([datetime]'2026-12-22T21:45:02')) + @(Waits ([datetime]'2026-12-22T21:45:02') 5) + @(GoesOn ([datetime]'2026-12-22T21:45:02') 5) + @(Rest ([datetime]'2026-12-22T21:45:03') 5) + @(Game ([datetime]'2026-12-22T21:45:22'))
    Files ((Head '2026-12-22 21:44:59' '-VDXR') + "[21:45:27] The mod is in.`r`n") "[21:45:27.391] bf3vr loaded`r`n" '2026-12-23T00:47:48' $healthyLog
    Told 'w6c' (Verdict '2026-12-23T00:48:00') @('\(2026-12-22 21:44:59, "Start BF3 VR \(VDXR\)\.bat"\): THE MOD WAS IN IT \(it went into the game at 21:45:27\)', 'closed normally \(neither Windows nor the mod saw a crash\)', 'Steam waits for no answer') @('without the mod', 'NOT IN IT', 'on record')
    Told 'w6d' (Verdict '2026-12-23T00:48:00' $true $true) @('THE MOD WAS IN IT', 'is running now') @('closed normally')
    Told 'w6e' (Verdict '2026-12-23T00:48:00' $true $false @((New-Object PSObject -Property @{ Time = [datetime]'2026-12-22T20:00:00'; Id = 1000 }), (New-Object PSObject -Property @{ Time = [datetime]'2026-12-23T00:47:49'; Id = 1000 }))) @('CRASHED at 2026-12-23 00:47:49 \(Windows') @('closed normally', '20:00:00')
    Told 'w6f' (Verdict '2026-12-23T00:48:00' $true $false @((New-Object PSObject -Property @{ Time = [datetime]'2026-12-23T00:47:49'; Id = 1002 }))) @('STOPPED ANSWERING and was closed at 2026-12-23 00:47:49') @('closed normally', 'CRASHED')
    Told 'w6g' (Verdict '2026-12-23T00:48:00' $true $false @() $null) @('closed normally \(the mod saw no crash; Windows'' records couldn''t be read\)')
    Files ((Head '2026-12-22 21:50:00' '-Check') + "Check done.`r`n") "[21:45:27.391] bf3vr loaded`r`n[21:46:00.100] CRASH? C0000005 at bf3.exe+1234, reading 00000010 (thread 12)`r`n[21:46:00.101] CRASH? stack: 1`r`n" '2026-12-22T21:46:00' $healthyLog (Head '2026-12-22 21:44:59')
    Told 'w6h' (Verdict '2026-12-22T21:51:00') @('last start \(2026-12-22 21:44:59, "Start BF3 VR\.bat"\): THE MOD WAS IN IT', 'CRASHED at 21:46:00 with the mod in it') @('closed normally')
    Files ((Head '2026-12-22 21:44:59') + "[21:45:20] Battlefield 3 closed again after 9 s, before the mod was in (its exit code: 0xC0000005).`r`n") '' $null $healthyLog
    Told 'w6i' (Verdict '2026-12-22T21:51:00') @('NOT IN IT: Battlefield 3 closed again before the mod went in', 'in no game yet') @('closed normally')
    Files ((Head '2026-12-21 20:00:00') + "[20:00:27] The mod is in.`r`n") "[21:45:27.391] bf3vr loaded`r`n" '2026-12-22T22:47:48' $healthyLog
    Told 'w6l' (Verdict '2026-12-22T22:48:00') @('last game with the mod in it: 2026-12-22 21:45:27 \(no start of the launcher''s on record for it\)') @('2026-12-21')
    Files '' '' $null $null
    Told 'w6j' (Verdict '2026-12-22T21:51:00') @('No start with the launcher and no game with the mod', 'Steam waits for no answer') @('closed normally', 'CRASHED')
    # A start's time written in another country's way (the launcher writes it with Windows' own settings), read under the same.
    $culture = [Threading.Thread]::CurrentThread.CurrentCulture
    $ways = @()
    try {
        foreach ($c in 'fi-FI', 'th-TH', 'fr-FR', 'ar-SA') {
            [Threading.Thread]::CurrentThread.CurrentCulture = [Globalization.CultureInfo]::GetCultureInfo($c)
            Files ((Head ('{0:yyyy-MM-dd HH:mm:ss}' -f [datetime]'2026-12-22T21:44:59')) + "x`r`n") "[21:45:27.391] bf3vr loaded`r`n" '2026-12-22T22:47:48' $healthyLog
            $v = (Verdict '2026-12-22T22:48:00') -join "`n"
            $ways += '{0} {1}' -f $c, $(if ($v -match 'last start \(2026-12-22 21:44:59' -and $v -match 'WAS IN IT') { 'right' } else { 'WRONG: ' + $v })
        }
    } finally { [Threading.Thread]::CurrentThread.CurrentCulture = $culture }
    Check 'w6k' (-not @($ways | Where-Object { $_ -match 'WRONG' }).Count) ('the start''s time under Windows of other countries: ' + ($ways -join ', '))

    # w7: the EA app's lines, by the report's own section.
    $k = $null; $e = $null
    . (Join-Path $PSScriptRoot 'report.ps1')
    $script:repNames = @(); $script:repLines = New-Object System.Collections.Generic.List[string]
    $ea = Join-Path $tmp 'Electronic Arts\EA Desktop\Logs'; $null = [IO.Directory]::CreateDirectory($ea)
    $eaLines = New-Object System.Collections.Generic.List[string]
    $eaLines.Add("1`t[2026-12-19T21:55:32.000Z]`tERROR`t(eax)`tGame launch error: [9] (LaunchFailed)")
    for ($i = 0; $i -lt 30; $i++) {
        $eaLines.Add("6`t[2026-12-19T21:55:32.978Z]`tERROR`t(eax::getProtocolAppPath)`tEAXboxLauncher.dll app not found at path [C:\EA\EAXboxLauncher.dll]")
        $eaLines.Add("6`t[2026-12-19T21:55:32.978Z]`tERROR`t(eax::x)`tXbox Launcher Plugin path could not be resolved from execution path")
        $eaLines.Add("6`t[2026-12-19T21:55:32.979Z]`tERROR`t(eax::y)`tFailed to update registry keys, this may cause launch issues if there was a recent update which erased any of these keys")
    }
    [IO.File]::WriteAllLines((Join-Path $ea 'EADesktop.log'), $eaLines, $utf8)
    $call = $trees['report.ps1'].FindAll({ param($n) $n -is [System.Management.Automation.Language.CommandAst] -and $n.GetCommandName() -eq 'RepTry' -and $n.CommandElements[-1].Extent.Text -eq "'the EA app''s logs'" }, $true) | Select-Object -First 1
    $section = $call.CommandElements[1].Extent.Text.Trim('{', '}').Replace("([Environment]::GetFolderPath('LocalApplicationData'))", '$tmp').Replace('$env:ProgramData', '$tmp')
    RepTry ([scriptblock]::Create($section)) 'the EA app''s logs'
    $out = @($script:repLines)
    $mark = @($out | Where-Object { $_ -match '^  \(Harmless, left out here' })
    Check 'w7a' ($mark.Count -eq 1 -and $mark[0] -match '"EAXboxLauncher\.dll app not found" 30 times' -and $mark[0] -match '"Failed to update registry keys" 30 times' -and $mark[0] -match '"Xbox Launcher Plugin path could not be resolved" 30 times' -and
                 @($out | Where-Object { $_ -match 'Game launch error: \[9\]' }).Count -eq 1 -and $out.Count -eq 3) ('90 harmless lines after a real error: {0} lines in the report, the real one there; "{1}"' -f $out.Count, ([string]$mark[0]).Trim())
    # The verdict's lines through the report's privacy filter: nothing of them taken for a code.
    Files ((Head '2026-12-19 23:12:00') + "x`r`n") $modLog '2026-12-19T22:53:40' (@($evening) + @(Waits ([datetime]'2026-12-19T23:06:36') 23))
    $v = Verdict '2026-12-19T23:12:27'
    $changed = @($v | Where-Object { (RepPrivate $_) -cne $_ })
    $order = $text['report.ps1'].IndexOf("RepSection 'In short'") -gt 0 -and $text['report.ps1'].IndexOf("RepSection 'In short'") -lt $text['report.ps1'].IndexOf("RepSection 'The mod'")
    Check 'w7b' (-not $changed.Count -and $order) ('the verdict comes first in the report and passes its privacy filter unchanged ({0} of {1} lines changed)' -f $changed.Count, $v.Count)

    . (Join-Path $PSScriptRoot 'gamesettings.ps1')
    function KeyLines([string]$action, [int]$slot, [int]$button, [int]$type = 0, [string]$end = "`n") {
        (@("axis 0", "button $button", "negate 0", "type $type") | ForEach-Object { "GstKeyBinding.infantry.$action.$slot.$_$end" }) -join ''
    }
    # (as the player's report has them: walking on the number pad, use on Up, reload on J, no key for crouch, crouch while held and prone)
    $head = "GstInput.MouseSensitivity 1`n" + (KeyLines 'ConceptCrawl' 0 11 2); $tail = "GstRender.FullscreenEnabled 0`n"
    $kept = (KeyLines 'ConceptInteract' 0 200) + (KeyLines 'ConceptJump' 0 75) + (KeyLines 'ConceptReload' 0 36)
    $theirs = $head + (KeyLines 'ConceptCrouch' 0 255) + (KeyLines 'ConceptCrouchOnHold' 0 0) + $kept + (KeyLines 'ConceptProne' 0 255) + $tail
    $r = GsKeysApply $theirs; $again = GsKeysApply $r[0]
    $right = $head + (KeyLines 'ConceptCrouch' 0 45) + (KeyLines 'ConceptCrouchOnHold' 0 29) + $kept + (KeyLines 'ConceptProne' 0 44) + $tail
    Check 'w8a' ($r[0] -ceq $right -and ($r[1] -join ', ') -eq 'crouch (X), prone (Z), crouch while held (Left Ctrl)' -and -not $again[1].Count -and $again[0] -ceq $right) (
        'no key for crouch and prone: set {0}; every other line as it was; a second start sets nothing more' -f ($r[1] -join ', '))
    $taken = (KeyLines 'ConceptMeleeAttack' 0 44 0 "`r`n") + (KeyLines 'ConceptInteract' 0 3 1 "`r`n") + (KeyLines 'ConceptProne' 0 255 0 "`r`n") + (KeyLines 'ConceptReload' 0 210 0 "`r`n")
    $r = GsKeysApply $taken
    $right = (KeyLines 'ConceptMeleeAttack' 0 44 0 "`r`n") + (KeyLines 'ConceptInteract' 0 3 1 "`r`n") + (KeyLines 'ConceptInteract' 1 18 0 "`r`n") + (KeyLines 'ConceptProne' 0 22 0 "`r`n") +
             (KeyLines 'ConceptReload' 0 210 0 "`r`n") + (KeyLines 'ConceptReload' 1 19 0 "`r`n")
    Check 'w8b' ($r[0] -ceq $right) ('prone with Z taken, use on the mouse alone, reload on Insert (the mod''s own key): set {0}' -f ($r[1] -join ', '))
    $full = (KeyLines 'ConceptCrouch' 0 45) + (KeyLines 'ConceptProne' 0 82); $none = "GstRender.FullscreenEnabled 1`n"
    Check 'w8c' ((GsKeysApply $full)[0] -ceq $full -and -not (GsKeysApply $full)[1].Count -and (GsKeysApply $none)[0] -ceq $none -and -not (GsKeysApply $none)[1].Count) (
        'nothing touched with a key for each, nor in a file with no key bindings')
    # (getting into a vehicle, an action beside use on foot: on use's key where the game itself has both, else a spare letter)
    $both = GsKeysApply ((KeyLines 'ConceptInteract' 0 18) + (KeyLines 'ConceptChangeVehicle' 0 255)); $moved = GsKeysApply ((KeyLines 'ConceptInteract' 0 200) + (KeyLines 'ConceptChangeVehicle' 0 255))
    $lost = GsKeysApply ((KeyLines 'ConceptInteract' 0 255) + (KeyLines 'ConceptChangeVehicle' 0 18)); $other = GsKeysApply ((KeyLines 'ConceptMeleeAttack' 0 18) + (KeyLines 'ConceptInteract' 0 255) + (KeyLines 'ConceptChangeVehicle' 0 255))
    Check 'w8e' ($both[0] -ceq ((KeyLines 'ConceptInteract' 0 18) + (KeyLines 'ConceptChangeVehicle' 0 18)) -and $moved[0] -ceq ((KeyLines 'ConceptInteract' 0 200) + (KeyLines 'ConceptChangeVehicle' 0 18)) -and
                 $lost[0] -ceq ((KeyLines 'ConceptInteract' 0 18) + (KeyLines 'ConceptChangeVehicle' 0 18)) -and $other[0] -ceq ((KeyLines 'ConceptMeleeAttack' 0 18) + (KeyLines 'ConceptInteract' 0 22) + (KeyLines 'ConceptChangeVehicle' 0 22))) (
        'no key for vehicles: {0} beside use on E, {1} beside use on Up; no key for use: {2} beside the vehicles'' E; neither, with E taken: {3}' -f ($both[1] -join ', '), ($moved[1] -join ', '), ($lost[1] -join ', '), ($other[1] -join ', '))
    $source = [IO.File]::ReadAllText((Join-Path $root 'src\keybind.h'))
    $off = @($gsKeys | Where-Object { $source -notmatch ('\{"' + $_[0] + '", -1, 0x' + $_[1].ToString('X2') + ', "' + [regex]::Escape($_[2]) + '"\}') -or -not $gsKeyNames.ContainsKey($_[1]) })
    Check 'w8d' (-not $off.Count -and -not @($gsSpare | Where-Object { -not (GsSendable $_) -or -not $gsKeyNames.ContainsKey($_) }).Count) ('the actions and keys are src\keybind.h''s ({0} of {1} differ)' -f $off.Count, $gsKeys.Count)
} catch {
    Check 'w0' $false ('the checks themselves failed: {0} ({1})' -f $_.Exception.Message, ($_.ScriptStackTrace -replace "`r?`n", ' < '))
} finally {
    Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
}
Write-Output ('{0} checks, {1} failed' -f $script:checks, $script:failed)
Write-Output 'DONE'
exit $script:failed
