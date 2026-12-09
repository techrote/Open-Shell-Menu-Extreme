#requires -Version 7.2
# Packaging-only diagnostic. Reads approved artifact bytes; never executes a supplied binary.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$SpecificationPath,
    [Parameter(Mandatory = $true)][string]$OutputRoot
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$expectedSource = 'af28374e0e7f92b2243cf72fe5434563c671b4ba'
$expectedTree = '0873fb53a22859181968ba758308ee6e13446143'
$repository = 'techrote/Open-Shell-Menu-Extreme'
$utf8 = [Text.UTF8Encoding]::new($false)
$spec = Get-Content -LiteralPath $SpecificationPath -Raw | ConvertFrom-Json -AsHashtable
if ($spec.schemaVersion -ne 1 -or $spec.repository -cne $repository -or $spec.source.commit -cne $expectedSource -or $spec.source.tree -cne $expectedTree) { throw 'The reviewed handoff specification does not identify the exact final source.' }
if ($env:GITHUB_ACTIONS -cne 'true' -or [string]::IsNullOrWhiteSpace($env:GH_TOKEN)) { throw 'This diagnostic requires its ephemeral Actions read token.' }
$root = [IO.Path]::GetFullPath($OutputRoot)
$workspace = [IO.Path]::GetFullPath($env:GITHUB_WORKSPACE).TrimEnd([IO.Path]::DirectorySeparatorChar)
if (!$root.StartsWith($workspace + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)) { throw 'Handoff assembly requires a fresh directory inside the current workspace.' }
$ancestor = [IO.DirectoryInfo]::new($root)
while ($null -ne $ancestor) {
    if ($ancestor.Exists -and ($ancestor.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'A handoff output ancestor is a reparse point.' }
    $ancestor = $ancestor.Parent
}
$downloads = Join-Path $root 'downloads'
$payload = Join-Path $root 'payload'
$output = Join-Path $root 'output'
foreach ($path in @($downloads,$payload,$output)) { [void][IO.Directory]::CreateDirectory($path) }

function Get-Sha256([string]$Path) { return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant() }
function Write-Utf8([string]$Path,[string]$Text) { [IO.File]::WriteAllText($Path,$Text,$utf8) }
function Assert-RelativePath([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path) -or $Path.StartsWith('/') -or $Path.Contains('\') -or $Path -match '[:\x00-\x1f<>""|?*]') { throw "Unsafe archive or output path: $Path" }
    foreach ($part in $Path.Split('/')) {
        if (!$part -or $part -in @('.','..') -or $part -match '[ .]$' -or $part -match '^(?i:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$)') { throw "Unsafe archive or output path: $Path" }
    }
}
function Get-PayloadPath([string]$Relative) {
    Assert-RelativePath $Relative
    $path = [IO.Path]::GetFullPath((Join-Path $payload $Relative))
    if (!$path.StartsWith($payload + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'A payload path escaped staging.' }
    return $path
}
function Assert-ZipEntry($Entry) {
    $name = $Entry.FullName
    $isDirectory = $name.EndsWith('/')
    $relative = if ($isDirectory) { $name.TrimEnd('/') } else { $name }
    Assert-RelativePath $relative
    if ($isDirectory -and $name -cne ($relative + '/')) { throw 'Archive directory separators are not canonical.' }
    $attributes = [BitConverter]::ToUInt32([BitConverter]::GetBytes([int]$Entry.ExternalAttributes),0)
    $unixType = ($attributes -shr 16) -band 0xF000
    if (($attributes -band 0x400) -or $unixType -notin @(0,0x8000,0x4000) -or ($unixType -eq 0x4000 -and !$isDirectory)) { throw "Archive entry is a symlink, reparse point or unsupported file type: $name" }
    return $isDirectory
}
function Get-StreamHash($Stream) {
    $hash = [Security.Cryptography.SHA256]::Create()
    try { return [Convert]::ToHexString($hash.ComputeHash($Stream)).ToLowerInvariant() }
    finally { $hash.Dispose() }
}
function Read-ZipJson($Entry) {
    $reader = [IO.StreamReader]::new($Entry.Open(),[Text.Encoding]::UTF8,$true)
    try { return $reader.ReadToEnd() | ConvertFrom-Json -AsHashtable }
    finally { $reader.Dispose() }
}
function Escape-Html([string]$Text) { return [Net.WebUtility]::HtmlEncode($Text) }
function Get-LinkPath([string]$Path) { return (($Path.Split('/') | ForEach-Object { [Uri]::EscapeDataString($_) }) -join '/') }
function Read-JsonFile([string]$Relative) { return Get-Content -LiteralPath (Get-PayloadPath $Relative) -Raw | ConvertFrom-Json -AsHashtable }
function Get-PngDimensions([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try {
        $header = [byte[]]::new(24)
        if ($stream.Read($header,0,24) -ne 24 -or [BitConverter]::ToString($header,0,8) -cne '89-50-4E-47-0D-0A-1A-0A' -or [Text.Encoding]::ASCII.GetString($header,12,4) -cne 'IHDR') { throw 'A retained capture is not the original expected PNG.' }
        return @{width=($header[16]*16777216+$header[17]*65536+$header[18]*256+$header[19]);height=($header[20]*16777216+$header[21]*65536+$header[22]*256+$header[23])}
    } finally { $stream.Dispose() }
}

$expectedIds = @('final-evaluator','final-ui','final-win32','skins-red','skins-green','search-red','search-green','msaa-red','git-green','lifetime-red','host-green','handles-red','handles-green','upstream-compatibility','previous-ui')
if (@($spec.artifacts).Count -ne $expectedIds.Count) { throw 'The approved fifteen-artifact input set is incomplete.' }
$ids = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
$destinations = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($item in $spec.artifacts) {
    if ($item.id -cnotin $expectedIds -or !$ids.Add([string]$item.id) -or $item.sourceCommit -notmatch '^[0-9a-f]{40}$' -or $item.sourceTree -notmatch '^[0-9a-f]{40}$' -or $item.workflowHead -notmatch '^[0-9a-f]{40}$' -or $item.artifactSha256 -notmatch '^[0-9a-f]{64}$' -or $item.artifactBytes -le 0 -or $item.artifactId -le 0 -or $item.runId -le 0 -or $item.mode -cnotin @('all','reports','comparison')) { throw 'An artifact descriptor is invalid or duplicated.' }
    if ($item.id.StartsWith('final-') -and ($item.sourceCommit -cne $expectedSource -or $item.sourceTree -cne $expectedTree)) { throw 'A final artifact claims a different source.' }
    if (!@($item.files).Count) { throw "The extraction allowlist is empty: $($item.id)" }
    $members = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($member in $item.files) {
        Assert-RelativePath $member.path
        Assert-RelativePath $member.destination
        if (!$members.Add([string]$member.path) -or !$destinations.Add([string]$member.destination)) { throw 'An approved input or output member is duplicated.' }
        if ($member.destination -in @('README.md','index.html','HANDOFF-MANIFEST.json','comparison/search-pixel-comparison.json','comparison/final-native-search-resource.png')) { throw 'An original member collides with a generated handoff file.' }
        if ($item.mode -ceq 'reports' -and [IO.Path]::GetExtension($member.path) -cnotin @('.json','.csv')) { throw 'Historical witnesses may contribute only original JSON/CSV reports.' }
        if ($member.sha256 -and $member.sha256 -notmatch '^[0-9a-f]{64}$') { throw 'An approved member hash is invalid.' }
        if ($null -ne $member.bytes -and $member.bytes -lt 0) { throw 'An approved member length is invalid.' }
    }
}

$apiHandler = [Net.Http.HttpClientHandler]::new()
$apiHandler.AllowAutoRedirect = $false
$api = [Net.Http.HttpClient]::new($apiHandler)
$api.Timeout = [TimeSpan]::FromMinutes(3)
$api.DefaultRequestHeaders.Authorization = [Net.Http.Headers.AuthenticationHeaderValue]::new('Bearer',$env:GH_TOKEN)
$api.DefaultRequestHeaders.Accept.ParseAdd('application/vnd.github+json')
$api.DefaultRequestHeaders.UserAgent.ParseAdd('Open-Shell-Extreme-Reviewed-Handoff/1')
$api.DefaultRequestHeaders.Add('X-GitHub-Api-Version','2026-03-10')
$downloadHandler = [Net.Http.HttpClientHandler]::new()
$downloadHandler.AllowAutoRedirect = $false
$download = [Net.Http.HttpClient]::new($downloadHandler)
$download.Timeout = [TimeSpan]::FromMinutes(3)
$originalFiles = [Collections.Generic.List[object]]::new()
$artifactProvenance = [Collections.Generic.List[object]]::new()
try {
    foreach ($item in $spec.artifacts) {
        $endpoint = 'https://api.github.com/repos/' + $repository + '/actions/artifacts/' + $item.artifactId
        $metadata = $api.GetStringAsync($endpoint).GetAwaiter().GetResult() | ConvertFrom-Json -AsHashtable
        if ($metadata.id -ne $item.artifactId -or $metadata.name -cne $item.artifactName -or $metadata.size_in_bytes -ne $item.artifactBytes -or $metadata.digest -cne ('sha256:' + $item.artifactSha256) -or $metadata.expired -ne $false -or $metadata.workflow_run.id -ne $item.runId -or $metadata.workflow_run.head_sha -cne $item.workflowHead) { throw "Immutable artifact metadata disagrees with the reviewed specification: $($item.id)" }
        $redirect = $api.GetAsync($endpoint + '/zip').GetAwaiter().GetResult()
        try {
            if ([int]$redirect.StatusCode -ne 302 -or !$redirect.Headers.Location) { throw "Artifact download did not return its signed redirect: $($item.id)" }
            $location = $redirect.Headers.Location
        } finally { $redirect.Dispose() }
        $zipPath = Join-Path $downloads ($item.id + '.zip')
        $downloaded = $false
        for ($hop=0; $hop -lt 4; ++$hop) {
            if (!$location.IsAbsoluteUri -or $location.Scheme -cne 'https') { throw 'Artifact storage redirect was not HTTPS.' }
            # This client never has an Authorization header; do not log signed URLs.
            $response = $download.GetAsync($location,[Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
            try {
                if ([int]$response.StatusCode -in @(301,302,303,307,308)) {
                    if (!$response.Headers.Location) { throw 'Artifact storage redirect lacks a location.' }
                    $location = [Uri]::new($location,$response.Headers.Location)
                    continue
                }
                if ([int]$response.StatusCode -ne 200) { throw "Artifact storage download failed with HTTP $([int]$response.StatusCode) for $($item.id)." }
                if ($null -ne $response.Content.Headers.ContentLength -and $response.Content.Headers.ContentLength -ne $item.artifactBytes) { throw "Artifact download length header disagrees: $($item.id)" }
                $inputStream = $response.Content.ReadAsStreamAsync().GetAwaiter().GetResult()
                $outputStream = [IO.File]::Open($zipPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
                try {
                    $buffer = [byte[]]::new(81920)
                    [long]$total = 0
                    while (($read = $inputStream.Read($buffer,0,$buffer.Length)) -gt 0) {
                        $total += $read
                        if ($total -gt $item.artifactBytes) { throw "Artifact download exceeded its approved byte length: $($item.id)" }
                        $outputStream.Write($buffer,0,$read)
                    }
                } finally { $outputStream.Dispose(); $inputStream.Dispose() }
                $downloaded = $true
                break
            } finally { $response.Dispose() }
        }
        if (!$downloaded -or (Get-Item -LiteralPath $zipPath).Length -ne $item.artifactBytes -or (Get-Sha256 $zipPath) -cne $item.artifactSha256) { throw "Actual artifact ZIP bytes do not match the approved length and SHA256: $($item.id)" }
        $selected = [Collections.Generic.Dictionary[string,object]]::new([StringComparer]::Ordinal)
        foreach ($member in $item.files) { $selected.Add([string]$member.path,$member) }
        $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        $copied = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
        $archive = [IO.Compression.ZipFile]::OpenRead($zipPath)
        try {
            foreach ($entry in $archive.Entries) {
                $directory = Assert-ZipEntry $entry
                if (!$seen.Add($entry.FullName.TrimEnd('/'))) { throw "Duplicate or case-colliding archive member in $($item.id)." }
                if ($directory) { continue }
                if (!$selected.ContainsKey($entry.FullName)) {
                    if ($item.mode -ceq 'all') { throw "Unexpected member in complete artifact allowlist: $($item.id)/$($entry.FullName)" }
                    continue
                }
                $member = $selected[$entry.FullName]
                $target = Get-PayloadPath $member.destination
                [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
                $sourceStream = $entry.Open()
                $targetStream = [IO.File]::Open($target,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
                try { $sourceStream.CopyTo($targetStream) }
                finally { $targetStream.Dispose(); $sourceStream.Dispose() }
                $bytes = (Get-Item -LiteralPath $target).Length
                $hash = Get-Sha256 $target
                if ($bytes -ne $entry.Length -or ($null -ne $member.bytes -and $bytes -ne $member.bytes) -or ($member.sha256 -and $hash -cne $member.sha256)) { throw "An original member differs from its approved bytes: $($item.id)/$($member.path)" }
                [void]$copied.Add($entry.FullName)
                $originalFiles.Add([ordered]@{path=$member.destination;bytes=$bytes;sha256=$hash;artifactKey=$item.id;artifactId=$item.artifactId;archiveMember=$member.path;sourceCommit=$item.sourceCommit;sourceTree=$item.sourceTree;originalBytes=$true})
                if ([IO.Path]::GetExtension($member.path) -ceq '.json') {
                    $json = Get-Content -LiteralPath $target -Raw | ConvertFrom-Json -AsHashtable
                    if ($json -is [Collections.IDictionary] -and $json.Contains('sourceCommit') -and $json.sourceCommit -cne $item.sourceCommit) { throw "A retained report disagrees with its own witness source: $($item.id)/$($member.path)" }
                }
            }
        } finally { $archive.Dispose() }
        if ($copied.Count -ne $selected.Count) { throw "An approved original member is missing: $($item.id)" }
        $artifactProvenance.Add([ordered]@{id=$item.id;artifactId=$item.artifactId;artifactName=$item.artifactName;artifactBytes=$item.artifactBytes;artifactSha256=$item.artifactSha256;runId=$item.runId;jobId=$item.jobId;workflowHead=$item.workflowHead;sourceCommit=$item.sourceCommit;sourceTree=$item.sourceTree;expectedNativeResult=$item.expectedNativeResult;selectedFiles=$copied.Count;createdAt=$metadata.created_at;expiresAt=$metadata.expires_at})
        Write-Host ("Verified artifact " + $item.id + ": " + $item.artifactId + ", " + $item.artifactBytes + " bytes, SHA256 " + $item.artifactSha256 + "; selected " + $copied.Count + " original files.")
    }
} finally {
    $download.Dispose(); $downloadHandler.Dispose(); $api.Dispose(); $apiHandler.Dispose()
    Remove-Item Env:GH_TOKEN -ErrorAction SilentlyContinue
}

# Verify the untouched distributable's own checksum, source receipts and every listed file.
$evaluatorItem = @($spec.artifacts | Where-Object { $_.id -ceq 'final-evaluator' })[0]
$zipMembers = @($evaluatorItem.files | Where-Object { $_.path.EndsWith('.zip',[StringComparison]::Ordinal) })
$sumMembers = @($evaluatorItem.files | Where-Object { $_.path.EndsWith('.zip.sha256',[StringComparison]::Ordinal) })
if ($zipMembers.Count -ne 1 -or $sumMembers.Count -ne 1 -or $evaluatorItem.files.Count -ne 2) { throw 'Evaluator artifact must retain its one original inner ZIP and checksum.' }
$innerPath = Get-PayloadPath $zipMembers[0].destination
$checksum = [IO.File]::ReadAllText((Get-PayloadPath $sumMembers[0].destination)).Trim()
$checksumMatch = [regex]::Match($checksum,'^([0-9a-f]{64})[ \t]+\*?([^\\/\r\n]+)$')
if (!$checksumMatch.Success -or $checksumMatch.Groups[2].Value -cne [IO.Path]::GetFileName($innerPath) -or (Get-Sha256 $innerPath) -cne $checksumMatch.Groups[1].Value) { throw 'The original evaluator checksum does not match its inner ZIP.' }
$inner = [IO.Compression.ZipFile]::OpenRead($innerPath)
try {
    $innerEntries = [Collections.Generic.Dictionary[string,object]]::new([StringComparer]::Ordinal)
    $innerSeen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($entry in $inner.Entries) {
        $directory = Assert-ZipEntry $entry
        if (!$innerSeen.Add($entry.FullName.TrimEnd('/'))) { throw 'The evaluator ZIP contains duplicate or case-colliding entries.' }
        if (!$directory) { $innerEntries.Add($entry.FullName,$entry) }
    }
    if (!$innerEntries.ContainsKey('package-manifest.json') -or !$innerEntries.ContainsKey('build-receipt.json')) { throw 'The unchanged evaluator lacks its native source receipts.' }
    $packageManifest = Read-ZipJson $innerEntries['package-manifest.json']
    $buildReceipt = Read-ZipJson $innerEntries['build-receipt.json']
    foreach ($document in @($packageManifest,$buildReceipt)) {
        if ($document.schemaVersion -ne 1 -or $document.source.commit -cne $expectedSource -or $document.source.tree -cne $expectedTree -or $document.source.cleanTrackedTree -ne $true) { throw 'A native package receipt differs from the final source/tree.' }
    }
    $packageNames = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($file in $packageManifest.files) {
        Assert-RelativePath $file.path
        if (!$packageNames.Add([string]$file.path) -or !$innerEntries.ContainsKey($file.path) -or $file.sha256 -notmatch '^[0-9a-f]{64}$') { throw 'The native package manifest has an invalid or missing member.' }
        $entry = $innerEntries[$file.path]
        $stream = $entry.Open()
        try { $hash = Get-StreamHash $stream } finally { $stream.Dispose() }
        if ($entry.Length -ne $file.bytes -or $hash -cne $file.sha256) { throw "Native package member verification failed: $($file.path)" }
    }
    if ($innerEntries.Count -ne $packageNames.Count + 1 -or !$packageNames.Contains('EVALUATOR-ONLY') -or !$packageNames.Contains('Evaluate.cmd') -or !$packageNames.Contains('ExtremeEvaluator.exe') -or $packageNames.Contains('Update.exe')) { throw 'The native package manifest inventory or isolation marker is incomplete.' }
    foreach ($file in $buildReceipt.files) {
        $matching = @($packageManifest.files | Where-Object { $_.path -ceq $file.path })
        if ($matching.Count -ne 1 -or $matching[0].sha256 -cne $file.sha256 -or $matching[0].bytes -ne $file.bytes) { throw 'Native checkpoint and complete package receipts disagree.' }
    }
    $innerVerification = [ordered]@{zipPath=$zipMembers[0].destination;zipBytes=(Get-Item -LiteralPath $innerPath).Length;zipSha256=(Get-Sha256 $innerPath);checksumPath=$sumMembers[0].destination;sourceCommit=$expectedSource;sourceTree=$expectedTree;verifiedManifestFiles=$packageNames.Count;toolchain=$packageManifest.toolchain;originalZipAndChecksumUnchanged=$true;packageScriptsExecuted=$false;nativeBinariesExecuted=$false}
} finally { $inner.Dispose() }

$checks = Read-JsonFile 'evidence/final/ui/capture-checks.json'
$mainReport = Read-JsonFile 'evidence/final/ui/capture-report.json'
$workbenchReport = Read-JsonFile 'evidence/final/ui/workbench-regression.json'
$splitReport = Read-JsonFile 'evidence/final/ui/split-regression.json'
$skinReport = Read-JsonFile 'evidence/final/ui/skin-probe.json'
$win32Receipt = Read-JsonFile 'evidence/final/win32/win32-build-receipt.json'
foreach ($report in @($checks,$mainReport,$workbenchReport,$splitReport,$skinReport)) {
    if ($report.schemaVersion -ne 1 -or $report.sourceCommit -cne $expectedSource -or @($report.failures).Count) { throw 'A final runtime report is incomplete, adverse or source-mismatched.' }
}
if ($checks.gates.Count -ne 9 -or @($checks.gates.Values | Where-Object { $_ -ne $true }).Count -or @($checks.images).Count -ne 28 -or @($checks.workbenchImages).Count -ne 8 -or @($checks.splitImages).Count -ne 16 -or $splitReport.plainEnterQualified -ne $true) { throw 'The final handoff does not contain the approved nine-suite, dual-action, 52-capture result.' }
$upstream = $skinReport.upstreamCompatibility
if ($checks.nativeUpstreamSkinCompatibilityPassed -ne $true -or $upstream.schemaVersion -ne 1 -or $upstream.passed -ne $true -or @($upstream.failures).Count -or $upstream.diskResources -ne 16 -or $upstream.supportedDiskPairs -ne 34 -or $upstream.builtInContexts -ne 4 -or $upstream.notApplicableDiskPairs -ne 30 -or $upstream.resultCount -ne 564 -or @($upstream.results).Count -ne 564 -or @($upstream.metadataTransitions).Count -ne 38 -or @($upstream.styleSequenceResults).Count -ne 40 -or $upstream.nativeLoadCalls -ne 758 -or $upstream.nativeLoadCalls -ne ($upstream.resultCount+3*@($upstream.metadataTransitions).Count+2*@($upstream.styleSequenceResults).Count)) { throw 'The final native report lacks the complete retained-upstream skin gate.' }
if (@($upstream.results | Where-Object { $_.passed -ne $true }).Count -or @($upstream.metadataTransitions | Where-Object { $_.passed -ne $true }).Count -or @($upstream.styleSequenceResults | Where-Object { $_.passed -ne $true }).Count -or $upstream.lifetime.passed -ne $true -or $upstream.lifetime.samplingError -ne 0 -or $upstream.lifetime.postWarmupNetGrowth -gt 4 -or $upstream.lifetime.cacheStageGrowth -gt 4) { throw 'A retained-upstream native case or lifetime contract did not pass.' }
$upstreamSummary = [ordered]@{nativeUpstreamSkinCompatibilityPassed=$true;diskResources=$upstream.diskResources;supportedDiskPairs=$upstream.supportedDiskPairs;builtInContexts=$upstream.builtInContexts;notApplicableDiskPairs=$upstream.notApplicableDiskPairs;resourceRows=$upstream.resultCount;metadataComparisons=@($upstream.metadataTransitions).Count;styleComparisons=@($upstream.styleSequenceResults).Count;nativeLoadCalls=$upstream.nativeLoadCalls;postWarmupGdiGrowth=$upstream.lifetime.postWarmupNetGrowth;cacheStageGdiGrowth=$upstream.lifetime.cacheStageGrowth;qualification='Bounded native resource loading and selected field equivalence; no full visual, all-option or physical monitor qualification'}
$upstreamWitness = Read-JsonFile 'evidence/witnesses/upstream-compatibility/upstream-skin-probe.json'
$upstreamReceipt = Read-JsonFile 'evidence/witnesses/upstream-compatibility/upstream-skin-build-receipt.json'
if ($upstreamWitness.productSourceCommit -cne '2304b86b70465c832a708cf37615c9d6fa5c0209' -or $upstreamWitness.productSourceTree -cne '190d87f97590cc6b483cc0ae3f8ef63762b2c260' -or $upstreamWitness.diagnosticSourceCommit -cne 'ec0b582bbf1a573ea815902b32590935c8775b9c' -or $upstreamReceipt.productSource.commit -cne $upstreamWitness.productSourceCommit -or $upstreamReceipt.productSource.tree -cne $upstreamWitness.productSourceTree -or $upstreamReceipt.diagnosticSource.commit -cne $upstreamWitness.diagnosticSourceCommit -or $upstreamReceipt.diagnosticSource.tree -cne '13ec3f2a8536b5f9fa80d65bf9eede13c6f93827' -or $upstreamWitness.compatibility.passed -ne $true -or $upstreamWitness.compatibility.nativeLoadCalls -ne 758 -or @($upstreamWitness.compatibility.failures).Count -or $upstreamReceipt.safety.probeExitCode -ne 0 -or $upstreamReceipt.safety.reusedBytesUnchanged -ne $true -or $upstreamReceipt.safety.ownedSessionRemoved -ne $true) { throw 'The historical retained-resource witness lost its distinct product/diagnostic identity or successful result.' }
if ($win32Receipt.source.commit -cne $expectedSource -or $win32Receipt.source.tree -cne $expectedTree -or $win32Receipt.build.platform -cne 'Win32' -or $win32Receipt.safety.nativeBinaryExecuted -ne $false -or $win32Receipt.safety.shellRegistered -ne $false -or $win32Receipt.safety.installerBuilt -ne $false -or $win32Receipt.safety.binaryArtifactPublished -ne $false) { throw 'The final Win32 receipt does not identify the approved compile-only source.' }

$dialogCaptions = @{
    'native-evaluator-workbench.png'='Native evaluator workbench'
    'native-menu-settings.png'='Native Start menu settings'
    'native-skin-options.png'='Native skin-options settings'
    'native-workspace-presets.png'='Native workspace preset settings'
    'native-explorer-settings.png'='Native Explorer settings'
}
$styleCaptions = @('Classic, one column','Classic, two columns','Windows 7 style')
$images = [Collections.Generic.List[object]]::new()
$imageNames = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
foreach ($group in @(@{name='Menu and settings';rows=$checks.images},@{name='Responsive workbench';rows=$checks.workbenchImages},@{name='Split-control interaction';rows=$checks.splitImages})) {
    foreach ($row in $group.rows) {
        if (!$imageNames.Add([string]$row.path)) { throw 'The final capture index repeats an image.' }
        $relative = 'evidence/final/ui/' + $row.path
        $path = Get-PayloadPath $relative
        $size = Get-PngDimensions $path
        if ($size.width -ne $row.width -or $size.height -ne $row.height -or (Get-Sha256 $path) -cne $row.sha256) { throw "Original image dimensions/hash differ from the native capture checks: $($row.path)" }
        $caption = [string]$row.scenario
        $dpiText = 'No physical monitor transition is established by this capture.'
        if ($group.name -ceq 'Menu and settings') {
            $detail = @($mainReport.captures | Where-Object { $_.path -ceq $row.path })
            if ($detail.Count -ne 1) { throw 'A main capture lacks its original native metadata.' }
            if ($dialogCaptions.ContainsKey($row.path)) {
                $caption = $dialogCaptions[$row.path]
                $dpiText = 'Observed Windows DPI: ' + $detail[0].windowsDpi + '. This dialog uses native Windows controls. Physical monitor-DPI transitions remain unqualified.'
            } else {
                if ($detail[0].style -notin @(0,1,2)) { throw 'An original menu capture has an unknown layout identity.' }
                $caption = $detail[0].theme + ' | ' + $detail[0].colorway + ' | ' + $styleCaptions[[int]$detail[0].style] + ' | ' + $detail[0].scenario
                $dpiText = 'Requested menu/layout DPI: ' + $detail[0].dpi + '; observed Windows DPI: ' + $detail[0].windowsDpi + '. OverrideDPI is a layout fixture, not a physical monitor-DPI change.'
            }
        } elseif ($group.name -ceq 'Responsive workbench') {
            $dpiText = 'Observed Windows DPI: ' + $row.windowsDpi + '. This exercises real viewport resizing and focus, not a physical monitor transition.'
        } else {
            $caption += ' | state: ' + $row.state
            $scenario = @($splitReport.scenarios | Where-Object { $_.scenario -ceq $row.scenario })
            if ($scenario.Count -ne 1) { throw 'A split capture lacks its original scenario.' }
            $dpiText = 'Requested skin DPI: ' + $scenario[0].dpi + '. Physical mixed-monitor qualification remains pending.'
        }
        $images.Add([ordered]@{group=$group.name;path=$relative;name=$row.path;caption=$caption;width=$row.width;height=$row.height;sha256=$row.sha256;dpiExplanation=$dpiText})
    }
}
if ($images.Count -ne 52 -or @(Get-ChildItem -LiteralPath (Get-PayloadPath 'evidence/final/ui') -Filter '*.png' -File).Count -ne 52) { throw 'The exact final image inventory differs from 52 original PNGs.' }

# Preserve both search originals and compute a pixel difference without saving/re-encoding images.
$oldRelative = 'comparison/previous-native-search-resource.png'
$newRelative = 'comparison/final-native-search-resource.png'
$oldPath = Get-PayloadPath $oldRelative
$newPath = Get-PayloadPath $newRelative
$finalSearch = Get-PayloadPath 'evidence/final/ui/native-search-resource.png'
[IO.File]::Copy($finalSearch,$newPath,$false)
if ((Get-Sha256 $newPath) -cne (Get-Sha256 $finalSearch)) { throw 'The comparison copy changed the original final PNG bytes.' }
$oldSize = Get-PngDimensions $oldPath
$newSize = Get-PngDimensions $newPath
Add-Type -AssemblyName System.Drawing
$oldBitmap = [Drawing.Bitmap]::new($oldPath)
$newBitmap = [Drawing.Bitmap]::new($newPath)
try {
    $width = [Math]::Max($oldBitmap.Width,$newBitmap.Width)
    $height = [Math]::Max($oldBitmap.Height,$newBitmap.Height)
    [long]$different = 0
    [long]$missing = 0
    $left=$width; $top=$height; $right=-1; $bottom=-1
    for ($y=0; $y -lt $height; ++$y) {
        for ($x=0; $x -lt $width; ++$x) {
            $outside = $x -ge $oldBitmap.Width -or $y -ge $oldBitmap.Height -or $x -ge $newBitmap.Width -or $y -ge $newBitmap.Height
            $changed = $outside -or $oldBitmap.GetPixel($x,$y).ToArgb() -ne $newBitmap.GetPixel($x,$y).ToArgb()
            if ($changed) {
                ++$different
                if ($outside) { ++$missing }
                $left=[Math]::Min($left,$x);$top=[Math]::Min($top,$y);$right=[Math]::Max($right,$x);$bottom=[Math]::Max($bottom,$y)
            }
        }
    }
} finally { $newBitmap.Dispose(); $oldBitmap.Dispose() }
$previous = @($spec.artifacts | Where-Object { $_.id -ceq 'previous-ui' })[0]
$comparison = [ordered]@{
    schemaVersion=1
    method='System.Drawing decoded ARGB comparison; no PNG save, transformation or re-encoding'
    previous=[ordered]@{sourceCommit=$previous.sourceCommit;sourceTree=$previous.sourceTree;artifactId=$previous.artifactId;path=$oldRelative;sha256=(Get-Sha256 $oldPath);width=$oldSize.width;height=$oldSize.height}
    final=[ordered]@{sourceCommit=$expectedSource;sourceTree=$expectedTree;path=$newRelative;sha256=(Get-Sha256 $newPath);width=$newSize.width;height=$newSize.height}
    sameDimensions=($oldSize.width -eq $newSize.width -and $oldSize.height -eq $newSize.height)
    comparedWidth=$width;comparedHeight=$height;changedPixels=$different;pixelsOutsideOneImage=$missing
    changedBounds=if ($different) { [ordered]@{left=$left;top=$top;rightInclusive=$right;bottomInclusive=$bottom;width=$right-$left+1;height=$bottom-$top+1} } else { $null }
    originalBytesPreserved=$true
    interpretation='Difference measurement only; inspect unchanged originals. This does not relabel an older capture as final-source evidence.'
}
Write-Utf8 (Get-PayloadPath 'comparison/search-pixel-comparison.json') (($comparison | ConvertTo-Json -Depth 12) + [Environment]::NewLine)
$originalFiles.Add([ordered]@{path=$newRelative;bytes=(Get-Item -LiteralPath $newPath).Length;sha256=(Get-Sha256 $newPath);artifactKey='final-ui';artifactId=(@($spec.artifacts | Where-Object { $_.id -ceq 'final-ui' })[0].artifactId);archiveMember='native-search-resource.png';sourceCommit=$expectedSource;sourceTree=$expectedTree;originalBytes=$true;duplicateForComparison=$true})

$mainRun = @($spec.artifacts | Where-Object { $_.id -ceq 'final-ui' })[0].runId
$win32Run = @($spec.artifacts | Where-Object { $_.id -ceq 'final-win32' })[0].runId
$readme = @"
# Open-Shell Extreme — offline native evaluator handoff

Final source: $expectedSource
Final tree: $expectedTree
Main native qualification: https://github.com/$repository/actions/runs/$mainRun
Win32 compile-only witness: https://github.com/$repository/actions/runs/$win32Run
Source: https://github.com/$repository/tree/$expectedSource
Build, settings and rollback guide: https://github.com/$repository/blob/$expectedSource/docs/WINDOWS-EVALUATOR.md
Physical qualification card: https://github.com/$repository/blob/$expectedSource/docs/PHYSICAL-SHELL-QUALIFICATION.md

## Review and try

Open index.html to review the 52 unchanged final native captures and their source, dimensions and hashes. The capture files and raw JSON/XML/CSV reports are ordinary offline files; the index does not load external assets.

Extract evaluator/$([IO.Path]::GetFileName($innerPath)) into a fresh ordinary local writable folder. Keep its original checksum and EVALUATOR-ONLY marker. On Windows 11 x64 with Windows Sandbox already enabled, run Evaluate.cmd from that extracted folder. No separately installed C++ runtime is needed.

Compare Workshop, Foundry and Slate; try classic, two-column and Windows 7 layouts; replace a search query; inspect the native Explorer settings; then close the Sandbox. Report the exact tested source, Windows build, DPI and PASS/FAIL observations. The delivered package does not install or register shell components on the owner desktop.

Closing Windows Sandbox discards its session settings and processes. Its task screenshots and reports remain under the extracted package's Evidence directory. Delete that extracted package and its Evidence folder when no longer wanted. No host uninstall is needed. Physical installation, Explorer integration, logon recovery, crash/uninstall and mixed-monitor DPI acceptance remain pending.

## Evidence boundaries

The main 52-image/nine-suite result was observed on a GitHub-hosted Windows Server 2022 VM. Requested menu OverrideDPI values are layout fixtures, not proof of physical monitor changes. The Win32 witness compiled and statically inspected x86 outputs without executing, registering or publishing those binaries.

The retained-upstream skin subgroup passed 758 native loads: 564 primary calls + 38 metadata comparisons × 3 calls + 40 style comparisons × 2 calls = 758 calls. It covers sixteen original resource files in 34 supported file/layout pairs and four built-in contexts, including Luna variations. Unsupported partner-extension requests were excluded explicitly. This is bounded loading and selected-field equivalence, not a complete visual or all-option qualification.

The separately retained ec0b582 compatibility witness used final2304 loader/parser source and original delivered resource bytes with an added observer. Its diagnostic DLL was not the delivered DLL. The final af283 native report independently runs the retained check inside the source-matched evaluator.

The final split suite independently qualifies ordinary Enter and Shift+Enter inside the marked evaluator-owned session. The command-handle witness remains a separate persistent Shift+Enter exercise. Historical RED reports remain unchanged and identify their own older source; they are not rewritten as final-source failures or passes.

comparison/ contains the unchanged earlier and final search screenshots and a derived pixel-difference measurement. No screenshot was edited, recompressed or reconstructed.

HANDOFF-MANIFEST.json records every payload file except itself, each selected original member, all verified outer artifact hashes and sizes, source/run identities, and the inner evaluator verification. The adjacent ZIP checksum covers the complete archive, including that manifest. Outer input ZIPs were temporary assembly downloads and are not nested here. Original report bytes, the evaluator inner ZIP and its original checksum are preserved.

## Assembly scope

This packaging job downloaded approved immutable artifacts, verified lengths/hashes and copied selected bytes. It did not rebuild, execute native product binaries, register shell components, install software, publish a release, merge a branch or modify production settings.
"@
Write-Utf8 (Get-PayloadPath 'README.md') ($readme + [Environment]::NewLine)

$html = [Text.StringBuilder]::new()
[void]$html.AppendLine('<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Open-Shell Extreme — native evidence</title><style>body{margin:0;background:#eef0f2;color:#17202a;font:16px/1.55 system-ui,sans-serif}main{max-width:1480px;margin:auto;padding:32px}h1,h2,h3{line-height:1.2}h1{font-size:32px}code,.hash{overflow-wrap:anywhere;font:13px/1.5 ui-monospace,monospace}.panel,figure{background:#fff;border:1px solid #c9d0d7;border-radius:8px;padding:20px}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:18px}figure{margin:0;min-width:0}figure img{display:block;max-width:100%;height:auto;margin:0 auto 16px}figcaption{overflow-wrap:anywhere}a{color:#175a92}table{width:100%;border-collapse:collapse;background:white}th,td{padding:10px;text-align:left;border:1px solid #c9d0d7;vertical-align:top}section{margin:32px 0}.small{font-size:14px}.tag{font-weight:700;color:#364a5c}ul{padding-left:24px}</style></head><body><main>')
[void]$html.AppendLine('<h1>Open-Shell Extreme — native evidence</h1><div class="panel"><p><strong>52 original final captures; nine native suites passed, including retained-upstream skin coverage.</strong> Images link to unchanged PNG files. Captions and hashes are read from the final native evidence.</p><p>Source <code>' + (Escape-Html $expectedSource) + '</code><br>Tree <code>' + (Escape-Html $expectedTree) + '</code><br>Native run <a href="https://github.com/' + $repository + '/actions/runs/' + $mainRun + '">' + $mainRun + '</a>; Win32 compile-only run <a href="https://github.com/' + $repository + '/actions/runs/' + $win32Run + '">' + $win32Run + '</a>.</p><p>Observed environment: ' + (Escape-Html ($checks.environment.os + ', version ' + $checks.environment.version)) + '. Physical Windows 11 shell/owner acceptance is pending. Requested menu OverrideDPI is a layout fixture, not a physical monitor-DPI transition.</p><p><a href="README.md">Owner test and rollback</a> · <a href="HANDOFF-MANIFEST.json">Hashes and provenance</a> · <a href="evidence/final/ui/capture-checks.json">Original nine-suite checks</a> · <a href="' + (Get-LinkPath $zipMembers[0].destination) + '">Original evaluator ZIP</a></p></div>')
foreach ($groupName in @('Menu and settings','Responsive workbench','Split-control interaction')) {
    [void]$html.AppendLine('<section><h2>' + (Escape-Html $groupName) + '</h2><div class="grid">')
    foreach ($capture in $images | Where-Object { $_.group -ceq $groupName }) {
        $href = Get-LinkPath $capture.path
        [void]$html.AppendLine('<figure><a href="' + $href + '"><img loading="lazy" src="' + $href + '" alt="' + (Escape-Html $capture.caption) + '"></a><figcaption><strong>' + (Escape-Html $capture.caption) + '</strong><p class="small">' + $capture.width + ' × ' + $capture.height + ' pixels. ' + (Escape-Html $capture.dpiExplanation) + '</p><p class="hash">SHA256 ' + $capture.sha256 + '</p><a href="' + $href + '">Open unchanged original</a></figcaption></figure>')
    }
    [void]$html.AppendLine('</div></section>')
}
[void]$html.AppendLine('<section><h2>Search capture comparison</h2><p>The previous image belongs to ' + (Escape-Html $previous.sourceCommit) + '; the final image belongs to ' + (Escape-Html $expectedSource) + '. Both files retain their original bytes. The decoded ARGB comparison found ' + $different + ' changed pixels. <a href="comparison/search-pixel-comparison.json">Exact bounds, hashes and method</a>.</p><div class="grid"><figure><a href="' + $oldRelative + '"><img src="' + $oldRelative + '" alt="Previous source search capture"></a><figcaption>Previous source: ' + (Escape-Html $previous.sourceCommit) + '</figcaption></figure><figure><a href="' + $newRelative + '"><img src="' + $newRelative + '" alt="Final source search capture"></a><figcaption>Final source: ' + (Escape-Html $expectedSource) + '</figcaption></figure></div></section>')
[void]$html.AppendLine('<section><h2>Original reports and controlled witnesses</h2><p>Historical RED failures remain unchanged. Each row identifies that witness source, not the final source. Native reports are separate from workflow success/failure.</p><table><thead><tr><th>Input</th><th>Source and native disposition</th><th>Original report files</th></tr></thead><tbody>')
foreach ($item in $spec.artifacts) {
    $links = @($item.files | Where-Object { [IO.Path]::GetExtension($_.path) -cin @('.json','.xml','.csv','.txt','.log','.binlog') } | ForEach-Object { '<a href="' + (Get-LinkPath $_.destination) + '">' + (Escape-Html $_.path) + '</a>' })
    if (!$links.Count) { continue }
    [void]$html.AppendLine('<tr><td>' + (Escape-Html $item.id) + '<br><a href="https://github.com/' + $repository + '/actions/runs/' + $item.runId + '">Run ' + $item.runId + '</a></td><td><code>' + (Escape-Html $item.sourceCommit) + '</code><br>' + (Escape-Html $item.expectedNativeResult) + '</td><td>' + ($links -join '<br>') + '</td></tr>')
}
[void]$html.AppendLine('</tbody></table></section><p class="small">Static offline index. No image transformation, external assets, scripts or product execution.</p></main></body></html>')
Write-Utf8 (Get-PayloadPath 'index.html') $html.ToString()

# Verify originals again after indexing, then hash every delivered file.
foreach ($file in $originalFiles) {
    $path = Get-PayloadPath $file.path
    if ((Get-Item -LiteralPath $path).Length -ne $file.bytes -or (Get-Sha256 $path) -cne $file.sha256) { throw "Assembly modified an original file: $($file.path)" }
}
$manifestFiles = @(Get-ChildItem -LiteralPath $payload -File -Recurse | Sort-Object FullName | ForEach-Object {
    if ($_.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'A payload file became a reparse point.' }
    [ordered]@{path=$_.FullName.Substring($payload.Length+1).Replace('\','/');bytes=$_.Length;sha256=(Get-Sha256 $_.FullName)}
})
$handoff = [ordered]@{
    schemaVersion=1
    source=[ordered]@{repository=$repository;commit=$expectedSource;tree=$expectedTree}
    assembly=[ordered]@{workflowCommit=$env:GITHUB_SHA;runId=$env:GITHUB_RUN_ID;runAttempt=$env:GITHUB_RUN_ATTEMPT;createdUtc=[DateTime]::UtcNow.ToString('o');nativeExecution=$false;nativeRebuild=$false;shellRegistration=$false;releasePublished=$false;imageReencoding=$false}
    evaluator=$innerVerification
    finalCaptureCount=$images.Count
    nativeGates=$checks.gates
    retainedUpstreamSkins=$upstreamSummary
    artifacts=$artifactProvenance.ToArray()
    originalFiles=$originalFiles.ToArray()
    comparison=$comparison
    manifestCoverage='All payload files except HANDOFF-MANIFEST.json itself. The outer handoff ZIP checksum covers that manifest too.'
    files=$manifestFiles
}
Write-Utf8 (Get-PayloadPath 'HANDOFF-MANIFEST.json') (($handoff | ConvertTo-Json -Depth 32) + [Environment]::NewLine)
$zipName = 'Open-Shell-Extreme-Handoff-' + $expectedSource.Substring(0,12) + '.zip'
$handoffZip = Join-Path $output $zipName
[IO.Compression.ZipFile]::CreateFromDirectory($payload,$handoffZip,[IO.Compression.CompressionLevel]::Optimal,$false)
$handoffHash = Get-Sha256 $handoffZip
Write-Utf8 ($handoffZip + '.sha256') ($handoffHash + '  ' + $zipName + [Environment]::NewLine)
$summary = [ordered]@{schemaVersion=1;sourceCommit=$expectedSource;sourceTree=$expectedTree;assemblyWorkflow=$env:GITHUB_SHA;artifactInputs=$artifactProvenance.Count;originalFiles=$originalFiles.Count;payloadFiles=$manifestFiles.Count+1;finalNativePngs=$images.Count;retainedUpstreamSkins=$upstreamSummary;innerEvaluator=$innerVerification;zipName=$zipName;zipBytes=(Get-Item -LiteralPath $handoffZip).Length;zipSha256=$handoffHash;searchComparison=$comparison}
Write-Host ('EXTREME_HANDOFF_REPORT_JSON:' + ($summary | ConvertTo-Json -Depth 16 -Compress))

# Original bytes only, bounded to two MiB of base64, for review during executor outages.
$review = [Collections.Generic.List[object]]::new()
foreach ($name in @('native-search-resource.png','native-evaluator-workbench.png','native-explorer-settings.png','native-skin-options.png','native-long-unicode-submenu.png')) {
    $review.Add(@{name=$name;path=(Get-PayloadPath ('evidence/final/ui/' + $name))})
}
$review.Add(@{name='previous-native-search-resource.png';path=$oldPath})
foreach ($capture in $images) {
    if ($capture.name -cnotin @($review | ForEach-Object { $_.name })) { $review.Add(@{name=$capture.name;path=(Get-PayloadPath $capture.path)}) }
}
[long]$logged = 0
foreach ($capture in $review) {
    $bytes = [IO.File]::ReadAllBytes($capture.path)
    $base64Bytes = 4 * [Math]::Ceiling($bytes.Length/3.0)
    if ($bytes.Length -ge 1048576 -or $logged + $base64Bytes -gt 2097152) { continue }
    $logged += $base64Bytes
    Write-Host ('EXTREME_HANDOFF_CAPTURE_BASE64:' + $capture.name + ':' + [Convert]::ToBase64String($bytes))
}
Write-Host ("Original capture log payload: " + $logged + " base64 bytes. Full original PNGs remain in the handoff ZIP.")
