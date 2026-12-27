# A bot that copies you, to see on your own how other players see you in VR (docs/TOGETHER.md "A bot that copies you"). You on our server, deployed; then
#   tools\mirror-bot.ps1                  the copy 4 m in front, face to face; run again: gone
#   tools\mirror-bot.ps1 beside [metres]  ahead and to your left, facing and walking your way: your own back, side and gun
#   tools\mirror-bot.ps1 facing [metres]  face to face at that distance (over 12 m it gets your pose as seldom as a player that far would)
#   tools\mirror-bot.ps1 status | off     how it goes (the server's own words) | gone
param(
	[Parameter(Position = 0)][ValidateSet('toggle', 'facing', 'beside', 'status', 'off')][string]$Action = 'toggle',
	[Parameter(Position = 1)][ValidateRange(0, 100)][double]$Metres = 0
)
$ErrorActionPreference = 'Stop'
$vs = Join-Path (Split-Path $PSScriptRoot) 'server\vu-server.ps1'
function Send-Mirror([string[]]$Words) { "$(& $vs rcon bfvr.sync mirror @Words)" }

if ($Action -eq 'toggle') { $Action = if ((Send-Mirror 'body') -match "body: off") { 'facing' } else { 'off' } }
switch ($Action) {
	'status' { Send-Mirror 'body'; Send-Mirror 'kit' }
	'off' { Send-Mirror 'off' }
	default {
		$words = @('me', $Action)
		if ($Metres -gt 0) { $words += $Metres.ToString([Globalization.CultureInfo]::InvariantCulture) }
		Send-Mirror $words
		Start-Sleep 1
		Send-Mirror 'body'
	}
}
# (clicked from SteamVR's desktop view it took the focus: the game back in front, or its keys go nowhere)
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class MirrorFg { [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h); }'
$client = Get-Process vu -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -like 'Battlefield 3 - Venice*' } | Select-Object -First 1
if ($client -and $Action -ne 'status') { [void][MirrorFg]::SetForegroundWindow($client.MainWindowHandle) }
