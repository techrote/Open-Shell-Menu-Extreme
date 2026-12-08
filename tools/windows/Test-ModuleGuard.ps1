# UXUI-Extreme: bounded callers run this negative loader test in a disposable machine.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$PackageRoot,
    [Parameter(Mandatory = $true)][string]$OutputPath,
    [Parameter(Mandatory = $true)][ValidatePattern('^[0-9a-f]{40}$')][string]$ExpectedSource
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$ciHost = $env:GITHUB_ACTIONS -eq 'true' -and $env:RUNNER_ENVIRONMENT -eq 'github-hosted'
$sandboxHost = $env:USERNAME -ieq 'WDAGUtilityAccount'
if ((!$ciHost -and !$sandboxHost) -or ![Environment]::Is64BitProcess) {
    throw 'Direct module refusal is tested only in a 64-bit disposable Windows process.'
}
$package = (Resolve-Path -LiteralPath $PackageRoot).Path
if (!(Test-Path -LiteralPath (Join-Path $package 'EVALUATOR-ONLY') -PathType Leaf)) {
    throw 'The evaluator marker is required for the direct DLL guard test.'
}
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class ExtremeModuleGuardNative
{
    [DllImport("kernel32.dll", ExactSpelling = true)]
    public static extern uint SetErrorMode(uint mode);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
    public static extern IntPtr LoadLibraryExW(string path, IntPtr file, uint flags);
}
'@
# Process-local only: suppress loader critical-error and crash dialogs so a denied
# initialization returns to this child. The parent still imposes a hard deadline.
[void][ExtremeModuleGuardNative]::SetErrorMode(0x8003)
foreach ($name in @('GITHUB_ACTIONS', 'RUNNER_ENVIRONMENT', 'OPEN_SHELL_EXTREME_DISPOSABLE_SESSION')) {
    [Environment]::SetEnvironmentVariable($name, $null, 'Process')
}
$results = @()
foreach ($name in @('StartMenuDLL.dll', 'ClassicExplorer64.dll', 'StartMenuHelper64.dll')) {
    $path = Join-Path $package $name
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Guard specimen is missing: $name" }
    # Resolve imports from the explicit DLL directory and system/application defaults.
    # Do not use a data/resource mapping: DllMain must actually run and reject attach.
    $module = [ExtremeModuleGuardNative]::LoadLibraryExW($path, [IntPtr]::Zero, 0x1100)
    $nativeError = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
    $loaded = $module -ne [IntPtr]::Zero
    $results += [ordered]@{module=$name;loaded=$loaded;win32Error=$nativeError;expectedWin32Error=1114;rejected=(!$loaded -and $nativeError -eq 1114)}
    [ordered]@{
        schemaVersion=1
        sourceCommit=$ExpectedSource
        process=[Diagnostics.Process]::GetCurrentProcess().ProcessName
        method='LoadLibraryExW actual marked DLL initialization in an unauthorized process'
        results=$results
    } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $OutputPath -Encoding utf8
    if ($loaded) {
        # Do not FreeLibrary a module that may have started an initialization thread.
        # Exiting this disposable child terminates every such thread.
        [Environment]::Exit(3)
    }
}
if (@($results | Where-Object { !$_.rejected }).Count) { exit 4 }
exit 0
