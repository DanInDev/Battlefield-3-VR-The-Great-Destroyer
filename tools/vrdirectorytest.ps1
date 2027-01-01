# The VR directory (server/vr-directory.ps1, docs/MULTIPLAYER.md) without a server: its rules on a made-up clock, then one real round
# trip on 127.0.0.1 (a port of its own, the directory in a background job, stopped after). Each check prints PASS or FAIL; the exit
# code is the number failed.
#   1  a heartbeat lists a server (words cleaned, counts clamped, no token in the list); the GUID claimed by its token; too often refused
#   2  expiry after 90 s silent, then the GUID free for another token; at most 64 servers; bad GUID, short token refused
#   3  the request line: /servers JSON, /heartbeat 200 or 403, others 404, garbage 400
#   4  live: the directory served on 127.0.0.1, a heartbeat and the list over HTTP
#   5  live: visitors who never end their request (silent, a header now and then, a line without end) hold nobody up, and are shown out
# Usage: powershell -File tools\vrdirectorytest.ps1
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '..\server\vr-directory.ps1') -Load
$script:failed = 0
function Check([bool]$ok, [string]$what) { Write-Host ("  {0}  {1}" -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $what); if (-not $ok) { $script:failed++ } }

$g1 = '0123456789abcdef0123456789abcdef'
$tok = 'host-secret-token-1'
function Beat($state, [string]$guid, [string]$token, [double]$now, [string]$extra = '') {
    return DirHeartbeat $state (DirQuery "?guid=$guid&token=$token&name=VR%20Squad%20%3Cb%3E&map=MP_Subway&mode=SquadDeathMatch0&players=5&max=500&vr=4&bots=12&version=0.2.0&join=open$extra") $now
}

Write-Host '1  heartbeats'
$s = DirNew
Check ((Beat $s $g1 $tok 0) -eq 'ok') 'the first heartbeat: ok'
$list = DirList $s 1 | ConvertFrom-Json
$e = $list.servers[0]
Check ($list.servers.Count -eq 1 -and $e.name -eq 'VR Squad b' -and $e.max -eq 128 -and $e.vr -eq 4 -and $e.join -eq 'open' -and $e.age -eq 1) "listed: name cleaned ('$($e.name)'), max clamped ($($e.max)), 4 VR, open, 1 s old"
Check (-not ((DirList $s 1) -match 'token|secret')) 'no token in the list'
Check ((Beat $s $g1 'another-token-12345' 10) -like 'refused claimed*') 'another token for the same server: refused'
Check ((Beat $s $g1 $tok.ToUpper() 10) -like 'refused claimed*') 'the same token in capitals: another token, refused'
Check ((Beat $s $g1 $tok 3) -eq 'refused too often') 'again within 5 s: refused'
Check ((Beat $s ($g1.ToUpper() -replace '^(.{8})', '$1-') $tok 10) -eq 'ok') 'the same GUID in capitals with a dash, the same token: ok'

Write-Host '2  expiry and limits'
Check ((DirList $s 101 | ConvertFrom-Json).servers.Count -eq 0) '91 s silent: gone'
Check ((Beat $s $g1 'another-token-12345' 102) -eq 'ok') 'then free for another token'
$full = DirNew
for ($i = 0; $i -lt 64; $i++) { [void](Beat $full ('{0:x32}' -f $i) $tok 0) }
Check ((Beat $full ('{0:x32}' -f 99) $tok 0) -eq 'refused full' -and $full.servers.Count -eq 64) '64 servers: the 65th refused'
Check ((Beat (DirNew) 'nothex' $tok 0) -eq 'refused guid') 'a GUID that is not 32 hex digits: refused'
Check ((Beat (DirNew) $g1 'short' 0) -like 'refused token*') 'a token under 16 characters: refused'

Write-Host '3  requests'
$r = DirAnswer $s 'GET /servers HTTP/1.1' 103
Check ($r[0] -eq 200 -and $r[1] -eq 'application/json') '/servers: 200 JSON'
$r = DirAnswer (DirNew) "GET /heartbeat?guid=$g1&token=$tok HTTP/1.1" 0
Check ($r[0] -eq 200 -and $r[2] -eq 'ok') '/heartbeat: 200 ok'
$r = DirAnswer (DirNew) "GET /heartbeat?guid=x HTTP/1.1" 0
Check ($r[0] -eq 403) '/heartbeat refused: 403'
Check ((DirAnswer $s 'GET /admin HTTP/1.1' 0)[0] -eq 404 -and (DirAnswer $s 'POST / HTTP/1.1' 0)[0] -eq 400) 'another path 404, not a GET 400'

Write-Host '4  live on 127.0.0.1'
$port = Get-Random -Minimum 47400 -Maximum 47900
$script = Join-Path $PSScriptRoot '..\server\vr-directory.ps1'
$job = Start-Job -ScriptBlock { param($s, $p) & $s -Port $p -Address '127.0.0.1' } -ArgumentList (Resolve-Path $script).Path, $port
try {
    $up = $false
    for ($i = 0; $i -lt 40 -and -not $up; $i++) {
        Start-Sleep -Milliseconds 250
        try { $null = Invoke-WebRequest -UseBasicParsing "http://127.0.0.1:$port/servers" -TimeoutSec 2; $up = $true } catch {}
    }
    Check $up "the directory answers on 127.0.0.1:$port"
    if ($up) {
        $hb = Invoke-WebRequest -UseBasicParsing "http://127.0.0.1:$port/heartbeat?guid=$g1&token=$tok&name=Live&players=1&vr=1&join=invite" -TimeoutSec 2
        $ls = (Invoke-WebRequest -UseBasicParsing "http://127.0.0.1:$port/servers" -TimeoutSec 2).Content | ConvertFrom-Json
        Check ($hb.Content -eq 'ok' -and $ls.servers.Count -eq 1 -and $ls.servers[0].name -eq 'Live' -and $ls.servers[0].join -eq 'invite') 'a heartbeat over HTTP, then listed'

        Write-Host '5  visitors who never end their request'
        $slow = @(foreach ($i in 1..6) { New-Object Net.Sockets.TcpClient '127.0.0.1', $port })
        $send = { param($client, $text) $b = [Text.Encoding]::ASCII.GetBytes($text); try { $client.GetStream().Write($b, 0, $b.Length); $true } catch { $false } }
        foreach ($i in 2..4) { [void](& $send $slow[$i] "GET /servers HTTP/1.1`r`nX: 1`r`n") }
        [void](& $send $slow[5] ('A' * 20000))
        $worst = 0; $answered = 0
        $clock = [Diagnostics.Stopwatch]::StartNew()
        while ($clock.Elapsed.TotalSeconds -lt 5) {
            foreach ($i in 2..4) { [void](& $send $slow[$i] "X: 1`r`n") }
            $one = [Diagnostics.Stopwatch]::StartNew()
            try { $null = Invoke-WebRequest -UseBasicParsing "http://127.0.0.1:$port/servers" -TimeoutSec 2; $answered++ } catch {}
            $worst = [Math]::Max($worst, $one.ElapsedMilliseconds)
            Start-Sleep -Milliseconds 400
        }
        Check ($answered -ge 5 -and $worst -lt 1000) "six of them there for 5 s: $answered others answered, the slowest in $worst ms"
        $out = @($slow | Where-Object { $_.Client.Poll(0, [Net.Sockets.SelectMode]::SelectRead) -and $_.Available -eq 0 -or -not $_.Connected }).Count
        Check ($out -eq 6) "all six shown out ($out)"
        $slow | ForEach-Object { $_.Close() }
    }
} finally {
    Stop-Job $job -ErrorAction SilentlyContinue; Remove-Job $job -Force -ErrorAction SilentlyContinue
}
Write-Host ("{0}: {1} failed" -f $(if ($script:failed) { 'FAIL' } else { 'PASS' }), $script:failed)
exit $script:failed
