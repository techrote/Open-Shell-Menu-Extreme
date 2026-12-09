#requires -Version 7.2
# Diagnostic only: final2304 implementation plus one observer; reuse delivered host/resources.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$product = '2304b86b70465c832a708cf37615c9d6fa5c0209'
$productTree = '190d87f97590cc6b483cc0ae3f8ef63762b2c260'
$repository = 'techrote/Open-Shell-Menu-Extreme'
$diagnostic = (& git rev-parse HEAD).Trim()
$diagnosticTree = (& git rev-parse 'HEAD^{tree}').Trim()
if ($diagnostic -notmatch '^[0-9a-f]{40}$' -or (& git rev-parse ($product + '^{tree}')).Trim() -cne $productTree -or (& git status --porcelain --untracked-files=no)) { throw 'Exact source/tree identities or clean tracked state are missing.' }
$allowed = @('.github/workflows/witness-upstream-skins.yml','Src/StartMenu/StartMenuDLL/ExtremeSkinProbe.cpp','Src/StartMenu/StartMenuDLL/ExtremeUpstreamSkinProbe.h','tools/windows/Witness-UpstreamSkins.ps1')
$changed = @(& git diff --name-only $product HEAD)
if ($LASTEXITCODE -ne 0 -or $changed.Count -ne 4 -or @($changed | Where-Object { $_ -cnotin $allowed }).Count) { throw 'The diagnostic changed source outside the four reviewed observer/workflow paths.' }
$core = @()
foreach ($path in @('Src/StartMenu/StartMenuDLL/SkinManager.cpp','Src/StartMenu/StartMenuDLL/SkinManager.h','Src/Lib/SettingsParser.cpp','Src/Lib/SettingsParser.h','Src/StartMenu/StartMenuDLL/SkinDescription.txt','Src/StartMenu/StartMenuDLL/SkinDescription7.txt')) {
    $base = (& git rev-parse ($product + ':' + $path)).Trim()
    $current = (& git rev-parse ('HEAD:' + $path)).Trim()
    if ($LASTEXITCODE -ne 0 -or $base -cne $current) { throw "Shared native implementation differs from final2304: $path" }
    $core += [ordered]@{path=$path;productBlob=$base;diagnosticBlob=$current;sha256=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant();byteIdentical=$true}
}
$root = Join-Path $PWD 'artifacts/upstream-skin-witness'
if (Test-Path -LiteralPath $root) { throw 'Diagnostic staging must be fresh.' }
$evidence = Join-Path $root 'evidence'
$temporary = Join-Path $root 'temporary'
$package = Join-Path $temporary 'original-package'
$session = Join-Path $temporary 'diagnostic-session'
foreach ($directory in @($evidence,$temporary,$package,$session)) { [void][IO.Directory]::CreateDirectory($directory) }
function Hash([string]$Path) { return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant() }
function Copy-Entry($Entry,[string]$Path) {
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Path))
    $inputStream=$Entry.Open()
    $outputStream=[IO.File]::Open($Path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try { $inputStream.CopyTo($outputStream) }
    finally { $outputStream.Dispose();$inputStream.Dispose() }
}
function Safe-Entry($Entry) {
    $name=$Entry.FullName.TrimEnd('/')
    if (!$name -or $name.StartsWith('/') -or $name.Contains('\') -or $name -match '[:\x00-\x1f<>""|?*]' -or @($name.Split('/') | Where-Object { !$_ -or $_ -in @('.','..') -or $_ -match '[ .]$' }).Count) { throw 'Unsafe archive member.' }
    $attributes=[BitConverter]::ToUInt32([BitConverter]::GetBytes([int]$Entry.ExternalAttributes),0)
    if (($attributes -band 0x400) -or (($attributes -shr 16) -band 0xF000) -notin @(0,0x8000,0x4000)) { throw 'Archive member is a reparse point or unsupported file type.' }
}

# Verify the immutable delivered artifact before using any of its bytes.
$artifactId=16242386405
$artifactBytes=4522316
$artifactHash='182d4e83145f2b88a048de968ce577cf8cbb6b8ae0cc7ef346d7e40dee33fa5d'
$outer=Join-Path $temporary 'delivered-evaluator-artifact.zip'
$apiHandler=[Net.Http.HttpClientHandler]::new();$apiHandler.AllowAutoRedirect=$false
$api=[Net.Http.HttpClient]::new($apiHandler)
$api.DefaultRequestHeaders.Authorization=[Net.Http.Headers.AuthenticationHeaderValue]::new('Bearer',$env:GH_TOKEN)
$api.DefaultRequestHeaders.UserAgent.ParseAdd('Open-Shell-Extreme-Upstream-Skin-Witness/1')
$api.DefaultRequestHeaders.Accept.ParseAdd('application/vnd.github+json')
$api.DefaultRequestHeaders.Add('X-GitHub-Api-Version','2026-03-10')
$download=[Net.Http.HttpClient]::new()
try {
    $endpoint='https://api.github.com/repos/'+$repository+'/actions/artifacts/'+$artifactId
    $metadata=$api.GetStringAsync($endpoint).GetAwaiter().GetResult() | ConvertFrom-Json
    if ($metadata.id -ne $artifactId -or $metadata.name -cne ('Open-Shell-Extreme-Evaluator-x64-'+$product) -or $metadata.size_in_bytes -ne $artifactBytes -or $metadata.digest -cne ('sha256:'+$artifactHash) -or $metadata.expired -or $metadata.workflow_run.id -ne 48211753496 -or $metadata.workflow_run.head_sha -cne $product) { throw 'The delivered evaluator artifact identity changed.' }
    $redirect=$api.GetAsync($endpoint+'/zip').GetAwaiter().GetResult()
    try {
        if ([int]$redirect.StatusCode -ne 302 -or !$redirect.Headers.Location -or $redirect.Headers.Location.Scheme -cne 'https') { throw 'Expected HTTPS artifact redirect is unavailable.' }
        $location=$redirect.Headers.Location
    } finally { $redirect.Dispose() }
    # No bearer token is attached to the storage client.
    $bytes=$download.GetByteArrayAsync($location).GetAwaiter().GetResult()
    [IO.File]::WriteAllBytes($outer,$bytes)
} finally {
    $download.Dispose();$api.Dispose();$apiHandler.Dispose()
    Remove-Item Env:GH_TOKEN -ErrorAction SilentlyContinue
}
# The download token must never be inherited by MSBuild or native child processes.
if (Test-Path Env:GH_TOKEN) { throw 'Artifact credential remained in the child-process environment.' }
if ((Get-Item -LiteralPath $outer).Length -ne $artifactBytes -or (Hash $outer) -cne $artifactHash) { throw 'Delivered artifact bytes failed exact verification.' }
$innerName='Open-Shell-Extreme-Evaluator-x64-2304b86b7046.zip'
$inner=Join-Path $temporary $innerName
$originalChecksum=Join-Path $temporary ($innerName+'.sha256')
$zip=[IO.Compression.ZipFile]::OpenRead($outer)
try {
    if ($zip.Entries.Count -ne 2) { throw 'Unexpected delivered artifact inventory.' }
    foreach ($entry in $zip.Entries) {
        Safe-Entry $entry
        if ($entry.FullName -ceq $innerName) { Copy-Entry $entry $inner }
        elseif ($entry.FullName -ceq ($innerName+'.sha256')) { Copy-Entry $entry $originalChecksum }
        else { throw 'Unexpected delivered artifact member.' }
    }
} finally { $zip.Dispose() }
$innerHash='be47c1be95a5f5ead6f171a2b4bc6807b24ce27354d1564484edad6ab218bc15'
if ((Get-Item -LiteralPath $inner).Length -ne 4600277 -or (Hash $inner) -cne $innerHash -or (Get-Content -LiteralPath $originalChecksum -Raw).Trim() -cne ($innerHash+'  '+$innerName)) { throw 'The delivered inner evaluator/checksum changed.' }
$zip=[IO.Compression.ZipFile]::OpenRead($inner)
try {
    $names=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($entry in $zip.Entries) {
        Safe-Entry $entry
        if (!$names.Add($entry.FullName.TrimEnd('/'))) { throw 'Duplicate delivered member.' }
        if ($entry.FullName.EndsWith('/')) { continue }
        $target=[IO.Path]::GetFullPath((Join-Path $package $entry.FullName))
        if (!$target.StartsWith($package+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'Archive member escaped the fixture.' }
        Copy-Entry $entry $target
    }
} finally { $zip.Dispose() }
$manifest=Get-Content -LiteralPath (Join-Path $package 'package-manifest.json') -Raw | ConvertFrom-Json
if ($manifest.source.commit -cne $product -or $manifest.source.tree -cne $productTree -or @($manifest.files).Count -ne 53) { throw 'The delivered source manifest does not identify final2304.' }
foreach ($file in $manifest.files) {
    $path=Join-Path $package $file.path
    if ((Get-Item -LiteralPath $path).Length -ne $file.bytes -or (Hash $path) -cne $file.sha256) { throw "Delivered source file mismatch: $($file.path)" }
}

# Compile just the diagnostic DLL and its solution-mapped dependencies; Setup suppresses registration.
$programFilesX86=[Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
$vswhere=Join-Path $programFilesX86 'Microsoft Visual Studio/Installer/vswhere.exe'
$instances=@(& $vswhere -latest -version '[17.0,18.0)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.ATL -format json | ConvertFrom-Json)
if ($instances.Count -ne 1) { throw 'VS2022 C++/ATL is unavailable.' }
$vs=$instances[0]
$msbuild=Join-Path $vs.installationPath 'MSBuild/Current/Bin/MSBuild.exe'
$version=(Get-Content -LiteralPath (Join-Path $vs.installationPath 'VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
$sdk='10.0.22621.0'
$arguments=@('/nologo','/verbosity:minimal','/m:2','/p:Configuration=Setup','/p:Platform=x64',"/p:VCToolsVersion=$version","/p:WindowsTargetPlatformVersion=$sdk","/p:ExtremeSourceCommit=$diagnostic",'/p:CS_VERSION=4.4.1000',"/p:CS_VERSION_ORIG=4.4.1000-extreme-diagnostic-$($diagnostic.Substring(0,12))")
& $msbuild 'Src/OpenShell.sln' '/t:Restore' '/p:RestorePackagesConfig=true' @arguments "/bl:$temporary/restore.binlog"
if ($LASTEXITCODE -ne 0) { throw 'Diagnostic dependencies failed to restore.' }
& $msbuild 'Src/OpenShell.sln' '/t:StartMenuDLL' @arguments "/bl:$temporary/diagnostic-dll.binlog"
if ($LASTEXITCODE -ne 0) { throw 'Diagnostic StartMenuDLL failed to compile.' }
$dll=Join-Path $PWD 'build/bin/Setup64/StartMenuDLL.dll'
if ((Get-AuthenticodeSignature -LiteralPath $dll).Status -ne 'NotSigned') { throw 'Diagnostic DLL must be unsigned.' }
$dumpbin=Join-Path $vs.installationPath "VC/Tools/MSVC/$version/bin/Hostx64/x64/dumpbin.exe"
$imports=& $dumpbin /nologo /imports $dll
if ($LASTEXITCODE -ne 0 -or $imports -match '\b(InternetOpen[AW]?|InternetConnect[AW]?|HttpSendRequest[AW]?|HttpOpenRequest[AW]?|WinHttpSendRequest)\b') { throw 'Diagnostic import inspection failed.' }
$imports | Set-Content -LiteralPath (Join-Path $evidence 'diagnostic-dll.imports.txt') -Encoding utf8
if (& git status --porcelain --untracked-files=no) { throw 'Compilation changed tracked source.' }

# Read SKIN#1/#2 as data only, so builtin equality is a byte observation, not an assumption.
Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
public static class ExtremeDataResource {
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    private static extern IntPtr LoadLibraryEx(string file, IntPtr reserved, uint flags);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    private static extern IntPtr FindResource(IntPtr module, IntPtr name, string type);
    [DllImport("kernel32.dll", SetLastError=true)]
    private static extern uint SizeofResource(IntPtr module, IntPtr resource);
    [DllImport("kernel32.dll", SetLastError=true)]
    private static extern IntPtr LoadResource(IntPtr module, IntPtr resource);
    [DllImport("kernel32.dll")]
    private static extern IntPtr LockResource(IntPtr resource);
    [DllImport("kernel32.dll")]
    private static extern bool FreeLibrary(IntPtr module);
    public static byte[] Read(string path, int id) {
        IntPtr module=LoadLibraryEx(path,IntPtr.Zero,0x22); // DATAFILE | IMAGE_RESOURCE; no DllMain.
        if(module==IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
        try {
            IntPtr resource=FindResource(module,(IntPtr)id,"SKIN");
            if(resource==IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
            uint count=SizeofResource(module,resource);
            if(count==0 || count>1048576) throw new InvalidOperationException("Unexpected builtin resource length.");
            IntPtr handle=LoadResource(module,resource);
            if(handle==IntPtr.Zero) throw new InvalidOperationException("Cannot load builtin resource bytes.");
            IntPtr data=LockResource(handle);
            if(data==IntPtr.Zero) throw new InvalidOperationException("Cannot read builtin resource bytes.");
            byte[] result=new byte[(int)count];Marshal.Copy(data,result,0,(int)count);return result;
        } finally { FreeLibrary(module); }
    }
}
'@
$builtInResources=@()
foreach ($id in @(1,2)) {
    $original=[ExtremeDataResource]::Read((Join-Path $package 'StartMenuDLL.dll'),$id)
    $observed=[ExtremeDataResource]::Read($dll,$id)
    $originalHash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($original)).ToLowerInvariant()
    $observedHash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($observed)).ToLowerInvariant()
    if ($original.Length -ne $observed.Length -or $originalHash -cne $observedHash) { throw "Builtin SKIN resource $id differs from the delivered module." }
    $builtInResources += [ordered]@{type='SKIN';id=$id;bytes=$original.Length;deliveredSha256=$originalHash;diagnosticSha256=$observedHash;byteIdentical=$true;readMethod='LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE; no DllMain'}
}

# Stage a marked diagnostic fixture, not a replacement final package. No installers/launchers are copied.
$reused=@()
foreach ($name in @('ExtremeEvaluator.exe','StartMenu.exe','StartMenuHelper64.dll','StartMenuL10N.ini','StartMenuHelperL10N.ini','EVALUATOR-ONLY')) {
    Copy-Item -LiteralPath (Join-Path $package $name) -Destination $session
    $reused += [ordered]@{path=$name;sha256=(Hash (Join-Path $session $name));bytes=(Get-Item -LiteralPath (Join-Path $session $name)).Length;sourceCommit=$product}
}
Copy-Item -LiteralPath $dll -Destination (Join-Path $session 'StartMenuDLL.dll')
$resourceNames=@('Classic Skin.skin','Full Glass.skin','Immersive.skin','Metro.skin','Smoked Glass.skin','Windows Aero.skin','Windows Basic.skin','Windows 8.skin','Windows XP Luna.skin','Classic Skin.skin7','Immersive.skin7','Metallic.skin7','Metro.skin7','Midnight.skin7','Windows Aero.skin7','Windows 8.skin7')
$skinDirectory=Join-Path $session 'Skins'
[void][IO.Directory]::CreateDirectory($skinDirectory)
$resourceFiles=@()
foreach ($name in $resourceNames) {
    $entry=@($manifest.files | Where-Object { $_.path -ceq ('Skins/'+$name) })
    if ($entry.Count -ne 1) { throw "Required original skin is not in the delivered package: $name" }
    $path=Join-Path $skinDirectory $name
    Copy-Item -LiteralPath (Join-Path $package ('Skins/'+$name)) -Destination $path
    if ((Hash $path) -cne $entry[0].sha256) { throw 'A copied original skin changed.' }
    $resourceFiles += [ordered]@{path=('Skins/'+$name);bytes=$entry[0].bytes;sha256=$entry[0].sha256;sourceCommit=$product}
}
$receipt=[ordered]@{
    schemaVersion=1
    productSource=[ordered]@{repository=$repository;commit=$product;tree=$productTree}
    diagnosticSource=[ordered]@{commit=$diagnostic;tree=$diagnosticTree;changedPaths=$changed;coreFiles=$core}
    workflow=[ordered]@{runId=$env:GITHUB_RUN_ID;runAttempt=$env:GITHUB_RUN_ATTEMPT}
    qualification='Diagnostic DLL built from final2304 plus observer. The delivered evaluator EXE and original skin bytes are reused unchanged. This is not execution of the delivered final DLL.'
    deliveredArtifact=[ordered]@{id=$artifactId;runId=48211753496;bytes=$artifactBytes;sha256=$artifactHash;innerZipBytes=4600277;innerZipSha256=$innerHash;verifiedManifestFiles=53}
    diagnosticDll=[ordered]@{sha256=(Hash $dll);bytes=(Get-Item -LiteralPath $dll).Length;deliveredDllSha256=(Hash (Join-Path $package 'StartMenuDLL.dll'))}
    reusedFiles=$reused
    originalResourceFiles=$resourceFiles
    builtInResources=$builtInResources
    toolchain=[ordered]@{visualStudio=$vs.installationVersion;msvc=$version;windowsSdk=$sdk;msbuild=(Get-Item -LiteralPath $msbuild).VersionInfo.FileVersion;runnerImage=$env:ImageVersion}
    safety=[ordered]@{configuration='Setup';installerBuilt=$false;shellRegistered=$false;deliveredPackageModified=$false;diagnosticBinariesUploaded=$false}
}
$receiptPath=Join-Path $evidence 'upstream-skin-build-receipt.json'
$receipt | ConvertTo-Json -Depth 16 | Set-Content -LiteralPath $receiptPath -Encoding utf8
$reportPath=Join-Path $evidence 'upstream-skin-probe.json'
$psi=[Diagnostics.ProcessStartInfo]::new()
$psi.FileName=Join-Path $session 'ExtremeEvaluator.exe'
$psi.Arguments='--probe-skins "'+$reportPath+'"'
$psi.WorkingDirectory=$session
$psi.UseShellExecute=$false
$psi.EnvironmentVariables['OPEN_SHELL_EXTREME_EVIDENCE']=$evidence
$process=[Diagnostics.Process]::Start($psi)
$exitCode=-1
try {
    if (!$process.WaitForExit(240000)) { $process.Kill();throw 'Upstream compatibility observer exceeded four minutes.' }
    $exitCode=$process.ExitCode
} finally { $process.Dispose() }
try {
    $report=Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
    if ($report.schemaVersion -ne 1 -or $report.productSourceCommit -cne $product -or $report.productSourceTree -cne $productTree -or $report.diagnosticSourceCommit -cne $diagnostic -or !$report.closeManagersCalled -or $report.gdiAfterCloseSamplingError -ne 0) { throw 'Diagnostic source or manager-cleanup contract failed.' }
    $probe=$report.compatibility
    if ($exitCode -ne 0 -or !$probe.passed -or @($probe.failures).Count -or $probe.diskResources -ne 16 -or $probe.supportedDiskPairs -ne 34 -or $probe.builtInContexts -ne 4 -or $probe.notApplicableDiskPairs -ne 30 -or @($probe.inventory).Count -ne 16 -or $probe.resultCount -ne 564 -or @($probe.results).Count -ne 564 -or $probe.nativeLoadCalls -ne 758) { throw 'Original/default resource matrix failed or is incomplete.' }
    if (@($probe.results | Where-Object { !$_.loaded -or !$_.resolvedFileVerified -or !$_.nativeResourceFieldsValid -or !$_.nativeErrorEmpty -or !$_.passed }).Count -or @($probe.metadataTransitions).Count -ne 38 -or @($probe.metadataTransitions | Where-Object { !$_.metadataLoadedWithoutFont -or !$_.nativeErrorsEmpty -or !$_.resourceReloaded -or !$_.freshResourceLoaded -or !$_.recordedFieldsEquivalent -or !$_.passed }).Count -or @($probe.styleSequenceResults).Count -ne 40 -or @($probe.styleSequenceResults | Where-Object { !$_.reusedLoaded -or !$_.freshLoaded -or !$_.nativeErrorsEmpty -or !$_.recordedFieldsEquivalent -or !$_.passed }).Count) { throw 'Fresh/resource/cache equivalence did not pass every supported case.' }
    if (!$probe.lifetime.passed -or $probe.lifetime.warmupRounds -ne 1 -or $probe.lifetime.measuredRounds -ne 3 -or $probe.lifetime.loadsPerRound -ne 141 -or @($probe.lifetime.rounds).Count -ne 4 -or $probe.lifetime.samplingError -ne 0 -or $probe.lifetime.repeatedGrowth -or $probe.lifetime.postWarmupNetGrowth -gt 4 -or $probe.lifetime.cacheStageGrowth -gt 4) { throw 'Bounded resource lifetime did not pass.' }
    if ($probe.schemaVersion -ne 1 -or $probe.nativeLoadCalls -ne ($probe.resultCount + 3*@($probe.metadataTransitions).Count + 2*@($probe.styleSequenceResults).Count)) { throw 'Native call accounting disagrees with the actual result groups.' }
    function Supported-Styles([string]$Name) {
        if ($Name -ceq '<built-in>') { return @(0,1,2,3) }
        if ($Name -cnotin $resourceNames) { throw "Unknown original resource identity: $Name" }
        if ($Name.EndsWith('.skin7',[StringComparison]::Ordinal)) { return @(2) }
        return @(0,1,3)
    }
    function Expected-Version([string]$Name) {
        if ($Name -ceq '<built-in>') { return 1 }
        if ($Name -cin @('Immersive.skin','Immersive.skin7','Metro.skin','Metro.skin7','Midnight.skin7')) { return 3 }
        return 2
    }
    $inventoryIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($item in $probe.inventory) {
        if ($item.resource -cnotin $resourceNames -or !$inventoryIds.Add([string]$item.resource)) { throw 'Original inventory identity is duplicated or unknown.' }
        $supported=@(Supported-Styles $item.resource)
        $unsupported=@(0..3 | Where-Object { $_ -notin $supported })
        $variations=if ($item.resource -ceq 'Windows XP Luna.skin') { 3 } else { 0 }
        if ((@($item.supportedStyles|Sort-Object)-join ',') -cne ($supported-join ',') -or (@($item.notApplicableStyles|Sort-Object)-join ',') -cne ($unsupported-join ',') -or $item.version -ne (Expected-Version $item.resource) -or $item.nativeVariations -ne $variations) { throw 'An original resource was assigned an unsupported layout or version/variation contract.' }
    }
    $resultIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($row in $probe.results) {
        $supported=@(Supported-Styles $row.resource)
        if ($row.style -notin $supported -or $row.dpi -notin @(96,144,192) -or $row.round -notin @(0,1,2,3) -or $row.version -ne (Expected-Version $row.resource) -or $row.builtIn -ne ($row.resource -ceq '<built-in>')) { throw 'A native resource result has an unsupported identity.' }
        $builtin=$row.resource -ceq '<built-in>'
        $expectedResolved=if ($builtin) { if ($row.style -eq 2) { '<StartMenuDLL:SKIN#2>' } else { '<StartMenuDLL:SKIN#1>' } } else { $row.resource }
        if ($row.resolvedResource -cne $expectedResolved) { throw 'A named result resolved to the wrong partner extension or builtin resource.' }
        $variant='default'
        if ($row.variation -ceq 'default') {
            $expectedId=if ($builtin -and $row.style -eq 2) { 2 } else { 1 }
            if ($row.resourceId -ne $expectedId) { throw 'Default resource identifier disagrees.' }
        } else {
            if ($row.resource -cne 'Windows XP Luna.skin' -or $row.resourceId -notin @(1,2,3) -or [string]::IsNullOrWhiteSpace($row.variation)) { throw 'Unsupported variation was exercised.' }
            $variant='variation-'+$row.resourceId
        }
        $expectedVariations=if ($row.resource -ceq 'Windows XP Luna.skin') { 3 } else { 0 }
        if ($row.variationCount -ne $expectedVariations -or !$resultIds.Add("$($row.resource)|$($row.style)|$($row.dpi)|$($row.round)|$variant")) { throw 'Native default/variation coverage is duplicated or incomplete.' }
    }
    $metadataIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($row in $probe.metadataTransitions) {
        if ($row.style -notin @(Supported-Styles $row.resource) -or !$metadataIds.Add("$($row.resource)|$($row.style)")) { throw 'Metadata/resource coverage is duplicated or unsupported.' }
        $route=if ($row.resource -ceq '<built-in>') { 'built-in-reset-and-reload' } else { 'named-resource-cache-key-transition' }
        if ($row.route -cne $route) { throw 'Builtin reset/reload was mislabelled as a cache operation.' }
    }
    $styleIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($row in $probe.styleSequenceResults) {
        if ($row.resource -cne '<built-in>' -and ($row.resource -cnotin $resourceNames -or !$row.resource.EndsWith('.skin',[StringComparison]::Ordinal))) { throw 'Unsupported style-sequence resource.' }
        $edge="$($row.fromStyle)|$($row.style)"
        if ($edge -cnotin @('-1|0','0|1','1|3','3|0') -or !$styleIds.Add("$($row.resource)|$edge")) { throw 'Style-sequence coverage is duplicated or unsupported.' }
        $route=if ($row.resource -ceq '<built-in>') { 'built-in-reset-and-reload' } else { 'named-resource-cache-key-transition' }
        if ($row.route -cne $route) { throw 'Builtin style reset/reload was mislabelled.' }
    }
    $roundIds=[Collections.Generic.HashSet[int]]::new()
    $previousGdi=$null
    foreach ($round in $probe.lifetime.rounds) {
        if ($round.round -notin @(0,1,2,3) -or !$roundIds.Add([int]$round.round) -or $round.round -ne ($roundIds.Count - 1) -or $round.loads -ne 141 -or $round.failures -ne 0 -or $round.warmup -ne ($round.round -eq 0) -or $round.gdiObjects -lt 0) { throw 'Native lifetime rounds are incomplete or inconsistent.' }
        if ($null -ne $previousGdi -and $round.delta -ne ($round.gdiObjects-$previousGdi)) { throw 'Native lifetime delta arithmetic disagrees.' }
        $previousGdi=$round.gdiObjects
    }
    if ($probe.lifetime.postWarmupNetGrowth -ne ($probe.lifetime.rounds[3].gdiObjects-$probe.lifetime.rounds[0].gdiObjects) -or $probe.lifetime.cacheStageGrowth -ne ($probe.lifetime.gdiAfterProbe-$probe.lifetime.rounds[3].gdiObjects)) { throw 'Native lifetime totals disagree.' }
    foreach ($file in @($reused)+@($resourceFiles)) {
        $path=Join-Path $session $file.path
        if ((Get-Item -LiteralPath $path).Length -ne $file.bytes -or (Hash $path) -cne $file.sha256) { throw 'A reused delivered host/resource changed during probing.' }
    }
    if ((Hash (Join-Path $session 'StartMenuDLL.dll')) -cne $receipt.diagnosticDll.sha256) { throw 'The diagnostic DLL changed during probing.' }
    [IO.Directory]::Delete($session,$true)
    $receipt.safety['probeExitCode']=$exitCode
    $receipt.safety['reusedBytesUnchanged']=$true
    $receipt.safety['ownedSessionRemoved']=!(Test-Path -LiteralPath $session)
    $receipt | ConvertTo-Json -Depth 16 | Set-Content -LiteralPath $receiptPath -Encoding utf8
    Write-Host ('EXTREME_UPSTREAM_RECEIPT_JSON:'+($receipt | ConvertTo-Json -Depth 16 -Compress))
} finally {
    if (Test-Path -LiteralPath $reportPath) {
        $json=Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json | ConvertTo-Json -Depth 24 -Compress
        Write-Host ('EXTREME_UPSTREAM_REPORT_JSON:'+$json)
    }
}
