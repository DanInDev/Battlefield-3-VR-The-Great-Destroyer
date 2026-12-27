# The documents against themselves (the owner, 2026-12-27: they "might be conflicting"): links and `docs/...` names that lead nowhere, a headset row's number
# used twice, a row the next session's list names that isn't there, an issue ranked twice in ROADMAP. Prints each problem; exits with their count.
param([string]$Root = (Split-Path $PSScriptRoot))
$problems = New-Object System.Collections.Generic.List[string]
function Read-Doc([string]$path) { [IO.File]::ReadAllText($path, [Text.Encoding]::UTF8) }

$docs = @(Get-ChildItem $Root -Filter *.md -File) + @(Get-ChildItem (Join-Path $Root 'docs') -Filter *.md -File -Recurse) + @(Get-ChildItem (Join-Path $Root '.claude\skills') -Filter *.md -File -Recurse -ErrorAction SilentlyContinue)
foreach ($doc in $docs) {
	$text = Read-Doc $doc.FullName
	$name = $doc.FullName.Substring($Root.Length + 1)
	foreach ($m in [regex]::Matches($text, '\]\((?!https?:|mailto:|#|<)([^)\s#]+)(#[^)]*)?\)')) {
		$to = [Uri]::UnescapeDataString($m.Groups[1].Value)
		if (-not (Test-Path -LiteralPath (Join-Path $doc.DirectoryName $to))) { $problems.Add("$name links to $to, which isn't there") }
	}
	foreach ($to in ([regex]::Matches($text, '(?<![\w/\\.-])docs/[\w./-]+\.md') | ForEach-Object { $_.Value } | Sort-Object -Unique)) {
		# (BF4-VR's and the original author's own notes are named with their repository beside them)
		if (-not (Test-Path -LiteralPath (Join-Path $Root $to)) -and $text -notmatch ('(?i)bf4-vr[^\n]{0,80}\n?[^\n]{0,80}' + [regex]::Escape($to))) { $problems.Add("$name names $to, which isn't there") }
	}
}

$checks = Read-Doc (Join-Path $Root 'docs\HEADSET-CHECKS.md')
$at = $checks.IndexOf('## Every row')
if ($at -lt 0) { $problems.Add("docs\HEADSET-CHECKS.md has no '## Every row'"); $at = 0 }
$rows = [regex]::Matches($checks.Substring($at), '(?m)^\| (\d+) \|') | ForEach-Object { [int]$_.Groups[1].Value }
$rows | Group-Object | Where-Object Count -gt 1 | ForEach-Object { $problems.Add("docs\HEADSET-CHECKS.md: row $($_.Name) is there $($_.Count) times") }
foreach ($m in [regex]::Matches($checks.Substring(0, $at), '(?m)^\| \d+ \| ([\d, ]+) \|')) {
	foreach ($n in ($m.Groups[1].Value -split ',\s*')) { if ($rows -notcontains [int]$n) { $problems.Add("docs\HEADSET-CHECKS.md: the next session names row $n, which isn't there") } }
}

$road = Read-Doc (Join-Path $Root 'docs\ROADMAP.md')
$end = $road.IndexOf('# History')
if ($end -gt 0) { $road = $road.Substring(0, $end) }
[regex]::Matches($road, '(?m)^\| \d+ \| #(\d+) \|') | ForEach-Object { $_.Groups[1].Value } | Group-Object | Where-Object Count -gt 1 | ForEach-Object { $problems.Add("docs\ROADMAP.md ranks #$($_.Name) $($_.Count) times") }

$problems
"$($docs.Count) documents, $(@($rows).Count) headset rows, $($problems.Count) problems"
exit $problems.Count
