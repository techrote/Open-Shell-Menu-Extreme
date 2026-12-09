# UXUI-Extreme: package only the exact build, with a native isolation marker.
[CmdletBinding()]
param([Parameter(Mandatory = $true)][ValidatePattern('^[0-9a-f]{40}$')][string]$ExpectedSource)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$checkpoint = Join-Path $repo 'artifacts/native-checkpoint'
$receipt = Get-Content -LiteralPath (Join-Path $checkpoint 'build-receipt.json') -Raw | ConvertFrom-Json
if ($receipt.source.commit -cne $ExpectedSource) { throw 'Native checkpoint source does not match evaluator packaging request.' }
$actualSource = (& git -C $repo rev-parse HEAD).Trim()
if ($actualSource -cne $ExpectedSource -or (& git -C $repo status --porcelain --untracked-files=no)) { throw 'Packaging requires the clean tracked source used for compilation.' }
$package = Join-Path $repo 'artifacts/evaluator'
if (Test-Path -LiteralPath $package) { throw 'artifacts/evaluator already exists; move the previous package before rebuilding.' }
New-Item -ItemType Directory -Path $package | Out-Null
foreach ($name in @('StartMenu.exe', 'StartMenuDLL.dll', 'StartMenuHelper64.dll', 'ClassicExplorer64.dll', 'StartMenuL10N.ini', 'StartMenuHelperL10N.ini', 'ExplorerL10N.ini', 'LICENSE', 'build-receipt.json', 'visual-studio.json')) {
    Copy-Item -LiteralPath (Join-Path $checkpoint $name) -Destination $package
}
# Recheck native checkpoint bytes so old/copied binaries cannot acquire a new receipt.
foreach ($entry in $receipt.files) {
    $file = Join-Path $package $entry.path
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -cne $entry.sha256) { throw "Native checkpoint changed: $($entry.path)." }
}
$workbench = Join-Path $repo 'build/bin/Release64/ExtremeEvaluator.exe'
if (!(Test-Path -LiteralPath $workbench)) { throw 'The native evaluator was not compiled.' }
if ((Get-AuthenticodeSignature -LiteralPath $workbench).Status -ne 'NotSigned') { throw 'Expected an unsigned native evaluator.' }
Copy-Item -LiteralPath $workbench -Destination $package
$skins = Join-Path $package 'Skins'
New-Item -ItemType Directory -Path $skins | Out-Null
foreach ($skin in $receipt.skins) {
    $file = Join-Path $checkpoint ("Skins/" + $skin.path)
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -cne $skin.sha256) { throw "Native checkpoint skin changed: $($skin.path)." }
    Copy-Item -LiteralPath $file -Destination $skins
}
$inventory = Get-Content -LiteralPath (Join-Path $repo 'Src/Skins/Extreme/generated/generated-inventory.json') -Raw | ConvertFrom-Json
$extremeNames = @($inventory.families | ForEach-Object { $_.files })
$uniqueNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
if ($extremeNames.Count -ne 6) { throw 'The generated inventory must identify all six Extreme skin resources.' }
foreach ($name in $extremeNames) {
    if ($name -notmatch '^Extreme [A-Za-z0-9 -]+\.skin7?$' -or !$uniqueNames.Add($name)) { throw "Invalid or duplicate generated skin output: $name" }
    $file = Join-Path $repo ("build/bin/Skins/" + $name)
    if (!(Test-Path -LiteralPath $file)) { throw "The generated skin was not compiled: $name" }
    Copy-Item -LiteralPath $file -Destination $skins
}
foreach ($name in @('Evaluate.cmd', 'Evaluate.ps1', 'Start-InSandbox.ps1', 'SandboxConfig.ps1', 'Verify-Package.ps1', 'Capture-Evaluator.ps1', 'Test-ModuleGuard.ps1')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $package
}
'Isolated evaluator only. Keep this file beside every supplied native executable and DLL. It is an accidental-launch guard, not cryptographic VM attestation.' | Set-Content -LiteralPath (Join-Path $package 'EVALUATOR-ONLY') -Encoding ascii
$documentation = Join-Path $package 'Documentation'
New-Item -ItemType Directory -Path $documentation | Out-Null
foreach ($name in @('WINDOWS-EVALUATOR.md', 'PHYSICAL-SHELL-QUALIFICATION.md', 'FORK-ARCHITECTURE.md', 'ENGINEERING-EVIDENCE.md', 'extreme-appearance.md')) {
    Copy-Item -LiteralPath (Join-Path $repo "docs/$name") -Destination $documentation
}
Copy-Item -LiteralPath (Join-Path $repo 'Docs/Extreme/Menu-workspaces.md') -Destination (Join-Path $documentation 'MENU-WORKSPACES.md')
$contracts = Join-Path $documentation 'contracts'
New-Item -ItemType Directory -Path $contracts | Out-Null
Copy-Item -LiteralPath (Join-Path $repo 'docs/contracts/appearance-v1.schema.json'), (Join-Path $repo 'docs/contracts/appearance-v1.example.json') -Destination $contracts
Copy-Item -LiteralPath (Join-Path $repo 'Src/Skins/Extreme/catalog.json'), (Join-Path $repo 'Src/Skins/Extreme/generated/generated-inventory.json'), (Join-Path $repo 'Src/Skins/Extreme/generated/generated-hashes.json') -Destination $documentation
# Source links in a compiled package resolve to the exact GitHub revision; local
# appearance contracts retain their relative links and are included beside the guide.
foreach ($document in Get-ChildItem -LiteralPath $documentation -Filter '*.md') {
    $text = Get-Content -LiteralPath $document.FullName -Raw
    $text = [Text.RegularExpressions.Regex]::Replace($text, '\]\((?:\.\./)+([^)#]+)(#[^)]*)?\)', [Text.RegularExpressions.MatchEvaluator]{
        param($match)
        return '](' + 'https://github.com/techrote/Open-Shell-Menu-Extreme/blob/' + $ExpectedSource + '/' + $match.Groups[1].Value + $match.Groups[2].Value + ')'
    })
    $text | Set-Content -LiteralPath $document.FullName -Encoding utf8
}
$readme = @"
OPEN-SHELL EXTREME - ISOLATED WINDOWS EVALUATOR
Source: $ExpectedSource
Tree: $($receipt.source.tree)
Windows x64, unsigned; statically linked C++ runtime.
Run Evaluate.cmd to open Windows Sandbox. Windows Sandbox must already be enabled.
The host launcher does not enable Windows features, install Open-Shell or change host settings.
Keep EVALUATOR-ONLY in place. Do not copy these shell binaries over an installed Open-Shell.
The editable native menu and settings live in the disposable sandbox.
Closing Sandbox discards its shell/settings changes. Captures remain under Evidence.
Read Documentation/MENU-WORKSPACES.md for workspace staging and search controls.
Read Documentation/WINDOWS-EVALUATOR.md before physical shell testing.
Owner acceptance, installation, logon, crash, uninstall and mixed-monitor DPI remain pending.
"@
$readme | Set-Content -LiteralPath (Join-Path $package 'READ-ME-FIRST.txt') -Encoding utf8
$files = @(Get-ChildItem -LiteralPath $package -File -Recurse | Sort-Object FullName | ForEach-Object {
    [ordered]@{path=$_.FullName.Substring($package.Length + 1).Replace('\','/'); sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(); bytes=$_.Length}
})
$manifest = [ordered]@{
    schemaVersion=1
    product='Open-Shell-Menu-Extreme isolated native evaluator'
    qualification='isolated-evaluator; physical-shell-qualification-pending'
    source=$receipt.source
    toolchain=$receipt.toolchain
    build=$receipt.build
    launch=[ordered]@{entry='Evaluate.cmd'; isolation='Windows Sandbox'; requiredOS='Windows 11 x64 with Windows Sandbox enabled'; hostSettingsChanged=$false; networkEnabled=$false; packageMapping='read-only'; evidenceMapping='read-write task-output folder'}
    files=$files
}
$manifest | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath (Join-Path $package 'package-manifest.json') -Encoding utf8
& (Join-Path $PSScriptRoot 'Verify-Package.ps1') -PackageRoot $package -ExpectedSource $ExpectedSource | Out-Null
$zipRoot = Join-Path $repo 'artifacts/evaluator-zip'
New-Item -ItemType Directory -Force -Path $zipRoot | Out-Null
$zip = Join-Path $zipRoot ("Open-Shell-Extreme-Evaluator-x64-" + $ExpectedSource.Substring(0,12) + '.zip')
Compress-Archive -Path (Join-Path $package '*') -DestinationPath $zip -CompressionLevel Optimal
(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant() + '  ' + [IO.Path]::GetFileName($zip) | Set-Content -LiteralPath ($zip + '.sha256') -Encoding ascii
Write-Host "Packaged isolated evaluator: $zip"
