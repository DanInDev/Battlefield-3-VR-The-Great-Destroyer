# Claude Code PreToolUse hook for shell commands and REA (.claude\settings.json). Exit 2 blocks the call and shows the reason
# to the agent. Rules: docs/UNATTENDED.md, docs/SAFETY.md. Ported from bf4-vr's tools/agent/pre-command.ps1.

. (Join-Path $PSScriptRoot 'common.ps1')

$command = ''
$tool = ''
$hint = $null
try {
	$payload = [Console]::In.ReadToEnd() | ConvertFrom-Json
	$tool = [string]$payload.tool_name
	$command = [string]$payload.tool_input.command
	$hint = $payload.cwd
} catch { exit 0 }

function Deny([string]$reason) { [Console]::Error.WriteLine("Blocked by tools\agent\pre-command.ps1: $reason"); exit 2 }

# 0. REA (Ghidra, debuggers, Frida) is a reverse-engineering tool like the rest.
if ($tool -like 'mcp__rea__*') {
	$guard = Get-AntiCheatProcesses
	if ($guard) { Deny "$($guard -join ', ') is running. No reverse-engineering tool may run beside it (docs/SAFETY.md)." }
	exit 0
}
if (-not $command) { exit 0 }

# 1. Always: no game, server, injector or memory tool beside Battlefield 6 / EasyAntiCheat. Every tools\*.ps1 and every program
#    in a build folder counts, but for the ones that never touch a process: the gate, the agent's own, packing, building, tests.
$gameTool = '(?i)(tools[\\/](?!gate\.ps1|check-env\.ps1|agent[\\/]|package|make\.bat|selftestrules\.ps1|reportkeystest\.ps1)[A-Za-z0-9_.-]+\.(ps1|exe))|vu-server\.ps1|together[\\/][^ ]*\.ps1|injector(\.exe)?\b|Start BF3 VR|Join BF3 VR|build[^\\/ ]*[\\/](?![A-Za-z0-9_]+test\.exe)[A-Za-z0-9_]+\.exe|launch_vr|resume\.ps1'
if ($command -match $gameTool) {
	$guard = Get-AntiCheatProcesses
	if ($guard) { Deny "$($guard -join ', ') is running. No game, server or memory tool may run beside it (docs/SAFETY.md). Do engine-free work, or stop." }
}

# 2. Always: the commit check is never skipped.
if ($command -match '(?i)\bgit\b.*--no-verify') { Deny 'commit hooks are never skipped. Fix what the hook reports.' }

# 3. Always: the original repository (criminalvictory's) is never written to. Pushes go to origin (this fork), and every gh
#    command that writes names this fork: gh would otherwise pick the upstream remote's repository by itself.
if ($command -match '(?i)\bgit\b[^|;&]*\bpush\b[^|;&]*\bupstream\b' -or $command -match "(?i)\bgit\b[^|;&]*\bpush\b[^|;&]*$($script:UpstreamOwner)") {
	Deny 'nothing is pushed to the original repository. Push to origin (this fork); anything for upstream is the owner''s to send.'
}
if ($command -match "(?i)\bgh\b[^|;&]*$($script:UpstreamOwner)" -and $command -match '(?i)\bgh\s+(issue|pr|label|release|repo|api)\s+(create|comment|edit|close|reopen|delete|merge|review|fork|sync)\b|\bgh\s+api\b[^|;&]*-X\s*(POST|PATCH|PUT|DELETE)') {
	Deny 'the original repository is never written to. Issues, labels and pull requests are this fork''s (-R DanInDev/Battlefield-3-VR-The-Great-Destroyer).'
}
if ($command -match '(?i)\bgh\s+pr\s+create\b' -and $command -notmatch '(?i)(-R|--repo)\s+DanInDev/') {
	Deny 'gh pr create opens against the original repository unless told otherwise: pass -R DanInDev/Battlefield-3-VR-The-Great-Destroyer --base dev (a pull request to upstream is the owner''s to send).'
}

# 4. Always: the server's key, passwords and the join link are never printed (docs/SAFETY.md).
if ($command -match '(?i)(server\.key|invite\.txt|\bpasswords?\.txt\b)' -and $command -match '(?i)\b(cat|type|gc|get-content|more|less|head|tail|sls|select-string|grep|findstr|copy|cp|xcopy|robocopy)\b') {
	Deny 'the server key, passwords and the join link are never read or printed. tools\vu-server.ps1 uses them itself.'
}

try { $root = Get-RepoRoot $hint } catch { exit 0 }
$branch = ([string](& git -C $root branch --show-current 2>$null)).Trim()

# 5. Always: main mirrors the original's main and moves only by a fast-forward to it (CLAUDE.md "Branches").
if ($branch -in 'main', 'master') {
	if ($command -match '(?i)\bgit\b[^|;&]*\b(commit|cherry-pick|rebase|revert)\b') {
		Deny "$branch mirrors the original repository's main. Work on a branch from dev and merge it into dev."
	}
	if ($command -match '(?i)\bgit\b[^|;&]*\bmerge\b(?!-)' -and $command -notmatch '(?i)\bmerge\s+--ff-only\s+upstream/main\s*($|[|;&])') {
		Deny "$branch changes only by git merge --ff-only upstream/main (CLAUDE.md ""Branches"")."
	}
}

# 5b. Always: vu/main holds releases and moves only by a fast-forward to dev (CLAUDE.md "Branches").
if ($branch -eq 'vu/main') {
	if ($command -match '(?i)\bgit\b[^|;&]*\b(commit|cherry-pick|rebase|revert)\b') {
		Deny 'vu/main holds releases only. Work on a branch from dev and merge it into dev.'
	}
	if ($command -match '(?i)\bgit\b[^|;&]*\bmerge\b(?!-)' -and $command -notmatch '(?i)\bmerge\s+--ff-only\s+dev\s*($|[|;&])') {
		Deny 'vu/main changes only by git merge --ff-only dev, at a release (CLAUDE.md "Branches").'
	}
}

# 6. Only during an unattended run.
if (-not (Test-RunActive $root)) { exit 0 }

if ($command -match '(?i)\bgit\b[^|;&]*\bpush\b') { Deny 'unattended runs never push. The owner pushes after review.' }
if ($command -match '(?i)\bgh\s+pr\s+(merge|create)\b|\bgh\s+issue\s+(close|delete|transfer|lock)\b|\bgh\s+(repo|release)\b') { Deny 'unattended runs never open or merge pull requests, close issues, or change the repository. Label the issue ready-for-check instead.' }
# (A run may file the issues it finds when the queue runs dry (owner, 2026-12-02), marked so the owner can tell them from their own.)
if ($command -match '(?i)\bgh\s+issue\s+create\b' -and $command -notmatch '(?i)agent-found') { Deny 'an issue a run files carries the label agent-found (gh issue create ... --label agent-found), so the owner can tell it from theirs.' }
if ($command -match '(?i)\bgit\b[^|;&]*\b(reset\s+--hard|branch\s+-D|clean\s+-[a-z]*f)') { Deny 'destructive git commands are not allowed in an unattended run. Leave the branch and label the issue agent-blocked.' }
if ($command -match '(?i)\bgit\b[^|;&]*\b(fetch|pull|merge)\b[^|;&]*\bupstream\b') { Deny 'unattended runs never take in the original repository''s changes: merging upstream is the owner''s call.' }
if ($command -match '(?i)package(-together)?\.ps1|\bgh\s+workflow\s+run\b') { Deny 'unattended runs make no release or package.' }
if ($command -match '(?i)vu-server\.ps1\s+(setup|invite|bots)\b' -or ($command -match '(?i)vu-server\.ps1\s+mod\s+(\S+)' -and $matches[1] -notmatch '^bfvr-sync$')) {
	Deny 'the server''s setup, its invite and its mod list are the owner''s; a run starts, stops, reads and uses the server, and installs only bfvr-sync.'
}

if ($branch -in 'main', 'master', 'vu/main', 'dev' -and $command -match '(?i)\bgit\b[^|;&]*\b(commit|merge|rebase|cherry-pick)\b') {
	Deny "unattended runs never change $branch. Work on the issue's own branch; collect green branches on night/<date>."
}
exit 0
