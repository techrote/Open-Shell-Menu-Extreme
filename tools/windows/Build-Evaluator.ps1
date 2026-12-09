# UXUI-Extreme: source-bound isolated evaluator; no installation or shell registration.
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
    & (Join-Path $PSScriptRoot 'Build-Native.ps1') -SdkVersion $SdkVersion -MsvcVersion $MsvcVersion -BuildWorkers $BuildWorkers
    $checkpoint = Join-Path $repo 'artifacts/native-checkpoint'
    $receipt = Get-Content -LiteralPath (Join-Path $checkpoint 'build-receipt.json') -Raw | ConvertFrom-Json
    $source = $receipt.source.commit
    $vs = Get-Content -LiteralPath (Join-Path $checkpoint 'visual-studio.json') -Raw | ConvertFrom-Json
    $MsvcVersion = $receipt.toolchain.msvc
    $msbuild = Join-Path $vs.installationPath 'MSBuild/Current/Bin/MSBuild.exe'
    $logs = Join-Path $repo 'artifacts/logs'
    $nodeVersion = (& node --version | Out-String).Trim()
    if ($LASTEXITCODE -ne 0 -or $nodeVersion -notmatch '^v[0-9]+\.[0-9]+\.[0-9]+') { throw 'Cannot record the actual skin-generator Node.js version.' }
    $gitVersion = (& git --version | Out-String).Trim()
    if ($LASTEXITCODE -ne 0 -or !$gitVersion) { throw 'Cannot record the actual Git version.' }
    $receipt.toolchain | Add-Member -NotePropertyName node -NotePropertyValue $nodeVersion -Force
    $receipt.toolchain | Add-Member -NotePropertyName git -NotePropertyValue $gitVersion -Force
    $receipt | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $checkpoint 'build-receipt.json') -Encoding utf8
    & node --test 'tests/extreme_skins.test.mjs'
    if ($LASTEXITCODE -ne 0) { throw 'Extreme skin generator contracts failed.' }
    & node 'tools/generate_extreme_skins.mjs' --output-root 'Src/Skins/Extreme/generated'
    if ($LASTEXITCODE -ne 0) { throw 'Extreme skin generation failed.' }
    & $msbuild 'Src/Skins/Extreme/generated/ExtremeSkins.proj' '/nologo' '/verbosity:minimal' '/p:Configuration=Resource' '/p:Platform=Win32' "/p:WindowsTargetPlatformVersion=$SdkVersion" "/p:VCToolsVersion=$MsvcVersion" "/bl:$logs/extreme-skins.binlog"
    if ($LASTEXITCODE -ne 0) { throw 'Extreme native skin resource build failed.' }
    & $msbuild 'Src/ExtremeEvaluator/ExtremeEvaluator.vcxproj' '/nologo' '/verbosity:minimal' "/m:$BuildWorkers" '/p:Configuration=Release' '/p:Platform=x64' "/p:WindowsTargetPlatformVersion=$SdkVersion" "/p:VCToolsVersion=$MsvcVersion" "/p:ExtremeSourceCommit=$source" '/p:CS_VERSION=4.4.1000' "/p:CS_VERSION_ORIG=$($receipt.build.productVersion)" "/bl:$logs/evaluator.binlog"
    if ($LASTEXITCODE -ne 0) { throw 'Native evaluator build failed.' }

    # These tests exercise extracted production algorithms without loading shell DLLs.
    $toolRoot = Join-Path $vs.installationPath "VC/Tools/MSVC/$MsvcVersion"
    $sdkRoot = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10'
    $compiler = Join-Path $toolRoot 'bin/Hostx64/x64/cl.exe'
    $testOutput = Join-Path $repo 'artifacts/native-tests'
    New-Item -ItemType Directory -Force -Path $testOutput | Out-Null
    $testSources = @('Tests/Menu/search_contract.cpp', 'Tests/Menu/presets_contract.cpp')
    foreach ($testSource in $testSources) {
        if (!(Test-Path -LiteralPath $testSource)) { throw "Required native contract source is missing: $testSource" }
        $name = [IO.Path]::GetFileNameWithoutExtension($testSource)
        $executable = Join-Path $testOutput "$name.exe"
        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = $compiler
        $psi.Arguments = '/nologo /EHsc /std:c++20 /W4 /O2 /MT "/Fe:' + $executable + '" "/Fo:' + (Join-Path $testOutput "$name.obj") + '" "' + (Join-Path $repo $testSource) + '" /link /INCREMENTAL:NO'
        $psi.WorkingDirectory = $repo
        $psi.UseShellExecute = $false
        $psi.EnvironmentVariables['PATH'] = (Split-Path -Parent $compiler) + ';' + $env:PATH
        $psi.EnvironmentVariables['INCLUDE'] = "$toolRoot/include;$sdkRoot/Include/$SdkVersion/ucrt;$sdkRoot/Include/$SdkVersion/shared;$sdkRoot/Include/$SdkVersion/um;$sdkRoot/Include/$SdkVersion/winrt"
        $psi.EnvironmentVariables['LIB'] = "$toolRoot/lib/x64;$sdkRoot/Lib/$SdkVersion/ucrt/x64;$sdkRoot/Lib/$SdkVersion/um/x64"
        $process = [Diagnostics.Process]::Start($psi)
        if (!$process.WaitForExit(120000)) { $process.Kill(); throw "Native contract compilation timed out: $name" }
        if ($process.ExitCode -ne 0) { throw "Native contract compilation failed: $name" }
        $process.Dispose()
        $process = Start-Process -FilePath $executable -WorkingDirectory $testOutput -PassThru -NoNewWindow
        if (!$process.WaitForExit(60000)) { $process.Kill(); throw "Native contract timed out: $name" }
        if ($process.ExitCode -ne 0) { throw "Native contract failed: $name ($($process.ExitCode))" }
        $process.Dispose()
    }
    & (Join-Path $PSScriptRoot 'Test-PackageContract.ps1')
    & (Join-Path $PSScriptRoot 'Test-SandboxConfiguration.ps1')
    & (Join-Path $PSScriptRoot 'Package-Evaluator.ps1') -ExpectedSource $source
} finally {
    Pop-Location
}
