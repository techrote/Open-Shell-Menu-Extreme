# UXUI-Extreme: pure .wsb serialization plus bounded host evidence-directory allocation.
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

# Refuse aliases before creating the one writable host output. A lexical prefix
# alone cannot prove containment when an existing ancestor is a junction.
function Assert-ExtremeOrdinaryDirectory {
    param([Parameter(Mandatory = $true)][string]$Path)
    $directory = Get-Item -LiteralPath $Path -Force
    while ($null -ne $directory) {
        if (!($directory -is [IO.DirectoryInfo]) -or ($directory.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw 'Sandbox output requires ordinary local directories without junctions or symbolic links; move the package to a plain local folder.'
        }
        $directory = $directory.Parent
    }
}
function New-ExtremeSandboxEvidenceDirectory {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory = $true)][string]$PackagePath,
        [ValidatePattern('^$|^[A-Za-z0-9][A-Za-z0-9-]*$')][string]$RunName = ''
    )
    if ($PackagePath -notmatch '^[A-Za-z]:[\\/]') { throw 'Evidence allocation requires an absolute local Windows package path.' }
    $root = [IO.Path]::GetFullPath($PackagePath)
    Assert-ExtremeOrdinaryDirectory -Path $root
    $evidenceRoot = Join-Path $root 'Evidence'
    if (Test-Path -LiteralPath $evidenceRoot) {
        Assert-ExtremeOrdinaryDirectory -Path $evidenceRoot
    } else {
        [void][IO.Directory]::CreateDirectory($evidenceRoot)
        Assert-ExtremeOrdinaryDirectory -Path $evidenceRoot
    }
    if (!$RunName) {
        $RunName = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)
    }
    $run = Join-Path $evidenceRoot $RunName
    if (Test-Path -LiteralPath $run) { throw 'Sandbox output run directory already exists; no existing output will be reused.' }
    [void][IO.Directory]::CreateDirectory($run)
    Assert-ExtremeOrdinaryDirectory -Path $run
    return $run
}
