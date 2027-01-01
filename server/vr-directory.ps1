# The VR server directory (docs/MULTIPLAYER.md): the bfvr-sync servers heard from in the last 90 s, for the launcher's browser.
#   server\vr-directory.ps1 [-Port 47300] [-Address 0.0.0.0]     serve until stopped (Ctrl+C); -Address 127.0.0.1 for this PC alone
#   . server\vr-directory.ps1 -Load                              the functions only (tools\vrdirectorytest.ps1)
# Two paths, plain HTTP/1.0 over a TcpListener (no admin rights or URL reservation, as HttpListener would need):
#   GET /heartbeat?guid=..&name=..&map=..&mode=..&players=..&max=..&vr=..&bots=..&version=..&join=open|invite&token=..   (bfvr-sync)
#   GET /servers   JSON, newest first, no token, no address
# A GUID is claimed by its first heartbeat's token until the entry is 90 s silent. Words are cut to 40 safe characters; at most 64
# servers; one heartbeat a GUID per 5 s. Visitors are read side by side: one who never ends their request holds nobody up (2027-01-01). Nothing is written to disk and no client address is kept or logged (SAFETY.md 3).
# Windows PowerShell 5.1.
param([int]$Port = 47300, [string]$Address = '0.0.0.0', [switch]$Load)

$DirExpire = 90.0
$DirMost = 64
$DirEvery = 5.0

function DirNew { return @{ servers = @{} } }

# The query string's pairs (unescaped), keys lowered.
function DirQuery([string]$query) {
    $q = @{}
    foreach ($pair in ($query.TrimStart('?') -split '&')) {
        if (-not $pair) { continue }
        $kv = $pair -split '=', 2
        $value = if ($kv.Count -gt 1) { [Uri]::UnescapeDataString(($kv[1] -replace '\+', ' ')) } else { '' }
        $q[$kv[0].ToLowerInvariant()] = $value
    }
    return $q
}

function DirWord([string]$s) {
    if ($null -eq $s) { return '' }
    $clean = ($s -replace '[^A-Za-z0-9 _.()-]', '').Trim()
    if ($clean.Length -gt 40) { $clean = $clean.Substring(0, 40) }
    return $clean
}

function DirCount([string]$s, [int]$most) {
    $n = 0
    if (-not [int]::TryParse($s, [ref]$n) -or $n -lt 0) { return 0 }
    if ($n -gt $most) { return $most }
    return $n
}

# Drops the entries silent for longer than $DirExpire.
function DirExpire($state, [double]$now) {
    foreach ($guid in @($state.servers.Keys)) { if ($now - $state.servers[$guid].at -gt $DirExpire) { $state.servers.Remove($guid) } }
}

# A heartbeat: 'ok' or 'refused <why>'.
function DirHeartbeat($state, $q, [double]$now) {
    DirExpire $state $now
    $guid = ("$($q['guid'])" -replace '-', '').ToLowerInvariant()
    if ($guid -notmatch '^[0-9a-f]{32}$') { return 'refused guid' }
    $token = "$($q['token'])"
    if ($token.Length -lt 16 -or $token.Length -gt 128) { return 'refused token (16-128 characters)' }
    $old = $state.servers[$guid]
    if ($old) {
        if ($old.token -cne $token) { return 'refused claimed (another token holds this server)' }
        if ($now - $old.at -lt $DirEvery) { return 'refused too often' }
    } elseif ($state.servers.Count -ge $DirMost) {
        return 'refused full'
    }
    $join = if ("$($q['join'])" -eq 'open') { 'open' } else { 'invite' }
    $state.servers[$guid] = @{
        guid = $guid; token = $token; at = $now; join = $join
        name = (DirWord $q['name']); map = (DirWord $q['map']); mode = (DirWord $q['mode']); version = (DirWord $q['version'])
        players = (DirCount $q['players'] 128); max = (DirCount $q['max'] 128); vr = (DirCount $q['vr'] 128); bots = (DirCount $q['bots'] 128)
    }
    return 'ok'
}

function DirJsonString([string]$s) { return '"' + ($s -replace '\\', '\\' -replace '"', '\"') + '"' }

# The list as JSON, newest first, without tokens.
function DirList($state, [double]$now) {
    DirExpire $state $now
    $items = foreach ($e in ($state.servers.Values | Sort-Object { $_.at } -Descending)) {
        '{{"guid":{0},"name":{1},"map":{2},"mode":{3},"players":{4},"max":{5},"vr":{6},"bots":{7},"version":{8},"join":{9},"age":{10}}}' -f `
            (DirJsonString $e.guid), (DirJsonString $e.name), (DirJsonString $e.map), (DirJsonString $e.mode), $e.players, $e.max, $e.vr, $e.bots,
            (DirJsonString $e.version), (DirJsonString $e.join), [int]($now - $e.at)
    }
    return '{"servers":[' + ($items -join ',') + ']}'
}

# One request line ("GET /path?query HTTP/1.1") to @(status, content type, body).
function DirAnswer($state, [string]$requestLine, [double]$now) {
    if ($requestLine -notmatch '^GET (/[^ ?]*)(\?[^ ]*)? HTTP/1\.[01]$') { return @(400, 'text/plain', 'bad request') }
    switch ($matches[1]) {
        '/heartbeat' { $r = DirHeartbeat $state (DirQuery $matches[2]) $now; return @($(if ($r -eq 'ok') { 200 } else { 403 }), 'text/plain', $r) }
        '/servers' { return @(200, 'application/json', (DirList $state $now)) }
        default { return @(404, 'text/plain', 'not found') }
    }
}

if ($Load) { return }

$state = DirNew
$clock = [Diagnostics.Stopwatch]::StartNew()
$listener = New-Object Net.Sockets.TcpListener ([Net.IPAddress]::Parse($Address)), $Port
$listener.Start()
Write-Host "VR directory on ${Address}:$Port (GET /servers). Ctrl+C stops it."
# Every visitor is read a little at a time, side by side, so one who never ends their request holds nobody up. They get $DirPatience
# seconds and $DirLongest bytes; when $DirVisitors are there at once, the one there longest makes room.
$DirPatience = 3.0
$DirLongest = 8192
$DirVisitors = 64
$visitors = New-Object Collections.ArrayList
$chunk = New-Object byte[] 4096

function DirSay([string]$what) { Write-Host "$(Get-Date -Format HH:mm:ss) $what" }

function DirSend($client, $answer) {
    $body = [Text.Encoding]::UTF8.GetBytes($answer[2])
    $head = [Text.Encoding]::ASCII.GetBytes("HTTP/1.0 $($answer[0]) X`r`nContent-Type: $($answer[1])`r`nContent-Length: $($body.Length)`r`nAccess-Control-Allow-Origin: *`r`nConnection: close`r`n`r`n")
    $stream = $client.GetStream()
    $stream.Write($head, 0, $head.Length)
    $stream.Write($body, 0, $body.Length)
}

# Reads what one visitor has sent so far, and answers once the request's headers have ended. $true: done with them.
function DirVisit($v, [double]$now) {
    $socket = $v.client.Client
    $ended = $false
    if ($socket.Poll(0, [Net.Sockets.SelectMode]::SelectRead)) {
        $n = $socket.Receive($chunk)
        if ($n -eq 0) { $ended = $true } else { [void]$v.text.Append([Text.Encoding]::ASCII.GetString($chunk, 0, $n)) }
    }
    $text = $v.text.ToString()
    if ($text.Length -gt $DirLongest) { return $true }
    if ($ended -or $text -match '\r?\n\r?\n') {
        $line = ($text -split '\r?\n', 2)[0]
        if ($line) {
            $answer = DirAnswer $state $line $now
            DirSend $v.client $answer
            if ($line -match '^GET /heartbeat' -and $answer[0] -ne 200) { DirSay "heartbeat $($answer[2])" }
        }
        return $true
    }
    return ($now - $v.since -gt $DirPatience)
}

try {
    while ($true) {
        # (Waiting by polling, not in AcceptTcpClient: a blocked accept ignores Ctrl+C and a job's stop.)
        while ($listener.Pending()) {
            $client = $listener.AcceptTcpClient()
            $client.SendTimeout = 1000
            $client.SendBufferSize = 65536  # the whole list fits, so a visitor who doesn't read holds nobody up either
            if ($visitors.Count -ge $DirVisitors) { $visitors[0].client.Close(); $visitors.RemoveAt(0) }
            [void]$visitors.Add(@{ client = $client; since = $clock.Elapsed.TotalSeconds; text = (New-Object Text.StringBuilder) })
            if ($visitors.Count -ge $DirVisitors) { break }  # (read them before taking more)
        }
        foreach ($v in @($visitors)) {
            $done = $true
            try { $done = DirVisit $v $clock.Elapsed.TotalSeconds } catch { DirSay "a request failed: $($_.Exception.Message)" }
            if ($done) { $v.client.Close(); $visitors.Remove($v) }
        }
        Start-Sleep -Milliseconds $(if ($visitors.Count) { 10 } else { 50 })
    }
} finally {
    foreach ($v in $visitors) { $v.client.Close() }
    $listener.Stop()
}
