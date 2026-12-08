# UXUI-Extreme: host launcher. It writes a .wsb file and an evidence directory only.
[CmdletBinding()]
param([switch]$PrepareOnly)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$package = $PSScriptRoot
$manifest = & (Join-Path $package 'Verify-Package.ps1') -PackageRoot $package
$sandbox = Join-Path $env:WINDIR 'System32/WindowsSandbox.exe'
if (!(Test-Path -LiteralPath $sandbox)) {
    throw 'Windows Sandbox is not enabled on this computer. Enable Windows Sandbox yourself before launching. No Windows feature or production setting has been changed. Physical shell testing requires a separate snapshot VM.'
}
if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'This evaluator package is qualified for Windows x64 only.' }
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$evidence = Join-Path $package "Evidence/$stamp"
New-Item -ItemType Directory -Force -Path $evidence | Out-Null
. (Join-Path $package 'SandboxConfig.ps1')
$configuration = New-ExtremeSandboxConfiguration -PackagePath $package -EvidencePath $evidence
$wsb = Join-Path $evidence 'Open-Shell-Extreme.wsb'
$configuration | Set-Content -LiteralPath $wsb -Encoding utf8
Write-Host "Source: $($manifest.source.commit)"
Write-Host 'The native menu and settings will run in a disposable Windows Sandbox.'
Write-Host "Captures and reports will be saved to: $evidence"
Write-Host 'Closing Windows Sandbox discards all of its shell/settings changes.'
if (!$PrepareOnly) { Start-Process -FilePath $sandbox -ArgumentList ('"' + $wsb + '"') }
