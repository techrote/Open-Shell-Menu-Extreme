# UXUI-Extreme: compile source without executing or registering a shell component.
# Requires Windows, VS 2022 C++/ATL, SDK 10.0.22621.0 and NuGet restore access.
[CmdletBinding()]
param(
    [string]$SdkVersion = '10.0.22621.0',
    [string]$MsvcVersion = '',
    [ValidateRange(1, 8)][int]$BuildWorkers = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $repo
try {
    if ($env:OS -ne 'Windows_NT') { throw 'This build requires native Windows MSBuild.' }
    $source = (& git rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $source -notmatch '^[0-9a-f]{40}$') { throw 'Cannot resolve exact source commit.' }
    if (& git status --porcelain --untracked-files=no) { throw 'Build requires a clean tracked source tree.' }
    $tree = (& git rev-parse 'HEAD^{tree}').Trim()
    $version = '4.4.1000-extreme-' + $source.Substring(0, 12)
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (!(Test-Path -LiteralPath $vswhere)) { throw 'VS 2022 installer/vswhere is missing.' }
    $instances = @(& $vswhere -latest -version '[17.0,18.0)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.ATL -format json | ConvertFrom-Json)
    if ($instances.Count -ne 1) { throw 'Install VS 2022 Desktop C++ and ATL before building.' }
    $vs = $instances[0]
    $msbuild = Join-Path $vs.installationPath 'MSBuild/Current/Bin/MSBuild.exe'
    if (!$MsvcVersion) {
        $MsvcVersion = (Get-Content -LiteralPath (Join-Path $vs.installationPath 'VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
    }
    if ($MsvcVersion -notmatch '^14\.\d+\.\d+$') { throw 'Invalid MSVC tools version.' }
    $compiler = Join-Path $vs.installationPath "VC/Tools/MSVC/$MsvcVersion/bin/Hostx64/x64/cl.exe"
    $dumpbin = Join-Path $vs.installationPath "VC/Tools/MSVC/$MsvcVersion/bin/Hostx64/x64/dumpbin.exe"
    if (!(Test-Path -LiteralPath $compiler)) { throw "MSVC $MsvcVersion is not installed." }
    $sdkHeader = Join-Path ${env:ProgramFiles(x86)} "Windows Kits/10/Include/$SdkVersion/um/Windows.h"
    if (!(Test-Path -LiteralPath $sdkHeader)) { throw "SDK $SdkVersion is not installed." }
    $artifactRoot = Join-Path $repo 'artifacts'
    $logs = Join-Path $artifactRoot 'logs'
    $checkpoint = Join-Path $artifactRoot 'native-checkpoint'
    New-Item -ItemType Directory -Force -Path $logs, $checkpoint | Out-Null
    # No arbitrary output directory is removed; stale compiled files cannot enter a clean package.
    if (Get-ChildItem -LiteralPath $checkpoint -Force) { throw 'artifacts/native-checkpoint already contains a build; move it before rebuilding.' }
    $vs | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $logs 'visual-studio.json') -Encoding utf8
    $common = @('/nologo', '/verbosity:minimal', "/m:$BuildWorkers", '/p:Configuration=Setup', '/p:Platform=x64', "/p:WindowsTargetPlatformVersion=$SdkVersion", "/p:VCToolsVersion=$MsvcVersion", "/p:ExtremeSourceCommit=$source", '/p:CS_VERSION=4.4.1000', "/p:CS_VERSION_ORIG=$version")
    & $msbuild 'Src/OpenShell.sln' '/t:Restore' '/p:RestorePackagesConfig=true' @common "/bl:$logs/restore.binlog"
    if ($LASTEXITCODE -ne 0) { throw "NuGet restore failed ($LASTEXITCODE)." }
    # Setup configuration disables the upstream RegisterOutput=true post-link tasks.
    # Build through the solution so dependencies get their upstream configuration mappings.
    & $msbuild 'Src/OpenShell.sln' '/t:StartMenu;ClassicExplorer' @common "/bl:$logs/native-x64.binlog"
    if ($LASTEXITCODE -ne 0) { throw "Native build failed ($LASTEXITCODE)." }
    # Skin resources are architecture-neutral DLLs loaded with LOAD_LIBRARY_AS_DATAFILE.
    $skinProjects = Get-ChildItem -Path 'Src/Skins/*/*.vcxproj' | Sort-Object FullName
    $skinArtifacts = @()
    $skinNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    foreach ($skin in $skinProjects) {
        [xml]$definition = Get-Content -LiteralPath $skin.FullName -Raw
        $nameNode = $definition.SelectSingleNode("//*[local-name()='TargetName']")
        $extensionNode = $definition.SelectSingleNode("//*[local-name()='TargetExt']")
        if (!$nameNode -or !$extensionNode -or $nameNode.InnerText -match '[\\/:*?"<>|]' -or $extensionNode.InnerText -notin @('.skin', '.skin7')) { throw "Unresolved skin output: $($skin.Name)" }
        $skinName = $nameNode.InnerText + $extensionNode.InnerText
        if (!$skinNames.Add($skinName)) { throw "Duplicate native skin output: $skinName" }
        & $msbuild $skin.FullName '/nologo' '/verbosity:minimal' '/p:Configuration=Resource' '/p:Platform=Win32' "/p:WindowsTargetPlatformVersion=$SdkVersion" "/p:VCToolsVersion=$MsvcVersion"
        if ($LASTEXITCODE -ne 0) { throw "Skin build failed: $($skin.Name)." }
        $skinBinary = Join-Path $repo "build/bin/Skins/$skinName"
        if (!(Test-Path -LiteralPath $skinBinary)) { throw "Missing compiled skin: $skinName" }
        $skinArtifacts += [ordered]@{path=$skinName;sha256=(Get-FileHash -LiteralPath $skinBinary -Algorithm SHA256).Hash.ToLowerInvariant();bytes=(Get-Item -LiteralPath $skinBinary).Length}
    }
    $nativeFiles = @('StartMenu.exe', 'StartMenuDLL.dll', 'StartMenuHelper64.dll', 'ClassicExplorer64.dll')
    $manifestFiles = @()
    foreach ($name in $nativeFiles) {
        $binary = Join-Path $repo "build/bin/Setup64/$name"
        if (!(Test-Path -LiteralPath $binary)) { throw "Missing built binary: $name." }
        # Inspect actual output imports. This is an updater transport check, not a proof
        # that Windows shell APIs can never access user-requested network resources.
        $imports = & $dumpbin /nologo /imports $binary
        if ($LASTEXITCODE -ne 0) { throw "Cannot inspect imports for $name." }
        $imports | Set-Content -LiteralPath (Join-Path $logs "$name.imports.txt") -Encoding utf8
        if ($imports -match '\b(InternetOpen[AW]?|InternetConnect[AW]?|HttpSendRequest[AW]?|HttpOpenRequest[AW]?|WinHttpSendRequest)\b') {
            throw "Updater transport import present in $name."
        }
        $signature = Get-AuthenticodeSignature -LiteralPath $binary
        if ($signature.Status -ne 'NotSigned') { throw "Expected unsigned fork binary: $name ($($signature.Status))." }
        Copy-Item -LiteralPath $binary -Destination $checkpoint
        $manifestFiles += [ordered]@{path=$name; sha256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash.ToLowerInvariant(); bytes=(Get-Item -LiteralPath $binary).Length}
    }
    $skins = Join-Path $checkpoint 'Skins'
    New-Item -ItemType Directory -Path $skins | Out-Null
    foreach ($skin in $skinArtifacts) {
        Copy-Item -LiteralPath (Join-Path $repo ("build/bin/Skins/" + $skin.path)) -Destination $skins
    }
    Copy-Item -LiteralPath 'Src/StartMenu/StartMenuL10N.ini', 'Src/StartMenu/StartMenuHelper/StartMenuHelperL10N.ini', 'Src/ClassicExplorer/ExplorerL10N.ini', 'LICENSE' -Destination $checkpoint
    $receipt = [ordered]@{
        schemaVersion = 1
        product = 'Open-Shell-Menu-Extreme native compilation checkpoint'
        qualification = 'compiled-only; do not execute these shell binaries on a daily machine'
        source = [ordered]@{repository='techrote/Open-Shell-Menu-Extreme'; commit=$source; tree=$tree; cleanTrackedTree=$true}
        toolchain = [ordered]@{visualStudio=$vs.installationVersion; platformToolset='v143'; msvc=$MsvcVersion; windowsSdk=$SdkVersion; msbuild=(Get-Item -LiteralPath $msbuild).VersionInfo.FileVersion; runnerImage=$env:ImageVersion}
        build = [ordered]@{configuration='Setup'; platform='x64'; productVersion=$version; runId=$env:GITHUB_RUN_ID; runAttempt=$env:GITHUB_RUN_ATTEMPT; createdUtc=[DateTime]::UtcNow.ToString('o')}
        safety = [ordered]@{signed=$false; installerExecuted=$false; shellRegistered=$false; updaterTransportImports=$false}
        files = $manifestFiles
        skins = $skinArtifacts
    }
    $receipt | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $checkpoint 'build-receipt.json') -Encoding utf8
    'COMPILATION CHECKPOINT. These files are not a host-safe portable shell. Use only the isolated evaluator launcher when packaged; physical shell acceptance is pending.' | Set-Content -LiteralPath (Join-Path $checkpoint 'READ-ME-FIRST.txt') -Encoding utf8
    Copy-Item -LiteralPath (Join-Path $logs 'visual-studio.json') -Destination $checkpoint
    Write-Host "Compiled unsigned x64 source $source without running or registering shell components."
} finally {
    Pop-Location
}
