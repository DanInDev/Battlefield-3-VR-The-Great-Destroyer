# Signs our own programs when this PC has a code signing certificate (docs/CODE-SIGNING.md); without one it says so and changes nothing.
# Usage: tools\sign.ps1 <file> [<file> ...]
#   $env:BF3VR_SIGN   signtool's words for the certificate: "/sha1 <thumbprint>" for one in Windows' store or on a token, "/dlib <dll> /dmdf <json>" for
#                     Microsoft's signing service. Never a password or a key file: it would stand in the process list.
# Returns $true when everything given is signed, $false when nothing is set up; a failed signing throws.
param([Parameter(Mandatory = $true, ValueFromRemainingArguments = $true)][string[]]$Files)
$ErrorActionPreference = 'Stop'
if (-not $env:BF3VR_SIGN) { Write-Host 'Not signed: no certificate set up (docs/CODE-SIGNING.md).'; return $false }
if ($env:BF3VR_SIGN -match '(^|\s)/(p|f)(\s|$)') { throw 'BF3VR_SIGN: a key file or its password is never given here (docs/CODE-SIGNING.md).' }
$kits = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
$signtool = Get-ChildItem $kits -Filter signtool.exe -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.Directory.Name -eq 'x64' } | Sort-Object FullName | Select-Object -Last 1
if (-not $signtool) { throw "signtool.exe not found under $kits (the Windows SDK has it)." }
$words = @('sign', '/fd', 'SHA256', '/tr', 'http://timestamp.digicert.com', '/td', 'SHA256', '/d', 'BF3 VR') + @([regex]::Matches($env:BF3VR_SIGN, '"([^"]*)"|(\S+)') | ForEach-Object { if ($_.Groups[1].Success) { $_.Groups[1].Value } else { $_.Groups[2].Value } })
& $signtool.FullName @words @Files | Out-Host
if ($LASTEXITCODE) { throw "signtool: exit $LASTEXITCODE" }
return $true
