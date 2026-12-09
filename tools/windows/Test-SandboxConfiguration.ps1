# UXUI-Extreme: test the serialized boundary without launching Windows Sandbox.
[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'SandboxConfig.ps1')
$package = 'C:\Tests\O''Brien & Sons\Evaluator'
$evidence = $package + '\Evidence\20261208-001'
[xml]$document = New-ExtremeSandboxConfiguration -PackagePath $package -EvidencePath $evidence
$config = $document.Configuration
foreach ($name in @('vGPU','Networking','AudioInput','VideoInput','ClipboardRedirection','PrinterRedirection')) {
    if ($config.$name -cne 'Disable') { throw "Sandbox restriction missing: $name" }
}
if ($config.ProtectedClient -cne 'Enable' -or $config.MemoryInMB -cne '4096') { throw 'Sandbox resource/security settings differ.' }
$folders = @($config.MappedFolders.MappedFolder)
if ($folders.Count -ne 2 -or $folders[0].HostFolder -cne $package -or $folders[0].ReadOnly -cne 'true' -or $folders[1].HostFolder -cne $evidence -or $folders[1].ReadOnly -cne 'false') { throw 'Sandbox mappings did not preserve the intended access boundary or escaped paths.' }
if ($config.LogonCommand.Command -cne 'powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File C:\ExtremePackage\Start-InSandbox.ps1') { throw 'Unexpected sandbox command.' }
$rejected = 0
foreach ($bad in @(
    @('relative', 'relative\Evidence\run'),
    @('\\server\share', '\\server\share\Evidence\run'),
    @('C:\Tests\Evaluator', 'C:\Users'),
    @('C:\Tests\Evaluator', 'C:\Tests\Evaluator\Evidence\..\outside')
)) {
    try {
        New-ExtremeSandboxConfiguration -PackagePath $bad[0] -EvidencePath $bad[1] | Out-Null
        throw 'Unsafe mapping was accepted.'
    } catch {
        if ($_.Exception.Message -eq 'Unsafe mapping was accepted.') { throw }
        $rejected++
    }
}
if ($rejected -ne 4) { throw 'Sandbox mapping rejection matrix incomplete.' }
Write-Host 'Sandbox configuration: escaped-path roundtrip, exact restrictions and four unsafe mapping cases passed.'

if ([Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT) {
    $testRoot = Join-Path ([IO.Path]::GetTempPath()) ('ExtremeSandboxPath-' + [Guid]::NewGuid().ToString('N'))
    $testPackage = Join-Path $testRoot 'Package'
    $outside = Join-Path $testRoot 'Outside'
    [void][IO.Directory]::CreateDirectory($testPackage)
    [void][IO.Directory]::CreateDirectory($outside)
    try {
        $run = New-ExtremeSandboxEvidenceDirectory -PackagePath $testPackage -RunName 'fresh-run'
        if (!(Test-Path -LiteralPath $run -PathType Container)) { throw 'Fresh evidence directory was not created.' }
        $collisionRejected = $false
        try { New-ExtremeSandboxEvidenceDirectory -PackagePath $testPackage -RunName 'fresh-run' | Out-Null }
        catch { $collisionRejected = $true }
        if (!$collisionRejected) { throw 'Existing evidence directory was reused.' }
        [IO.Directory]::Delete($run)
        $evidenceRoot = Join-Path $testPackage 'Evidence'
        [IO.Directory]::Delete($evidenceRoot)
        New-Item -ItemType Junction -Path $evidenceRoot -Target $outside | Out-Null
        $junctionRejected = $false
        try { New-ExtremeSandboxEvidenceDirectory -PackagePath $testPackage -RunName 'must-not-escape' | Out-Null }
        catch { $junctionRejected = $true }
        if (!$junctionRejected -or @(Get-ChildItem -LiteralPath $outside -Force).Count) { throw 'Evidence junction escaped the declared output boundary.' }
        [IO.Directory]::Delete($evidenceRoot)
        Write-Host 'Sandbox output path: fresh allocation, collision refusal and actual NTFS junction refusal passed.'
    } finally {
        if (Test-Path -LiteralPath $testRoot) { Remove-Item -LiteralPath $testRoot -Recurse -Force }
    }
}
