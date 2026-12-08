# UXUI-Extreme: verify source receipt and every packaged byte before execution.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$PackageRoot,
    [string]$ExpectedSource = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $PackageRoot).Path.TrimEnd([char[]]'\/')
$manifestPath = Join-Path $root 'package-manifest.json'
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if ($manifest.schemaVersion -ne 1) { throw 'Unsupported evaluator package schema.' }
if ($manifest.source.commit -notmatch '^[0-9a-f]{40}$' -or $manifest.source.tree -notmatch '^[0-9a-f]{40}$') { throw 'Package has no valid source identity.' }
if ($ExpectedSource -and $manifest.source.commit -cne $ExpectedSource) { throw 'Package does not match the requested source commit.' }
if ($manifest.source.repository -cne 'techrote/Open-Shell-Menu-Extreme') { throw 'Unexpected package repository.' }
if ($manifest.qualification -cne 'isolated-evaluator; physical-shell-qualification-pending') { throw 'Unexpected evaluator qualification scope.' }
if (@($manifest.files).Count -lt 1) { throw 'Package manifest is empty.' }
$seen = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
foreach ($entry in $manifest.files) {
    $relative = [string]$entry.path
    # File paths are portable manifest paths, never drive, UNC, traversal or wildcard paths.
    if (!$relative -or $relative -match '[\\:\x00<>"|?*]' -or $relative.StartsWith('/') -or $relative.EndsWith('/')) { throw "Invalid package path: $relative" }
    $parts = $relative.Split('/')
    if (@($parts | Where-Object { !$_ -or $_ -eq '.' -or $_ -eq '..' -or $_.EndsWith(' ') -or $_.EndsWith('.') -or $_ -match '^(?i:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$)' }).Count) { throw "Invalid package path component: $relative" }
    if (!$seen.Add($relative)) { throw "Duplicate package path: $relative" }
    if ($entry.sha256 -notmatch '^[0-9a-f]{64}$') { throw "Invalid SHA-256 for $relative." }
    $candidate = $root
    foreach ($part in $parts) {
        $candidate = Join-Path $candidate $part
        $item = Get-Item -LiteralPath $candidate -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Package path is a reparse point: $relative" }
    }
    if ($item.PSIsContainer) { throw "Expected a file: $relative" }
    if ($item.Length -ne [long]$entry.bytes) { throw "Package length mismatch: $relative" }
    $actual = (Get-FileHash -LiteralPath $candidate -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -cne $entry.sha256) { throw "Package checksum mismatch: $relative" }
}
# The marker is consumed by the native guard before settings or DLL initialization.
foreach ($required in @('EVALUATOR-ONLY', 'ExtremeEvaluator.exe', 'StartMenu.exe', 'StartMenuDLL.dll', 'build-receipt.json')) {
    if (!$seen.Contains($required)) { throw "Evaluator runtime is incomplete: $required." }
}
if ($seen.Contains('Update.exe')) { throw 'Updater is not part of this evaluator.' }
$receipt = Get-Content -LiteralPath (Join-Path $root 'build-receipt.json') -Raw | ConvertFrom-Json
if ($receipt.source.commit -cne $manifest.source.commit -or $receipt.source.tree -cne $manifest.source.tree) { throw 'Build receipt and package source identity differ.' }
Write-Host "Verified $($seen.Count) files for source $($manifest.source.commit)."
$manifest
