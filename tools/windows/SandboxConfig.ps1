# UXUI-Extreme: pure .wsb serialization; no filesystem, process or settings effects.
function New-ExtremeSandboxConfiguration {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory = $true)][string]$PackagePath,
        [Parameter(Mandatory = $true)][string]$EvidencePath
    )
    $PackagePath = $PackagePath.Replace('/', '\')
    $EvidencePath = $EvidencePath.Replace('/', '\')
    foreach ($path in @($PackagePath, $EvidencePath)) {
        if ($path -notmatch '^[A-Za-z]:\\' -or $path -match '(^|\\)\.\.?(\\|$)' -or $path -match '[<>"|?*\x00]') {
            throw 'Sandbox mappings require absolute local Windows paths without traversal.'
        }
    }
    $package = $PackagePath.TrimEnd('\')
    $requiredPrefix = $package + '\Evidence\'
    if (!$EvidencePath.StartsWith($requiredPrefix, [StringComparison]::OrdinalIgnoreCase) -or $EvidencePath.Length -le $requiredPrefix.Length) {
        throw 'The writable sandbox mapping must be a new run folder under package Evidence.'
    }
    $escapedPackage = [Security.SecurityElement]::Escape($package)
    $escapedEvidence = [Security.SecurityElement]::Escape($EvidencePath)
    return @"
<Configuration>
  <vGPU>Disable</vGPU>
  <Networking>Disable</Networking>
  <AudioInput>Disable</AudioInput>
  <VideoInput>Disable</VideoInput>
  <ClipboardRedirection>Disable</ClipboardRedirection>
  <PrinterRedirection>Disable</PrinterRedirection>
  <ProtectedClient>Enable</ProtectedClient>
  <MemoryInMB>4096</MemoryInMB>
  <MappedFolders>
    <MappedFolder>
      <HostFolder>$escapedPackage</HostFolder>
      <SandboxFolder>C:\ExtremePackage</SandboxFolder>
      <ReadOnly>true</ReadOnly>
    </MappedFolder>
    <MappedFolder>
      <HostFolder>$escapedEvidence</HostFolder>
      <SandboxFolder>C:\ExtremeEvidence</SandboxFolder>
      <ReadOnly>false</ReadOnly>
    </MappedFolder>
  </MappedFolders>
  <LogonCommand>
    <Command>powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File C:\ExtremePackage\Start-InSandbox.ps1</Command>
  </LogonCommand>
</Configuration>
"@
}
