# What the launcher and the player's report read of a start of the game (functions only, starts and changes nothing; dot-sourced by tools\launch_vr.ps1 and
# tools\report.ps1; tools\startwatchtest.ps1 runs them on made-up logs):
#   - Steam waiting for the player's answer. Asked for the game, Steam goes through its own steps, and before some of them it waits for "user response". On a
#     healthy start it answers itself within the same second (219 starts of 219 on one PC). It doesn't when it shows something: with SteamVR running, a game
#     without VR of its own gets Steam's page "VR Theater Screen", once. A player's start (2026-12-19) stood there, Steam took no further start until it was
#     answered, and nothing told the player. Steam's logs\console_log.txt says it, in English whatever Steam's language:
#       [2026-12-19 23:00:08] GameAction [AppID 1238820, ActionID 21] : LaunchApp waiting for user response to ShowInterstitials ""
#       [2026-12-19 23:00:09] GameAction [AppID 1238820, ActionID 21] : LaunchApp continues with user response "ShowInterstitials"
#     (A message cancelled there writes nothing: the next start's own lines, or a new Steam, end its wait.)
#   - a second start of the mod having taken over from this one.
#   - the report's verdict: the last start with the mod in it or not, how the game ended, whether Steam waits.

# --- A log's new lines ---

# The whole lines written to the log since the last look ($watch.From, moved on), at most $most bytes of them (the last ones). Steam keeps the file open: read
# shared. A file shorter than before is a new one (Steam starts another at 5 MB): from its start.
function WatchLines($watch, [long]$most = 4MB) {
    $path = [string]$watch.Path
    try {
        if (-not $path -or -not [IO.File]::Exists($path)) { return }
        $stream = New-Object IO.FileStream($path, [IO.FileMode]::Open, [IO.FileAccess]::Read, ([IO.FileShare]'ReadWrite, Delete'))
        try {
            if ($stream.Length -lt $watch.From) { $watch.From = [long]0 }
            if ($stream.Length - $watch.From -gt $most) { $watch.From = $stream.Length - $most }
            $count = [int]($stream.Length - $watch.From)
            if ($count -le 0) { return }
            $null = $stream.Seek($watch.From, [IO.SeekOrigin]::Begin)
            $bytes = New-Object byte[] $count
            $got = 0
            while ($got -lt $count) { $n = $stream.Read($bytes, $got, $count - $got); if ($n -le 0) { break }; $got += $n }
        } finally { $stream.Dispose() }
        $end = if ($got -gt 0) { [Array]::LastIndexOf($bytes, [byte]10, $got - 1) } else { -1 }
        if ($end -lt 0) { return }
        $watch.From = [long]$watch.From + $end + 1
        [Text.Encoding]::UTF8.GetString($bytes, 0, $end + 1) -split "`r?`n"
    } catch {}
}

# --- Steam waiting for an answer ---

# Open: the wait not answered yet (Action, Step, Text: Steam's own time of it, Since: from when it counts here, Old: from before this start, Said: how often
# this window told of it). Gone: how the last one told of ended ('on' or 'restarted'), for one line. Lost: one that a new Steam forgot. Games: when Steam
# started the game itself (the EA app's own starter), each time; Starter: the last one's process.
function SteamWatch([string]$path) {
    New-Object PSObject -Property @{ Path = $path; From = [long]0; Open = $null; Gone = ''; Lost = $null; WentOn = $false; Starter = ''; Games = (New-Object System.Collections.Generic.List[string]) }
}
function SteamWatchTake($watch, [string[]]$lines, [datetime]$now, [switch]$Old) {
    foreach ($line in $lines) {
        if (-not $line) { continue }
        $steamNew = $line.IndexOf('] Client version: ') -gt 0
        if (-not $steamNew -and $line.IndexOf('1238820') -lt 0) { continue }
        $open = $watch.Open
        if ($steamNew) {
            # (Steam's first line as it starts: whatever it waited for before is gone, and so is the start it held.)
            if ($open) { $watch.Lost = $open; if ($open.Said) { $watch.Gone = 'restarted' } }
            $watch.Open = $null
        } elseif ($line -match '^\[([^\]]*)\] GameAction \[AppID 1238820, ActionID (\d+)\] : (.*)$') {
            $text = $Matches[1]; $action = $Matches[2]; $does = $Matches[3]
            $said = $open -and $open.Said
            $watch.Open = $null; $watch.Lost = $null
            if ($does -match 'waiting for user response to (\w+)') {
                # (The same wait written twice stays the one it was.)
                if ($open -and $open.Action -eq $action -and $open.Step -eq $Matches[1]) { $watch.Open = $open; continue }
                $watch.Open = New-Object PSObject -Property @{ Action = $action; Step = $Matches[1]; Text = $text; Since = $now; Old = [bool]$Old; Asked = (-not $Old); Said = 0 }
            }
            if ($said) { $watch.Gone = 'on' }
        } elseif ($line -match '^\[([^\]]*)\] Game process (added|updated) : AppID 1238820 ') {
            $text = $Matches[1]; $added = $Matches[2] -eq 'added'
            # (While the starter of the game before still runs, Steam writes "updated" for the next game, with that one's own process: 30 games in a row on one PC.)
            if ($line -match 'EASteamLauncher\.exe.*, ProcID (\d+)' -and $Matches[1] -ne $watch.Starter) { $watch.Starter = $Matches[1]; $watch.Games.Add($text) }
            if (-not $added) { continue }
            if ($open -and $open.Said) { $watch.Gone = 'on' }
            $watch.Open = $null; $watch.Lost = $null
        } elseif ($open -and $open.Old -and -not $open.Asked -and -not $Old -and $line -match 'ExecuteSteamURL: "steam://(run|rungameid)/1238820\b') {
            # This start asked for the game while Steam still waits over an earlier one: it takes it only if a line of a new action follows.
            $open.Asked = $true; $open.Since = $now
        }
    }
}
# As this window is about to ask Steam for the game: what stands in its log already (a wait from before counts only while the Steam that waits still runs).
function SteamWatchBegin([string]$path, [bool]$steamRuns, [datetime]$now) {
    $watch = SteamWatch $path
    SteamWatchTake $watch @(WatchLines $watch 1MB) $now -Old
    if (-not $steamRuns) { $watch.Open = $null }
    $watch
}

# What Steam waits with, by its own name of the step. Only the one that's known is named; every other wait is told all the same. $old: a wait from an earlier
# start, which may have been one with SteamVR even if this one is with VDXR.
function SteamStepWords([string]$step, [bool]$vdxr, [bool]$old) {
    switch ($step) {
        'ShowInterstitials' {
            if ($vdxr -and $old) { 'It still shows a message of its own from an earlier start, most likely its page "VR Theater Screen" (in your Steam''s language), which it shows when the game is started while SteamVR runs.' }
            elseif ($vdxr) { 'It shows a message of its own before the game.' }
            else { 'It shows a message of its own before the game, most likely its page "VR Theater Screen" (in your Steam''s language), which it shows while SteamVR runs.' }
        }
        'ShowEula' { 'It shows a licence agreement to read and answer.' }
        'SynchronizingCloud' { 'It asks about its cloud (your saved games there and here differ, or it couldn''t reach them): read it, the choice is yours.' }
        'ShowLaunchOption' { 'It asks which way to start the game.' }
        default { 'It asks you something of its own before the game.' }
    }
}
# The lines to say now, if any: a wait of 5 s once, the other way out once it's 60 s, and one line when a wait that was told of is over. $newer says whether a
# newer window of the launcher's is open (asked only when Steam was started again: then that window did it, and a third start would only take over from it).
function SteamWatchSays($watch, [datetime]$now, [bool]$vdxr, [scriptblock]$newer = { $false }) {
    if ($watch.Gone) {
        $gone = $watch.Gone; $watch.Gone = ''
        if ($gone -eq 'on') { $watch.WentOn = $true; 'Steam has its answer: the start goes on by itself.' }
        elseif (-not (& $newer)) { ('Steam was started again, and this start of the game is gone with the old one: close this window and double-click "{0}" again.' -f $(if ($vdxr) { 'Start BF3 VR (VDXR).bat' } else { 'Start BF3 VR.bat' })) }
    }
    $open = $watch.Open
    if (-not $open -or -not $open.Asked) { return }
    $seconds = ($now - $open.Since).TotalSeconds
    if ($open.Said -eq 0 -and $seconds -ge 5) {
        $open.Said = 1
        'STEAM IS WAITING FOR YOUR CLICK, and Battlefield 3 doesn''t start before it. ' + (SteamStepWords $open.Step $vdxr $open.Old)
        if ($vdxr) { 'Where to look: Steam''s window on the monitor (perhaps behind other windows; in the headset, Virtual Desktop shows you the monitor). Click the button that goes on, not Cancel.' }
        else { 'Where to look: Steam''s window on the monitor (perhaps behind other windows), or in the headset: open SteamVR''s dashboard and Steam in it. Click the button that goes on, not Cancel.' }
        $(if ($open.Step -eq 'ShowInterstitials') { 'It comes only once. ' } else { '' }) + 'After your click the game starts by itself, through Battlelog as always (PLAY CAMPAIGN there). Don''t start it a second time, and leave this window open.'
        if ($open.Old) { ('(Steam has waited since {0}, over an earlier start, and takes no new one until it''s answered. In its log: {1}.)' -f $open.Text, $open.Step) }
        else { ('(Nothing is wrong with the mod or the game. In Steam''s log: {0}, waiting since {1}.)' -f $open.Step, $open.Text) }
    } elseif ($open.Said -eq 1 -and $seconds -ge 60) {
        $open.Said = 2
        ('Steam is still waiting for your click, {0:N0} s now. If you can''t find its message, the other way out: exit Steam completely (right-click its icon by the clock, Exit Steam), close this window, and double-click "{1}" again.' -f
            $seconds, $(if ($vdxr) { 'Start BF3 VR (VDXR).bat' } else { 'Start BF3 VR.bat' }))
        if (-not $vdxr) { 'If you use Virtual Desktop, you can play without SteamVR: exit Steam completely all the same (it takes no start while it waits), close this window, and then double-click "Start BF3 VR (VDXR).bat".' }
    }
}
# For the window's last words when the game never came: '' unless Steam still waits.
function SteamWatchLast($watch) {
    if ($watch -and $watch.Open -and $watch.Open.Said) { ' Steam was still waiting for your click on its own message (since {0}, see above).' -f $watch.Open.Text } else { '' }
}

# --- A newer start of the mod ---

# Whether a newer start took over from this one: it stops every injector of the mod's first, this one's too (Windows' exit code -1), and starts its own a moment
# later. Looked for up to 5 s: another injector of the mod's running, or another window of tools\launch_vr.ps1 younger than this one.
function TakenOver([int]$myInjector) {
    for ($look = 0; $look -lt 10; $look++) {
        if (@(RunningInjectors | Where-Object { $_.Mods -and $_.Id -ne $myInjector }).Count) { return $true }
        if (NewerWindow) { return $true }
        Start-Sleep -Milliseconds 500
    }
    $false
}
function NewerWindow {
    try { YoungerLauncher $PID (Get-Process -Id $PID -ErrorAction Stop).StartTime } catch { $false }
}
function YoungerLauncher([int]$myProcess, [datetime]$mine) {
    try {
        foreach ($p in @(Get-CimInstance Win32_Process -Filter "Name='powershell.exe' OR Name='pwsh.exe'" -ErrorAction Stop)) {
            if ($p.ProcessId -ne $myProcess -and [string]$p.CommandLine -match 'launch_vr\.ps1' -and [string]$p.CommandLine -notmatch '\s-Check\b' -and $p.CreationDate -gt $mine) { return $true }
        }
    } catch {}
    $false
}

# --- The report's verdict ---

# A file's first line and its last $most bytes, read shared; '' when it can't be read.
function WatchFirstLine([string]$path) {
    try {
        $stream = [IO.File]::Open($path, 'Open', 'Read', 'ReadWrite, Delete')
        try { [string](New-Object IO.StreamReader $stream, ([Text.Encoding]::UTF8)).ReadLine() } finally { $stream.Dispose() }
    } catch { '' }
}
function WatchEnd([string]$path, [int]$most) {
    try {
        $stream = [IO.File]::Open($path, 'Open', 'Read', 'ReadWrite, Delete')
        try {
            if ($stream.Length -gt $most) { $null = $stream.Seek(-$most, [IO.SeekOrigin]::End) }
            (New-Object IO.StreamReader $stream, ([Text.Encoding]::UTF8)).ReadToEnd()
        } finally { $stream.Dispose() }
    } catch { '' }
}
# When a line of the mod's log was written (it has the time of day alone): the last such time not after the file's last writing.
function WatchDay([string]$line, [datetime]$written) {
    if ($line -notmatch '^\W*(\d\d):(\d\d):(\d\d)') { return $null }
    $at = $written.Date.Add((New-Object TimeSpan ([int]$Matches[1]), ([int]$Matches[2]), ([int]$Matches[3])))
    if ($at -gt $written.AddSeconds(2)) { $at = $at.AddDays(-1) }
    $at
}
function WatchWhen($time) { ([datetime]$time).ToString('yyyy-MM-dd HH:mm:ss', [Globalization.CultureInfo]::InvariantCulture) }
function WatchParse([string]$text, $culture) { try { [datetime]::ParseExact($text, 'yyyy-MM-dd HH:mm:ss', $culture) } catch { $null } }

# The report's first lines. $facts: Build (the mod's build folder), SteamLog, SteamRuns, GameRuns (bf3.exe running now), Crashes (Windows' records of bf3.exe:
# Time, Id 1000 a crash, 1002 not answering any more), CrashesFrom (how far back they were read; $null: they couldn't be), Now.
function StartVerdict($facts) {
    $now = [datetime]$facts.Now
    # The last start with the launcher (its log; a -Check starts nothing: then the one before it).
    $start = $null; $startLog = ''; $startWith = ''
    foreach ($name in 'launcher.log', 'launcher.prev.log') {
        $head = WatchFirstLine (Join-Path $facts.Build $name)
        if ($head -match 'started (\d{4}-\d\d-\d\d \d\d\D\d\d\D\d\d) with: (.*)$' -and $Matches[2] -notmatch '-Check') {
            $text = $Matches[1]
            $startWith = if ($Matches[2] -match '-VDXR') { 'Start BF3 VR (VDXR).bat' } else { 'Start BF3 VR.bat' }
            $start = WatchParse $text ([Globalization.CultureInfo]::CurrentCulture)
            if ($start) { $startLog = WatchEnd (Join-Path $facts.Build $name) 256KB; break }
        }
    }
    # The last game the mod was in (its own log's first line).
    $mod = $null
    $modLog = Join-Path $facts.Build 'bf3vr.log'
    $head = WatchFirstLine $modLog
    if ($head -match 'bf3vr loaded') { try { $mod = WatchDay $head (Get-Item -LiteralPath $modLog -ErrorAction Stop).LastWriteTime } catch {} }
    # (A window waits half an hour at the most: a game later than that was started some other way, and that window's start says nothing of it.)
    if ($mod -and $start -and $mod -gt $start.AddMinutes(45)) { $start = $null }
    # Steam's own log.
    $steam = SteamWatch $facts.SteamLog
    SteamWatchTake $steam @(WatchLines $steam 6MB) $now -Old
    $games = @($steam.Games | ForEach-Object { WatchParse $_ ([Globalization.CultureInfo]::InvariantCulture) } | Where-Object { $_ })

    $modIn = $mod -and (-not $start -or $mod -ge $start.AddSeconds(-2))
    if ($start -and $modIn) { '  The last start ({0}, "{1}"): THE MOD WAS IN IT (it went into the game at {2}).' -f (WatchWhen $start), $startWith, $mod.ToString('HH:mm:ss', [Globalization.CultureInfo]::InvariantCulture) }
    elseif ($start) {
        $why = if ($startLog -match '\] REFUSED: ') { 'the game that came wasn''t the campaign''s, or couldn''t be read (REFUSED, in the launcher''s log below)' }
               elseif ($startLog -match 'closed again after') { 'Battlefield 3 closed again before the mod went in' }
               elseif ($startLog -match 'Battlefield 3 is starting \(process') { 'Battlefield 3 came, but the mod hadn''t gone into it when this report was made' }
               else { 'Battlefield 3 hadn''t come when this report was made' }
        '  The last start ({0}, "{1}"): THE MOD WAS NOT IN IT: {2}.' -f (WatchWhen $start), $startWith, $why
        if ($mod) { '  The last game with the mod in it: {0}.' -f (WatchWhen $mod) } else { '  The mod has been in no game yet (no build\bf3vr.log of one).' }
    } elseif ($mod) { '  The last game with the mod in it: {0} (no start of the launcher''s on record for it).' -f (WatchWhen $mod) }
    else { '  No start with the launcher and no game with the mod in it on record here.' }
    # Games started since any other way (15 s for the mod to go into its own).
    if ($mod) {
        $flat = @($games | Where-Object { $_ -gt $mod.AddSeconds(15) })
        if ($flat.Count) { '  After that game Steam started Battlefield 3 without the mod in it, {0}, the last at {1} (only a start through "Start BF3 VR.bat" has the mod).' -f $(if ($flat.Count -eq 1) { '1 time' } else { "$($flat.Count) times" }), (WatchWhen $flat[-1]) }
    }
    # How it ended.
    $from = if ($mod) { $mod } else { $start }
    $crashes = @($facts.Crashes | Where-Object { $_ -and $from -and $_.Time -ge $from } | Sort-Object Time)
    $own = ''
    if ($mod) {
        $lines = @((WatchEnd $modLog 256KB) -split "`r?`n" | Where-Object { $_ -match '^\[[^\]]*\] CRASH\? [0-9A-F]{8} ' })
        if ($lines.Count) { $own = ($lines[0] -replace '^\[([^\].]*).*$', '$1') }
    }
    if ($crashes.Count) {
        foreach ($c in $crashes | Select-Object -Last 3) {
            if ($c.Id -eq 1002) { '  Battlefield 3 STOPPED ANSWERING and was closed at {0} (Windows'' own record, below).' -f (WatchWhen $c.Time) }
            else { '  Battlefield 3 CRASHED at {0} (Windows'' own record, below).' -f (WatchWhen $c.Time) }
        }
    } elseif ($own) { '  Battlefield 3 CRASHED at {0} with the mod in it (the mod''s own log: its lines with CRASH?).' -f $own }
    elseif ($facts.GameRuns) { '  Battlefield 3 is running now: how it ends isn''t in this report.' }
    elseif ($mod) {
        $seen = if ($facts.CrashesFrom -and $facts.CrashesFrom -le $mod) { 'neither Windows nor the mod saw a crash' } elseif ($facts.CrashesFrom) { 'the mod saw no crash; Windows'' records weren''t read that far back' } else { 'the mod saw no crash; Windows'' records couldn''t be read' }
        '  The game with the mod in it closed normally ({0}).' -f $seen
    }
    # Steam.
    $wait = $steam.Open
    if ($wait) {
        $at = WatchParse $wait.Text ([Globalization.CultureInfo]::InvariantCulture)
        if ($at -and ($now - $at).TotalSeconds -lt 5) { $wait = $null }
    }
    if ($wait -and $facts.SteamRuns) {
        '  STEAM WAITS FOR AN ANSWER since {0} ({1}{2}): click its message, on the monitor or in SteamVR''s dashboard. It takes no other start of the game before that. (If it was cancelled there, just start again.)' -f
            $wait.Text, $wait.Step, $(if ($wait.Step -eq 'ShowInterstitials') { ', most likely "VR Theater Screen"' } else { '' })
    } elseif ($wait -or $steam.Lost) {
        if (-not $wait) { $wait = $steam.Lost }
        '  Steam waited for an answer to a message of its own at {0} ({1}), and that start never went on; Steam {2}.' -f $wait.Text, $wait.Step, $(if ($facts.SteamRuns) { 'was started again since' } else { 'isn''t running now' })
    } else { '  Steam waits for no answer.' }
}

# --- The EA app's harmless errors ---

# Lines the EA app writes as errors on PCs where everything works too (84 times each on one of them), about an Xbox part that isn't installed: players took
# them for the cause. The report names them once as harmless instead of among the errors.
function EaHarmless([string]$line) {
    if ($line -match '(EAXboxLauncher\.dll app not found|Failed to update registry keys|Xbox Launcher Plugin path could not be resolved)') { $Matches[1] } else { '' }
}
function EaHarmlessSays([string[]]$found) {
    if ($found.Count) { '  (Harmless, left out here: the EA app writes these on PCs where everything works too: {0}.)' -f (($found | Group-Object | ForEach-Object { '"{0}" {1}' -f $_.Name, $(if ($_.Count -eq 1) { '1 time' } else { "$($_.Count) times" }) }) -join ', ') }
}
