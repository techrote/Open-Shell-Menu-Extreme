# UXUI-Extreme: adversarial manifest fixtures; never executes any packaged binary.
[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ('OpenShellExtreme-contract-' + [Guid]::NewGuid().ToString('N'))
$source = 'a' * 40
$tree = 'b' * 40
$verify = Join-Path $PSScriptRoot 'Verify-Package.ps1'
$caseCount = 0
function Write-FixtureManifest {
    param([object[]]$Files)
    [ordered]@{
        schemaVersion=1
        source=[ordered]@{repository='techrote/Open-Shell-Menu-Extreme';commit=$source;tree=$tree}
        qualification='isolated-evaluator; physical-shell-qualification-pending'
        files=$Files
    } | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $root 'package-manifest.json') -Encoding utf8
}
function Get-FixtureEntries {
    @(Get-ChildItem -LiteralPath $root -File | Where-Object Name -ne 'package-manifest.json' | ForEach-Object {
        [ordered]@{path=$_.Name;sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant();bytes=$_.Length}
    })
}
function Expect-Rejection {
    param([string]$Name, [scriptblock]$Action, [string]$Pattern)
    try { & $Action; throw "Case unexpectedly accepted: $Name" }
    catch {
        if ($_.Exception.Message -notmatch $Pattern) { throw "Case '$Name' failed for an unexpected reason: $($_.Exception.Message)" }
        Write-Host "PASS: rejects $Name"
        $script:caseCount++
    }
}
try {
    New-Item -ItemType Directory -Path $root | Out-Null
    foreach ($name in @('EVALUATOR-ONLY','ExtremeEvaluator.exe','StartMenu.exe','StartMenuDLL.dll')) {
        [IO.File]::WriteAllBytes((Join-Path $root $name), [byte[]](1,2,3,4))
    }
    [ordered]@{source=[ordered]@{commit=$source;tree=$tree}} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $root 'build-receipt.json') -Encoding utf8
    $valid = Get-FixtureEntries
    Write-FixtureManifest -Files $valid
    & $verify -PackageRoot $root -ExpectedSource $source | Out-Null
    $caseCount++
    Write-Host 'PASS: accepts intact fixture'
    Expect-Rejection 'wrong source' { & $verify -PackageRoot $root -ExpectedSource ('c' * 40) | Out-Null } 'does not match'
    [IO.File]::WriteAllBytes((Join-Path $root 'StartMenu.exe'), [byte[]](4,3,2,1))
    Expect-Rejection 'same-length binary mutation' { & $verify -PackageRoot $root | Out-Null } 'checksum mismatch'
    [IO.File]::WriteAllBytes((Join-Path $root 'StartMenu.exe'), [byte[]](1,2,3,4))
    $traversal = [ordered]@{path='../outside';sha256=('a'*64);bytes=0}
    Write-FixtureManifest -Files @($valid + @($traversal))
    Expect-Rejection 'path traversal' { & $verify -PackageRoot $root | Out-Null } 'Invalid package path component'
    $stream = [ordered]@{path='StartMenu.exe:stream';sha256=('a'*64);bytes=0}
    Write-FixtureManifest -Files @($valid + @($stream))
    Expect-Rejection 'alternate data stream' { & $verify -PackageRoot $root | Out-Null } 'Invalid package path'
    $duplicate = [ordered]@{path='STARTMENU.EXE';sha256=$valid[0].sha256;bytes=4}
    Write-FixtureManifest -Files @($valid + @($duplicate))
    Expect-Rejection 'case-insensitive duplicate' { & $verify -PackageRoot $root | Out-Null } 'Duplicate package path'
    Write-FixtureManifest -Files @($valid | Where-Object { $_.path -ne 'EVALUATOR-ONLY' })
    Expect-Rejection 'missing isolation marker' { & $verify -PackageRoot $root | Out-Null } 'incomplete'
    [IO.File]::WriteAllBytes((Join-Path $root 'Update.exe'), [byte[]](1,2,3,4))
    Write-FixtureManifest -Files (Get-FixtureEntries)
    Expect-Rejection 'unexpected updater' { & $verify -PackageRoot $root | Out-Null } 'Updater is not part'
    Remove-Item -LiteralPath (Join-Path $root 'Update.exe')
    [ordered]@{source=[ordered]@{commit=('d'*40);tree=$tree}} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $root 'build-receipt.json') -Encoding utf8
    Write-FixtureManifest -Files (Get-FixtureEntries)
    Expect-Rejection 'receipt source mismatch' { & $verify -PackageRoot $root | Out-Null } 'identity differ'
    Write-Host "Package contracts: $caseCount cases passed."
} finally {
    if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}
