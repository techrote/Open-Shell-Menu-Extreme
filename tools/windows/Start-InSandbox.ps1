# UXUI-Extreme: runs inside the disposable sandbox; never on the daily desktop.
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
try {
    if ($env:USERNAME -ine 'WDAGUtilityAccount') { throw 'This entry point requires Windows Sandbox.' }
    $source = 'C:\ExtremePackage'
    $destination = 'C:\OpenShellExtreme'
    $manifest = & (Join-Path $source 'Verify-Package.ps1') -PackageRoot $source
    if (Test-Path -LiteralPath $destination) { throw 'Evaluator workspace already exists; start a fresh sandbox.' }
    New-Item -ItemType Directory -Path $destination | Out-Null
    # Copy exactly the manifest, never host Evidence directories or arbitrary extra files.
    foreach ($entry in $manifest.files) {
        $target = Join-Path $destination $entry.path
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
        Copy-Item -LiteralPath (Join-Path $source $entry.path) -Destination $target
    }
    Copy-Item -LiteralPath (Join-Path $source 'package-manifest.json') -Destination $destination
    & (Join-Path $destination 'Verify-Package.ps1') -PackageRoot $destination -ExpectedSource $manifest.source.commit | Out-Null
    # The workbench's native guard independently verifies the environment before loading DLLs.
    $env:OPEN_SHELL_EXTREME_EVIDENCE = 'C:\ExtremeEvidence'
    Start-Process -FilePath (Join-Path $destination 'ExtremeEvaluator.exe') -WorkingDirectory $destination -Wait
} catch {
    $failure = $_.Exception.Message
    if (Test-Path -LiteralPath 'C:\ExtremeEvidence') { $failure | Set-Content -LiteralPath 'C:\ExtremeEvidence\launcher-failure.txt' -Encoding utf8 }
    Add-Type -AssemblyName System.Windows.Forms
    [Windows.Forms.MessageBox]::Show($failure, 'Open-Shell Extreme evaluator could not start', 'OK', 'Error') | Out-Null
    exit 1
}
