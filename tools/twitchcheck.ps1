# The others' twitch, seen as the screen shows it (issue #66): the bench client's left eye recorded at 60 frames a second for each
# bfvr-sync setting given, and tools\pops.py's score of each: how much of the picture jumps away for one frame and comes back.
# A single screenshot (together-bench.ps1 shot) can't show a twitch, nor can the Lua's own reads (it reads back what it wrote): only
# frames next to each other can (the owner, 2026-12-14). Needs ffmpeg and Python with numpy.
#   tools\twitchcheck.ps1 -Sets 'interp off','interp auto'          (each 'key value' is sent as rcon bfvr.sync set key value)
# Set up first: the stand-in mirroring you (rcon bfvr.sync stand on; rcon bfvr.sync mirror <you>), in view.
# Read it with care: the same setting scored 0.12% and 0.38% in two runs (2026-12-14); compare several runs each, not one.
# Measured 2026-12-14, fake sweep, the whole left eye: the old easing 0.22% of pixels popping a frame, snapshot interpolation 0.08%.
param([string[]]$Sets = @('interp auto'), [string]$Fake = 'sweep', [int]$Seconds = 3, [string]$Crop = '960:700:0:100', [string]$Out = $env:TEMP)
$ErrorActionPreference = 'Stop'
$vs = Join-Path $PSScriptRoot '..\server\vu-server.ps1'
function rc { & powershell -NoProfile -File $vs rcon @args 2>&1 | ForEach-Object { "$_" } }
$null = rc bfvr.sync set fake $Fake
Add-Type -Namespace Twitch -Name W -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
public struct RECT { public int L, T, R, B; }
'@ -ErrorAction SilentlyContinue
[Twitch.W]::SetProcessDPIAware() | Out-Null
$p = Get-Process vu -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -like 'Battlefield 3 - Venice*' } | Select-Object -First 1
if (-not $p) { throw 'no bench client window (Battlefield 3 - Venice ...)' }
$rect = New-Object Twitch.W+RECT
[Twitch.W]::GetWindowRect($p.MainWindowHandle, [ref]$rect) | Out-Null
[Twitch.W]::SetForegroundWindow($p.MainWindowHandle) | Out-Null
$c = $Crop -split ':'
$i = 0
foreach ($set in $Sets) {
	$w = $set -split ' ', 2
	$null = rc bfvr.sync set $w[0] $w[1]
	Start-Sleep 3
	$i++
	$file = Join-Path $Out "twitch-$i.mp4"
	& ffmpeg -v error -y -f gdigrab -framerate 60 -offset_x ($rect.L + [int]$c[2]) -offset_y ($rect.T + [int]$c[3]) -video_size "$($c[0])x$($c[1])" -t $Seconds -i desktop -c:v libx264 -qp 0 -preset ultrafast $file
	"$set : " + ((& python (Join-Path $PSScriptRoot 'pops.py') $file) -replace '^.*?distinct frames; ', '')
}
