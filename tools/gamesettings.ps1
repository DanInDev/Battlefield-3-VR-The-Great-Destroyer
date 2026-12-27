# Battlefield 3's own graphics settings set to the ones the mod was tuned with (2026-11-15: what works on the tuned PC is every player's
# baseline). Dot-sourced by tools\launch_vr.ps1. The values come from build\gamesettings.txt, "GstRender.Key value" a line (# for notes):
# each key found in the game's settings file (Documents\Battlefield 3\settings\PROF_SAVE_profile: plain text, "key value" a line) gets that
# value; a key not there is left to the game (said). Never the monitor's resolution, refresh rate or screen (a player's own), never a key but
# GstRender's. FullscreenEnabled 0 always, with the file or without it: the mod needs the game in a window.
$gsNever = @('GstRender.ResolutionWidth', 'GstRender.ResolutionHeight', 'GstRender.ResolutionHertz', 'GstRender.FullscreenRefreshRate',
             'GstRender.FullscreenScreen')
$gsInvariant = [Globalization.CultureInfo]::InvariantCulture
$gsSafeKeys = @('GstRender.ScreenSafeAreaWidth', 'GstRender.ScreenSafeAreaHeight')

# [window] size from the bf3vr.ini in $dir (each eye's height in stereo), 0 when there's none.
function GsWindowSize([string]$dir) {
    $ini = Join-Path $dir 'bf3vr.ini'
    if (-not [IO.File]::Exists($ini)) { return 0 }
    $section = ''
    foreach ($raw in [IO.File]::ReadAllLines($ini)) {
        $line = $raw.Trim()
        if ($line -match '^\[(.+)\]$') { $section = $matches[1].ToLowerInvariant(); continue }
        if ($section -eq 'window' -and $line -match '^size\s*=\s*([0-9]+)') { return [int]$matches[1] }
    }
    return 0
}

# The screen safe area for "auto" (2026-12-15, docs/research/hud-layout.md): in stereo the game lays its soldier HUD out against the safe
# area and pushes it further out the bigger [window] size is; at 0.95 its minimap and ammo counter fall off the picture above size ~2400.
# This keeps them ~6% of the width in from the edges (measured: 2900 at 0.70 and 2560 at 0.78 both put the counter there). The same line
# is src/hudsafe.h SafeAreaFor (hudsafetest checks the two agree).
# hudsafe: 0.825 0.00026 2400 0.60 0.95
function GsSafeArea([int]$size) {
    $s = 0.825 - 0.00026 * ($size - 2400)
    $s = [Math]::Min(0.95, [Math]::Max(0.60, $s))
    return $s.ToString('0.000000', $gsInvariant)
}

# The settings asked for, in the file's order: a list of @(key, value). $refused gets each line not taken, with why. A safe-area key's
# "auto" is worked out from [window] size in the bf3vr.ini beside the file (GsSafeArea).
function GsRead([string]$path, [ref]$refused) {
    $list = New-Object System.Collections.Generic.List[object]
    $bad = New-Object System.Collections.Generic.List[string]
    if ($path -and [IO.File]::Exists($path)) {
        $size = GsWindowSize (Split-Path -Parent $path)
        foreach ($raw in [IO.File]::ReadAllLines($path)) {
            $line = $raw.Trim()
            if (-not $line -or $line.StartsWith('#')) { continue }
            if ($line -match '^(GstRender\.[A-Za-z0-9_]+)\s+auto$' -and $gsSafeKeys -contains $matches[1]) {
                if ($size -le 0) { $bad.Add("$line (no [window] size in a bf3vr.ini beside it: left to the game)"); continue }
                $line = '{0} {1}' -f $matches[1], (GsSafeArea $size)
            }
            if ($line -notmatch '^(GstRender\.[A-Za-z0-9_]+)\s+(-?[0-9]+(\.[0-9]+)?)$') { $bad.Add("$line (not a GstRender setting and a number)"); continue }
            if ($gsNever -contains $matches[1]) { $bad.Add("$line (your monitor's own: never set)"); continue }
            $key = $matches[1]; $value = $matches[2]
            $had = $false
            for ($i = 0; $i -lt $list.Count; $i++) { if ($list[$i][0] -eq $key) { $list[$i] = @($key, $value); $had = $true } }  # (the last line wins)
            if (-not $had) { $list.Add(@($key, $value)) }
        }
    }
    if (-not @($list | Where-Object { $_[0] -eq 'GstRender.FullscreenEnabled' }).Count) { $list.Add(@('GstRender.FullscreenEnabled', '0')) }
    for ($i = 0; $i -lt $list.Count; $i++) { if ($list[$i][0] -eq 'GstRender.FullscreenEnabled' -and $list[$i][1] -ne '0') { $bad.Add("GstRender.FullscreenEnabled $($list[$i][1]) (the mod needs a window: 0 kept)"); $list[$i] = @('GstRender.FullscreenEnabled', '0') } }
    $refused.Value = $bad
    return , $list
}

function GsSame([string]$a, [string]$b) {
    $x = 0.0; $y = 0.0
    if ([double]::TryParse($a, [Globalization.NumberStyles]::Float, $gsInvariant, [ref]$x) -and [double]::TryParse($b, [Globalization.NumberStyles]::Float, $gsInvariant, [ref]$y)) {
        return [Math]::Abs($x - $y) -lt 1e-6
    }
    return $a -eq $b
}

# The game's settings text (one character a byte) with $list's values in. Returns @(text, changes, missing): changes "Key old -> new", missing
# the keys not in the file (left to the game). Nothing else in the text changes: the same lines, order and line ends.
function GsApply([string]$text, $list) {
    $changes = New-Object System.Collections.Generic.List[string]
    $missing = New-Object System.Collections.Generic.List[string]
    foreach ($kv in $list) {
        $key = $kv[0]; $value = $kv[1]
        $m = [regex]::Match($text, '(?m)^' + [regex]::Escape($key) + ' ([^\r\n]*)')
        if (-not $m.Success) { $missing.Add($key); continue }
        $old = $m.Groups[1].Value
        if (GsSame $old $value) { continue }
        $text = $text.Substring(0, $m.Groups[1].Index) + $value + $text.Substring($m.Groups[1].Index + $m.Groups[1].Length)
        $changes.Add(('{0} {1} -> {2}' -f ($key -replace '^GstRender\.', ''), $old, $value))
    }
    return , @($text, $changes, $missing)
}

# The whole step for the together launches (together\join.ps1, server\vu-server.ps1 join -Mod; issue #65: the together launch never applied
# gamesettings.txt, and the profile's post anti-aliasing blurred the headset's picture, 2026-12-04). launch_vr.ps1 keeps its own, with the
# first start's prompts. $settings's values into the game's settings file ($profileFile, Documents\Battlefield 3\settings\PROF_SAVE_profile
# when not given), the old file kept once beside it as .before-bf3vr. Nothing written with -Check, nor while Battlefield 3 or a VU client
# is open: the game writes the file back as it closes. Returns the lines to say.
function GsSetProfile([string]$settings, [string]$profileFile, [switch]$Check) {
    $say = New-Object System.Collections.Generic.List[string]
    if (-not $profileFile) { $profileFile = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Battlefield 3\settings\PROF_SAVE_profile' }
    $name = Split-Path -Leaf $settings
    if (-not [IO.File]::Exists($settings)) { $say.Add("No $settings`: Battlefield 3's graphics left as they are."); return , $say }
    if (-not [IO.File]::Exists($profileFile)) { $say.Add("Battlefield 3 has no settings file yet ($profileFile): its graphics left to the game (start it once to make one)."); return , $say }
    $latin = [Text.Encoding]::GetEncoding(28591)  # one letter a byte: the file comes back byte for byte but the values set
    $refused = $null
    $wanted = GsRead $settings ([ref]$refused)
    foreach ($r in $refused) { $say.Add("$name`: $r") }
    $result = GsApply ($latin.GetString([IO.File]::ReadAllBytes($profileFile))) $wanted
    if ($result[2].Count) { $say.Add(("Battlefield 3's settings file has no line for {0}: left to the game." -f (($result[2] | ForEach-Object { $_ -replace '^GstRender\.', '' }) -join ', '))) }
    $changes = $result[1]
    if (-not $changes.Count) { $say.Add("Battlefield 3's graphics already as $name says."); return , $say }
    if ($Check) { $say.Add(("A real start sets {0} of Battlefield 3's graphics settings: {1}." -f $changes.Count, ($changes -join '; '))); return , $say }
    $open = @(Get-CimInstance Win32_Process -ErrorAction SilentlyContinue | Where-Object {
            $_.Name -eq 'bf3.exe' -or ($_.Name -eq 'vu.exe' -and $_.CommandLine -notmatch '(^|\s)-server(\s|$)|-crashserver') })
    if ($open.Count) {
        $say.Add(("Battlefield 3's graphics not set ({0} differ: {1}): the game is open and would write its own back as it closes." -f $changes.Count, ($changes -join '; ')))
        return , $say
    }
    $backup = "$profileFile.before-bf3vr"
    try {
        if (-not [IO.File]::Exists($backup)) { Copy-Item -LiteralPath $profileFile -Destination $backup -ErrorAction Stop }
        [IO.File]::WriteAllBytes($profileFile, $latin.GetBytes($result[0]))
        $say.Add(("Battlefield 3's graphics set from {0} ({1} changed: {2}). The old settings file is kept as {3}." -f $name, $changes.Count, ($changes -join '; '), $backup))
    } catch {
        $say.Add(("Battlefield 3's settings file couldn't be changed ({0}): its graphics stay as they are." -f $_.Exception.Message))
    }
    return , $say
}

# ---- A key for what the mod presses ----
# The mod crouches, lies down, uses, reloads... by the player's own keys: src\keybind.h reads them out of the same file. An action the game's
# controls have no key for is one the mod can't do, and a mission can stop there: a player on 0.2.0 (2026-12-26) had none for crouch and prone
# and couldn't get past Operation Swordbreaker's rooftop, where only lying down goes on. Such an action gets a key here: the game's own for it
# while nothing else on foot has that one, else a spare letter. Every key the player has set stays as it is.
# Each action's name in the file, the game's own key for it (DirectInput's codes) and what it is, as in src\keybind.h kKeys.
$gsKeys = @(@('ConceptCrouch', 0x2D, 'crouch'), @('ConceptProne', 0x2C, 'prone'), @('ConceptJump', 0x39, 'jump'), @('ConceptInteract', 0x12, 'use'),
            @('ConceptReload', 0x13, 'reload'), @('ConceptCrouchOnHold', 0x1D, 'crouch while held'), @('ConceptSprint', 0x2A, 'sprint'),
            @('ConceptThrowGrenade', 0x22, 'throw a grenade'), @('ConceptSelectInventoryItem1', 0x02, 'the first weapon'),
            @('ConceptSelectInventoryItem2', 0x03, 'the second weapon'), @('ConceptSelectInventoryItem5', 0x05, 'the launcher'),
            @('ConceptSelectInventoryItem4', 0x04, 'the claymore (slot 4)'), @('ConceptSelectInventoryItem7', 0x07, 'the knife (slot 7)'),
            @('ConceptCycleFireMode', 0x2F, 'change the fire mode'), @('ConceptChangeVehicle', 0x12, 'get into a vehicle'))
$gsKeyNames = @{ 0x2D = 'X'; 0x2C = 'Z'; 0x39 = 'Space'; 0x12 = 'E'; 0x13 = 'R'; 0x1D = 'Left Ctrl'; 0x2A = 'Left Shift'; 0x22 = 'G'; 0x02 = '1'; 0x03 = '2'
                 0x04 = '3'; 0x05 = '4'; 0x07 = '6'; 0x2F = 'V'; 0x16 = 'U'; 0x17 = 'I'; 0x18 = 'O'; 0x19 = 'P'; 0x23 = 'H'; 0x24 = 'J'; 0x25 = 'K'; 0x26 = 'L'; 0x30 = 'B'; 0x31 = 'N' }
$gsSpare = @(0x16, 0x17, 0x18, 0x19, 0x23, 0x24, 0x25, 0x26, 0x30, 0x31)

# A key the mod can press (src\keybind.h Sendable).
function GsSendable([int]$key) {
    ($key -ge 0x02 -and $key -le 0x39) -or ($key -ge 0x47 -and $key -le 0x53) -or
    (@(0x56, 0x70, 0x73, 0x79, 0x7B, 0x7D, 0x7E, 0x9C, 0x9D, 0xB5, 0xB8, 0xC8, 0xCB, 0xCD, 0xD0) -contains $key)
}

# The game's settings text with a key for each of those actions that has lines there and none the mod can press. Returns @(text, given): given
# "crouch (X)" for each. An action with no lines has the game's own key; a file with no key bindings at all is left alone.
function GsKeysApply([string]$text) {
    $given = New-Object System.Collections.Generic.List[string]
    $all = @{}
    foreach ($m in [regex]::Matches($text, '(?m)^GstKeyBinding\.((?:infantry|default)\.[A-Za-z0-9]+)\.(\d{1,3})\.(axis|button|negate|type) (-?\d{1,6})(?!\d)')) {
        $c = $m.Groups[1].Value; $s = [int]$m.Groups[2].Value
        if (-not $all.ContainsKey($c)) { $all[$c] = @{} }
        if (-not $all[$c].ContainsKey($s)) { $all[$c][$s] = @{} }
        $all[$c][$s][$m.Groups[3].Value] = [int]$m.Groups[4].Value
    }
    if (-not @($all.Keys | Where-Object { $_ -like 'infantry.*' }).Count) { return , @($text, $given) }
    # Which actions are on each key. Use and getting into a vehicle share E in the game itself: either of them may take the key the other has.
    $share = @{ 'infantry.ConceptInteract' = 'infantry.ConceptChangeVehicle'; 'infantry.ConceptChangeVehicle' = 'infantry.ConceptInteract' }
    $used = @{}
    foreach ($c in $all.Keys) {
        foreach ($slot in $all[$c].Values) { if ($slot['type'] -eq 0 -and $slot['button'] -gt 0 -and $slot['button'] -lt 255) { $used[[int]$slot['button']] = @($used[[int]$slot['button']]) + $c } }
    }
    foreach ($k in $gsKeys) { if (-not $all.ContainsKey('infantry.' + $k[0])) { $used[[int]$k[1]] = @($used[[int]$k[1]]) + ('infantry.' + $k[0]) } }
    foreach ($k in $gsKeys) {
        $c = 'infantry.' + $k[0]
        if (-not $all.ContainsKey($c)) { continue }
        $slots = $all[$c]
        if (@($slots.Values | Where-Object { $_['type'] -eq 0 -and (GsSendable $_['button']) }).Count) { continue }
        $key = @(@($k[1]) + $gsSpare | Where-Object { -not @($used[[int]$_] | Where-Object { $_ -and $_ -ne $share[$c] }).Count } | Select-Object -First 1)
        if (-not $key.Count) { continue }
        $key = [int]$key[0]
        # An empty place of the action's (the game writes 255 there, or 0 for a key), else a new one after its last.
        $empty = @($slots.Keys | Where-Object { $slots[$_].Count -eq 4 -and ($slots[$_]['button'] -eq 255 -or ($slots[$_]['type'] -eq 0 -and $slots[$_]['button'] -eq 0)) } | Sort-Object)
        $name = 'GstKeyBinding.' + $c + '.'
        if ($empty.Count) {
            foreach ($f in @('axis', 0), @('button', $key), @('negate', 0), @('type', 0)) {
                $text = [regex]::Replace($text, '(?m)^(' + [regex]::Escape($name + $empty[0] + '.' + $f[0]) + ') -?\d+', '${1} ' + $f[1])
            }
        } else {
            $n = 0; while ($slots.ContainsKey($n)) { $n++ }
            if ($n -ge 8) { continue }  # (src\keybind.h reads eight)
            $lines = [regex]::Matches($text, '(?m)^' + [regex]::Escape($name) + '\d+\.[a-z]+ [^\r\n]*(\r?\n|$)')
            $last = $lines[$lines.Count - 1]
            $end = $last.Groups[1].Value; $before = ''
            if (-not $end) { $end = "`n"; $before = "`n" }
            $new = $before + (@("axis 0", "button $key", "negate 0", "type 0" | ForEach-Object { "$name$n.$_$end" }) -join '')
            $text = $text.Insert($last.Index + $last.Length, $new)
        }
        $used[$key] = @($used[$key]) + $c
        $given.Add(('{0} ({1})' -f $k[2], $gsKeyNames[$key]))
    }
    return , @($text, $given)
}
