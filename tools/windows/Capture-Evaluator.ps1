# UXUI-Extreme: execute real native windows only in a recognized disposable environment.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$PackageRoot,
    [Parameter(Mandatory = $true)][string]$OutputRoot,
    [string]$ExpectedSource = ''
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$ciHost = $env:GITHUB_ACTIONS -eq 'true' -and $env:RUNNER_ENVIRONMENT -eq 'github-hosted'
$sandboxHost = $env:USERNAME -ieq 'WDAGUtilityAccount'
if (!$ciHost -and !$sandboxHost) { throw 'Native capture is restricted to the disposable CI runner or Windows Sandbox.' }
$package = (Resolve-Path -LiteralPath $PackageRoot).Path
$manifest = & (Join-Path $package 'Verify-Package.ps1') -PackageRoot $package -ExpectedSource $ExpectedSource
New-Item -ItemType Directory -Force -Path $OutputRoot | Out-Null
$output = (Resolve-Path -LiteralPath $OutputRoot).Path
$executable = Join-Path $package 'ExtremeEvaluator.exe'
function Invoke-Evaluator {
    param([string]$Arguments, [int]$TimeoutMs = 240000, [switch]$StripCiEnvironment)
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $executable
    $psi.Arguments = $Arguments
    $psi.WorkingDirectory = $package
    $psi.UseShellExecute = $false
    if ($StripCiEnvironment) {
        $psi.EnvironmentVariables.Remove('GITHUB_ACTIONS')
        $psi.EnvironmentVariables.Remove('RUNNER_ENVIRONMENT')
        # On a Sandbox account the guard intentionally remains allowed; the negative
        # CI test below runs only on the hosted runner's ordinary runner account.
    }
    $process = [Diagnostics.Process]::Start($psi)
    try {
        if (!$process.WaitForExit($TimeoutMs)) {
            $process.Kill()
            throw "Native evaluator timed out: $Arguments"
        }
        return $process.ExitCode
    } finally {
        $process.Dispose()
    }
}
function Invoke-ModuleGuard {
    param([string]$ReportPath)
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
    $script = Join-Path $package 'Test-ModuleGuard.ps1'
    $psi.Arguments = '-NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "' + $script + '" -PackageRoot "' + $package + '" -OutputPath "' + $ReportPath + '" -ExpectedSource "' + $manifest.source.commit + '"'
    $psi.WorkingDirectory = $package
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $process = [Diagnostics.Process]::Start($psi)
    try {
        $outTask = $process.StandardOutput.ReadToEndAsync()
        $errTask = $process.StandardError.ReadToEndAsync()
        if (!$process.WaitForExit(60000)) { $process.Kill(); throw 'Direct DLL guard test exceeded its 60-second deadline.' }
        $outText = $outTask.GetAwaiter().GetResult()
        $errText = $errTask.GetAwaiter().GetResult()
        ($outText + [Environment]::NewLine + $errText) | Set-Content -LiteralPath (Join-Path $output 'dll-guard-child.log') -Encoding utf8
        return $process.ExitCode
    } finally { $process.Dispose() }
}
function Get-RegistrySnapshot {
    $rows = @()
    foreach ($key in @('HKCU\Software\OpenShell', 'HKCU\Software\IvoSoft')) {
        $rows += "KEY:$key"
        # Absent keys are expected. Capture native stderr without turning absence into
        # a PowerShell terminating error; no registry write is made.
        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = Join-Path $env:WINDIR 'System32/reg.exe'
        $psi.Arguments = 'query "' + $key + '" /s'
        $psi.UseShellExecute = $false
        $psi.RedirectStandardOutput = $true
        $psi.RedirectStandardError = $true
        $process = [Diagnostics.Process]::Start($psi)
        try {
            $outTask = $process.StandardOutput.ReadToEndAsync()
            $errTask = $process.StandardError.ReadToEndAsync()
            if (!$process.WaitForExit(10000)) { $process.Kill(); throw 'Registry snapshot timed out.' }
            $rows += $outTask.GetAwaiter().GetResult()
            $rows += $errTask.GetAwaiter().GetResult()
            $rows += "EXIT:$($process.ExitCode)"
        } finally { $process.Dispose() }
    }
    return ($rows -join [Environment]::NewLine)
}
# Source identity failures remain fatal even while independent UI failures are collected.
function Assert-ReportSource {
    param([object]$Report, [string]$Name)
    if (!$Report -or !$Report.PSObject.Properties['sourceCommit'] -or $Report.sourceCommit -cne $manifest.source.commit) {
        throw [System.Security.SecurityException]::new("Source identity failure in $Name.")
    }
}
function Stop-EvaluatorProcesses {
    # Address only binaries from this verified isolated package, never global names.
    $children = @(Get-Process | Where-Object {
        try { $_.Path -and $_.Path.StartsWith($package + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) } catch { $false }
    })
    foreach ($child in $children) {
        try {
            if (!$child.HasExited) {
                $child.Kill()
                if (!$child.WaitForExit(5000)) { Write-Warning "An isolated evaluator process did not retire: $($child.Id)" }
            }
        } catch { Write-Verbose "An isolated evaluator process already retired: $($child.Id)" }
        finally { $child.Dispose() }
    }
}
$qualification = [ordered]@{
    gates = [ordered]@{skins=$false;captures=$false;search=$false;presets=$false;explorer=$false;accessibility=$false;workbench=$false;split=$false;commands=$false}
    failures = New-Object 'System.Collections.Generic.List[object]'
    images = @()
    searchScenarios = 0
    presetScenarios = 0
    explorerScenarios = 0
    accessibilityScenarios = 0
    workbenchScenarios = 0
    workbenchImages = @()
    splitScenarios = 0
    splitImages = @()
    commandCount = 0
}
function Invoke-QualificationGate {
    param([string]$Name, [scriptblock]$Body)
    try {
        & $Body
        $qualification.gates[$Name] = $true
    } catch [System.Security.SecurityException] {
        throw
    } catch {
        $qualification.failures.Add([ordered]@{stage=$Name;message=$_.Exception.Message})
        Write-Warning ("Native " + $Name + " gate failed: " + $_.Exception.Message)
    } finally {
        # A timed-out native parent must not leave a menu child blocking the next suite.
        Stop-EvaluatorProcesses
    }
}
try {
    if ($ciHost -and !$sandboxHost) {
        $before = Get-RegistrySnapshot
        $guardExit = Invoke-Evaluator -Arguments '--guard-probe' -TimeoutMs 10000 -StripCiEnvironment
        $after = Get-RegistrySnapshot
        if ($guardExit -ne 2) { throw "The evaluator allowed an ordinary host context (exit $guardExit)." }
        if ($before -cne $after) { throw 'Host-refusal probe changed Open-Shell/Classic Shell settings.' }
        [ordered]@{schemaVersion=1;sourceCommit=$manifest.source.commit;exitCode=$guardExit;registryUnchanged=$true;evidence='runtime accidental-launch refusal; not VM attestation'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $output 'guard-probe.json') -Encoding utf8
    }
    $moduleReportPath = Join-Path $output 'dll-guard-probe.json'
    $before = Get-RegistrySnapshot
    try { $moduleGuardExit = Invoke-ModuleGuard -ReportPath $moduleReportPath }
    finally {
        $after = Get-RegistrySnapshot
        if ($before -cne $after) { throw 'Direct DLL refusal changed Open-Shell/Classic Shell settings.' }
    }
    if ($moduleGuardExit -ne 0) { throw "Direct marked-DLL refusal failed (exit $moduleGuardExit); inspect dll-guard-child.log and dll-guard-probe.json." }
    $moduleGuard = Get-Content -LiteralPath $moduleReportPath -Raw | ConvertFrom-Json
    if ($moduleGuard.schemaVersion -ne 1 -or $moduleGuard.sourceCommit -cne $manifest.source.commit -or @($moduleGuard.results).Count -ne 3) { throw 'Direct DLL guard report is incomplete or source-mismatched.' }
    foreach ($name in @('StartMenuDLL.dll', 'ClassicExplorer64.dll', 'StartMenuHelper64.dll')) {
        $result = @($moduleGuard.results | Where-Object { $_.module -ceq $name })
        if ($result.Count -ne 1 -or $result[0].loaded -or !$result[0].rejected -or $result[0].win32Error -ne 1114) { throw "The actual marked DLL did not reject initialization: $name" }
    }
    $moduleGuard | Add-Member -NotePropertyName registryUnchanged -NotePropertyValue $true
    $moduleGuard | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $moduleReportPath -Encoding utf8
    # Each suite owns a fresh native process. Retain all independent adverse evidence.
    Invoke-QualificationGate -Name 'skins' -Body {
        $probePath = Join-Path $output 'skin-probe.json'
        $probeExit = Invoke-Evaluator -Arguments ('--probe-skins "' + $probePath + '"')
        $probe = Get-Content -LiteralPath $probePath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $probe -Name 'skin-probe.json'
        if ($probeExit -ne 0) { throw "Native skin loading failed (exit $probeExit)." }
        if ($probe.schemaVersion -ne 1 -or @($probe.failures).Count) { throw 'Native skin probe failed its report contract.' }
        if ($probe.resultCount -ne 480 -or @($probe.results).Count -ne 480 -or @($probe.results | Where-Object { !$_.loaded -or !$_.contractPassed }).Count) { throw 'The native loader did not pass every required skin/resource contract.' }
        if (!$probe.lifetime.contractPassed -or !$probe.lifetime.samplesValid -or $probe.lifetime.repeatedGrowth -or $probe.lifetime.measuredRounds -ne 3 -or $probe.lifetime.totalLoads -ne 1344 -or $probe.lifetime.loadFailures) { throw 'Native repeated skin load/reset lifetime did not pass.' }
        $cache = $probe.cacheTransitions
        if ($cache.resultCount -ne 54 -or @($cache.results).Count -ne 54 -or $cache.failureCount -ne 0 -or !$cache.contractPassed -or @($cache.results | Where-Object { !$_.loaded -or !$_.contractPassed }).Count) { throw 'Native same-object skin cache transitions did not pass all 54 cases.' }
        $mask = $probe.invalidMask
        if (!$mask.fixturePatched -or !$mask.baseBitmapVerified -or !$mask.missingMaskVerified -or !$mask.warmupFailedAsExpected -or $mask.iterations -ne 64 -or $mask.expectedFailures -ne 64 -or !$mask.cleanupSucceeded -or !$mask.contractPassed -or $mask.stage -cne 'completed' -or $mask.errorCode -ne 0) { throw 'Native invalid-mask recovery did not verify, reject and clean its 64 fixture loads.' }
        if ($mask.allowedGdiGrowth -ne 4 -or $mask.gdiBefore -lt 0 -or $mask.gdiAfter -lt 0 -or ([long]$mask.gdiAfter - [long]$mask.gdiBefore) -ne [long]$mask.gdiDelta -or $mask.gdiDelta -gt $mask.allowedGdiGrowth) { throw 'Native invalid-mask recovery exceeded or misstated the bounded GDI growth contract.' }
        $split = $probe.splitStates
        if ($split.resultCount -ne 252 -or @($split.results).Count -ne 252 -or $split.failureCount -ne 0 -or $split.itemCount -ne 1197 -or $split.stateCount -ne 3591 -or $split.halvesPerAtlas -ne 2 -or $split.statesPerAtlas -ne 3 -or !$split.contractPassed -or $split.normalMenuState -cne 'transparent' -or $split.normalShutdownState -cne 'opaque') { throw 'Native split-atlas state coverage is incomplete.' }
        $splitNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        $splitItems = 0
        $splitStates = 0
        foreach ($result in $split.results) {
            $identity = "$($result.skin)|$($result.style)|$($result.dpi)|$($result.mode)"
            if (!$splitNames.Add($identity) -or !$result.loaded -or !$result.contractPassed -or !$result.geometryPassed -or !$result.alphaPassed -or !$result.flatPassed -or !$result.gradientPassed -or !$result.systemSelectionPassed) { throw 'A native split-atlas geometry, alpha, gradient or system-colour result failed.' }
            if ($result.skin -cnotin @('Extreme Workshop','Extreme Foundry','Extreme Slate') -or $result.style -notin @(0,1,2,3) -or $result.dpi -notin @(96,120,144,168,192,216,240) -or $result.mode -cnotin @('flat','gradient','system-colours') -or $result.items -le 0 -or $result.states -ne $result.items * 3) { throw 'Native split-atlas case identity or state count is invalid.' }
            $splitItems += $result.items
            $splitStates += $result.states
        }
        if ($splitItems -ne 1197 -or $splitStates -ne 3591) { throw 'Native split-atlas totals disagree with their result rows.' }
        # UXUI-Extreme: retain the original disk resources and built-in contexts
        # in the same native gate; each row must have its exact supported identity.
        $upstreamResourceNames=@('Classic Skin.skin','Full Glass.skin','Immersive.skin','Metro.skin','Smoked Glass.skin','Windows Aero.skin','Windows Basic.skin','Windows 8.skin','Windows XP Luna.skin','Classic Skin.skin7','Immersive.skin7','Metallic.skin7','Metro.skin7','Midnight.skin7','Windows Aero.skin7','Windows 8.skin7')
        $upstream = $probe.upstreamCompatibility
        if (!$upstream.passed -or @($upstream.failures).Count -or $upstream.diskResources -ne 16 -or $upstream.supportedDiskPairs -ne 34 -or $upstream.builtInContexts -ne 4 -or $upstream.notApplicableDiskPairs -ne 30 -or @($upstream.inventory).Count -ne 16 -or $upstream.resultCount -ne 564 -or @($upstream.results).Count -ne 564 -or $upstream.nativeLoadCalls -ne 758) { throw 'Original/default resource matrix failed or is incomplete.' }
        if (@($upstream.results | Where-Object { !$_.loaded -or !$_.resolvedFileVerified -or !$_.nativeResourceFieldsValid -or !$_.nativeErrorEmpty -or !$_.passed }).Count -or @($upstream.metadataTransitions).Count -ne 38 -or @($upstream.metadataTransitions | Where-Object { !$_.metadataLoadedWithoutFont -or !$_.nativeErrorsEmpty -or !$_.resourceReloaded -or !$_.freshResourceLoaded -or !$_.recordedFieldsEquivalent -or !$_.passed }).Count -or @($upstream.styleSequenceResults).Count -ne 40 -or @($upstream.styleSequenceResults | Where-Object { !$_.reusedLoaded -or !$_.freshLoaded -or !$_.nativeErrorsEmpty -or !$_.recordedFieldsEquivalent -or !$_.passed }).Count) { throw 'Fresh/resource/cache equivalence did not pass every supported case.' }
        if (!$upstream.lifetime.passed -or $upstream.lifetime.warmupRounds -ne 1 -or $upstream.lifetime.measuredRounds -ne 3 -or $upstream.lifetime.loadsPerRound -ne 141 -or @($upstream.lifetime.rounds).Count -ne 4 -or $upstream.lifetime.samplingError -ne 0 -or $upstream.lifetime.repeatedGrowth -or $upstream.lifetime.postWarmupNetGrowth -gt 4 -or $upstream.lifetime.cacheStageGrowth -gt 4) { throw 'Bounded resource lifetime did not pass.' }
        if ($upstream.schemaVersion -ne 1 -or $upstream.nativeLoadCalls -ne ($upstream.resultCount + 3*@($upstream.metadataTransitions).Count + 2*@($upstream.styleSequenceResults).Count)) { throw 'Native call accounting disagrees with the actual result groups.' }
        function Get-UpstreamSupportedStyles([string]$Name) {
            if ($Name -ceq '<built-in>') { return @(0,1,2,3) }
            if ($Name -cnotin $upstreamResourceNames) { throw "Unknown original resource identity: $Name" }
            if ($Name.EndsWith('.skin7',[StringComparison]::Ordinal)) { return @(2) }
            return @(0,1,3)
        }
        function Get-UpstreamExpectedVersion([string]$Name) {
            if ($Name -ceq '<built-in>') { return 1 }
            if ($Name -cin @('Immersive.skin','Immersive.skin7','Metro.skin','Metro.skin7','Midnight.skin7')) { return 3 }
            return 2
        }
        $inventoryIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
        foreach ($item in $upstream.inventory) {
            if ($item.resource -cnotin $upstreamResourceNames -or !$inventoryIds.Add([string]$item.resource)) { throw 'Original inventory identity is duplicated or unknown.' }
            $supported=@(Get-UpstreamSupportedStyles $item.resource)
            $unsupported=@(0..3 | Where-Object { $_ -notin $supported })
            $variations=if ($item.resource -ceq 'Windows XP Luna.skin') { 3 } else { 0 }
            if ((@($item.supportedStyles|Sort-Object)-join ',') -cne ($supported-join ',') -or (@($item.notApplicableStyles|Sort-Object)-join ',') -cne ($unsupported-join ',') -or $item.version -ne (Get-UpstreamExpectedVersion $item.resource) -or $item.nativeVariations -ne $variations) { throw 'An original resource was assigned an unsupported layout or version/variation contract.' }
        }
        $resultIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
        foreach ($row in $upstream.results) {
            $supported=@(Get-UpstreamSupportedStyles $row.resource)
            if ($row.style -notin $supported -or $row.dpi -notin @(96,144,192) -or $row.round -notin @(0,1,2,3) -or $row.version -ne (Get-UpstreamExpectedVersion $row.resource) -or $row.builtIn -ne ($row.resource -ceq '<built-in>')) { throw 'A native resource result has an unsupported identity.' }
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
        foreach ($row in $upstream.metadataTransitions) {
            if ($row.style -notin @(Get-UpstreamSupportedStyles $row.resource) -or !$metadataIds.Add("$($row.resource)|$($row.style)")) { throw 'Metadata/resource coverage is duplicated or unsupported.' }
            $route=if ($row.resource -ceq '<built-in>') { 'built-in-reset-and-reload' } else { 'named-resource-cache-key-transition' }
            if ($row.route -cne $route) { throw 'Builtin reset/reload was mislabelled as a cache operation.' }
        }
        $styleIds=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
        foreach ($row in $upstream.styleSequenceResults) {
            if ($row.resource -cne '<built-in>' -and ($row.resource -cnotin $upstreamResourceNames -or !$row.resource.EndsWith('.skin',[StringComparison]::Ordinal))) { throw 'Unsupported style-sequence resource.' }
            $edge="$($row.fromStyle)|$($row.style)"
            if ($edge -cnotin @('-1|0','0|1','1|3','3|0') -or !$styleIds.Add("$($row.resource)|$edge")) { throw 'Style-sequence coverage is duplicated or unsupported.' }
            $route=if ($row.resource -ceq '<built-in>') { 'built-in-reset-and-reload' } else { 'named-resource-cache-key-transition' }
            if ($row.route -cne $route) { throw 'Builtin style reset/reload was mislabelled.' }
        }
        $roundIds=[Collections.Generic.HashSet[int]]::new()
        $previousGdi=$null
        foreach ($round in $upstream.lifetime.rounds) {
            if ($round.round -notin @(0,1,2,3) -or !$roundIds.Add([int]$round.round) -or $round.round -ne ($roundIds.Count - 1) -or $round.loads -ne 141 -or $round.failures -ne 0 -or $round.warmup -ne ($round.round -eq 0) -or $round.gdiObjects -lt 0) { throw 'Native lifetime rounds are incomplete or inconsistent.' }
            if ($null -ne $previousGdi -and $round.delta -ne ($round.gdiObjects-$previousGdi)) { throw 'Native lifetime delta arithmetic disagrees.' }
            $previousGdi=$round.gdiObjects
        }
        if ($upstream.lifetime.postWarmupNetGrowth -ne ($upstream.lifetime.rounds[3].gdiObjects-$upstream.lifetime.rounds[0].gdiObjects) -or $upstream.lifetime.cacheStageGrowth -ne ($upstream.lifetime.gdiAfterProbe-$upstream.lifetime.rounds[3].gdiObjects)) { throw 'Native lifetime totals disagree.' }
    }
    Invoke-QualificationGate -Name 'captures' -Body {
        $captureExit = Invoke-Evaluator -Arguments ('--capture-matrix "' + $output + '"')
        $report = Get-Content -LiteralPath (Join-Path $output 'capture-report.json') -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $report -Name 'capture-report.json'
        if ($captureExit -ne 0) { throw "Native capture matrix failed (exit $captureExit)." }
        if ($report.schemaVersion -ne 1) { throw 'Unsupported native capture report schema.' }
        if (@($report.failures).Count -or $report.expectedCaptures -ne 28 -or @($report.captures).Count -ne $report.expectedCaptures -or !$report.fixtureValuesRestored) { throw 'Native capture matrix is incomplete or failed to restore fixture settings.' }
        Add-Type -AssemblyName System.Drawing
        $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
        $hashes = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        foreach ($capture in $report.captures) {
            $relative = [string]$capture.path
            if ($relative -notmatch '^[A-Za-z0-9][A-Za-z0-9_.-]*\.(png|bmp)$' -or !$seen.Add($relative)) { throw "Unsafe or duplicate capture path: $relative" }
            if ($capture.kind -cne 'native-window') { throw "Capture is not a native window: $relative" }
            $file = Join-Path $output $relative
            $bitmap = [Drawing.Bitmap]::FromFile($file)
            try {
                if ($bitmap.Width -ne $capture.width -or $bitmap.Height -ne $capture.height) { throw "Capture dimensions disagree: $relative" }
                if ($bitmap.Width -lt 160 -or $bitmap.Height -lt 120 -or $bitmap.Width -gt 8192 -or $bitmap.Height -gt 8192) { throw "Implausible capture dimensions: $relative" }
                $colours = New-Object 'System.Collections.Generic.HashSet[int]'
                $dx = [Math]::Max(1, [int]($bitmap.Width / 64))
                $dy = [Math]::Max(1, [int]($bitmap.Height / 64))
                for ($y=0; $y -lt $bitmap.Height; $y+=$dy) {
                    for ($x=0; $x -lt $bitmap.Width; $x+=$dx) { [void]$colours.Add($bitmap.GetPixel($x,$y).ToArgb()) }
                }
                if ($colours.Count -lt 12) { throw "Capture appears blank or unrendered: $relative" }
                $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
                [void]$hashes.Add($hash)
                $qualification.images += [ordered]@{path=$relative;scenario=$capture.scenario;width=$bitmap.Width;height=$bitmap.Height;dpi=$capture.dpi;sha256=$hash;sampledColours=$colours.Count}
            } finally { $bitmap.Dispose() }
        }
        $requiredNames = @()
        foreach ($family in 1..3) { foreach ($layout in 1..3) { $requiredNames += "menu-$family-layout-$layout-96dpi.png" } }
        $requiredNames += @('foundry-win7-144dpi.png', 'foundry-win7-192dpi.png', 'workshop-olive.png', 'foundry-patina.png', 'slate-dusk.png', 'native-menu-settings.png', 'native-skin-options.png', 'native-workspace-presets.png', 'native-explorer-settings.png', 'native-search-resource.png')
        $requiredNames += @('foundry-win7-120dpi.png', 'foundry-win7-168dpi.png', 'workshop-oxblood.png', 'foundry-graphite.png', 'slate-stone.png', 'slate-large-type-roomy.png', 'native-long-unicode-submenu.png', 'native-disabled-empty-submenu.png', 'native-evaluator-workbench.png')
        $missing = @($requiredNames | Where-Object { !$seen.Contains($_) })
        if ($missing.Count) { throw ('Required native captures are missing: ' + ($missing -join ', ')) }
        if ($hashes.Count -lt 3) { throw 'The capture matrix did not produce distinct rendered images.' }
    }
    Invoke-QualificationGate -Name 'search' -Body {
        # Exercise a focused old result followed by immediate replacement + Enter in
        # the actual menu. The native fixture must prove the old Alpha action never ran.
        $searchPath = Join-Path $output 'search-regression.json'
        $searchExit = Invoke-Evaluator -Arguments ('--search-regression "' + $searchPath + '"') -TimeoutMs 360000
        $search = Get-Content -LiteralPath $searchPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $search -Name 'search-regression.json'
        $qualification.searchScenarios = @($search.scenarios).Count
        if ($searchExit -ne 0) { throw "Native search handoff regression failed (exit $searchExit)." }
        if ($search.schemaVersion -ne 1 -or $search.expectedScenarios -ne 6 -or @($search.scenarios).Count -ne 6 -or @($search.failures).Count -or !$search.fixtureValuesRestored) { throw 'Native search regression report is incomplete, failed or did not restore fixture settings.' }
        foreach ($scenario in $search.scenarios) {
            if (!$scenario.passed -or !$scenario.priorResultFocused -or !$scenario.currentBetaActivated -or $scenario.staleAlphaActivated -or $scenario.replacementToEnterMilliseconds -lt 0 -or $scenario.replacementToEnterMilliseconds -ge 1000) {
                throw 'Native search regression did not prove current-query activation for every immediate Enter case.'
            }
        }
    }
    Invoke-QualificationGate -Name 'presets' -Body {
        # Real settings controls must retain values through Stage, Cancel/No, OK and reopening.
        $presetPath = Join-Path $output 'preset-regression.json'
        $presetExit = Invoke-Evaluator -Arguments ('--preset-regression "' + $presetPath + '"') -TimeoutMs 600000
        $presets = Get-Content -LiteralPath $presetPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $presets -Name 'preset-regression.json'
        $qualification.presetScenarios = @($presets.scenarios).Count
        if ($presetExit -ne 0) { throw "Native preset settings regression failed (exit $presetExit)." }
        if ($presets.schemaVersion -ne 1 -or $presets.expectedScenarios -ne 9 -or @($presets.scenarios).Count -ne 9 -or @($presets.failures).Count -or !$presets.fixtureValuesRestored) { throw 'Native preset report is incomplete or failed to restore fixture values.' }
        $presetNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        foreach ($scenario in $presets.scenarios) {
            if (!$presetNames.Add([string]$scenario.scenario) -or !$scenario.passed -or !$scenario.previewUnchanged) { throw 'Native preset preview changed state or repeated a scenario.' }
            if ($scenario.mode -ceq 'policy') {
                if (!$scenario.policyDisabledButton -or !$scenario.policyRejectedAtomically) { throw 'Native policy lock failed to reject the entire preset.' }
            } elseif ($scenario.mode -ceq 'save' -or $scenario.mode -ceq 'cancel') {
                if (!$scenario.nativeStageApplied -or !$scenario.stageNotPersisted -or !$scenario.retainedModesPreserved -or !$scenario.reopenedValuesMatch -or !$scenario.unrelatedValuesPreserved) { throw 'Native preset staging or preserved-field contract failed.' }
                if ($scenario.mode -ceq 'cancel' -and !$scenario.cancelPromptObserved) { throw 'Native Cancel/No path was not observed.' }
                if ($scenario.mode -ceq 'save' -and !$scenario.ownedValuesPersisted) { throw 'Native OK/save path did not persist the staged fields.' }
            } else { throw 'Unknown native preset regression mode.' }
        }
        foreach ($index in 1..4) {
            foreach ($mode in @('save','cancel')) {
                if (!$presetNames.Contains("preset-$index-$mode-reopen")) { throw 'Native preset coverage is incomplete.' }
            }
        }
        if (!$presetNames.Contains('policy-lock-rejects-all')) { throw 'Native preset policy case is missing.' }
    }
    Invoke-QualificationGate -Name 'explorer' -Body {
        $explorerPath = Join-Path $output 'explorer-regression.json'
        $explorerExit = Invoke-Evaluator -Arguments ('--explorer-regression "' + $explorerPath + '"') -TimeoutMs 420000
        $explorer = Get-Content -LiteralPath $explorerPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $explorer -Name 'explorer-regression.json'
        $qualification.explorerScenarios = @($explorer.scenarios).Count
        if ($explorerExit -ne 0) { throw "Native Explorer backup/recovery regression failed (exit $explorerExit)." }
        if ($explorer.schemaVersion -ne 1 -or $explorer.expectedScenarios -ne 6 -or @($explorer.scenarios).Count -ne 6 -or @($explorer.failures).Count -or !$explorer.fixtureValuesRestored) { throw 'Native Explorer recovery report is incomplete or failed to restore fixture settings.' }
        $explorerNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        foreach ($scenario in $explorer.scenarios) {
            if (!$explorerNames.Add([string]$scenario.name) -or !$scenario.passed -or !$scenario.nativeDialogObserved -or $scenario.processExitCode -ne 0) { throw 'Native Explorer initialization or child recovery failed.' }
            $child = $scenario.child
            Assert-ReportSource -Report $child -Name ('Explorer child ' + $scenario.name)
            if ($child.schemaVersion -ne 1 -or $child.case -cne $scenario.name -or !$child.passed -or !$child.nativeModalInitialized -or $child.assertions -lt 7 -or !$child.portableExportScope -or !$child.sharedRegistryPreserved -or !$child.unrelatedMenuPreserved -or !$child.policyRegistryPreserved) { throw 'Native Explorer XML scope or preserved-value contract failed.' }
            switch -CaseSensitive ($scenario.name) {
                'backup-equivalence' { if (!$child.equivalent) { throw 'Native Explorer backup did not restore exported values.' } }
                'wrong-component' { if (!$child.rejected -or !$child.equivalent) { throw 'Wrong-component Explorer import did not reject without state changes.' } }
                'malformed-xml' { if (!$child.rejected -or !$child.equivalent) { throw 'Malformed Explorer XML did not reject without state changes.' } }
                'omitted-defaults' { if (!$child.defaultsRestored) { throw 'Native Explorer omitted fields did not return to defaults.' } }
                'shared-policy' { if (!$child.policyChecked) { throw 'Native Explorer import did not preserve a policy-locked user value.' } }
                'legacy-version-radio' { if (!$child.legacyEncodingVerified) { throw 'Native Explorer historical-version/radio encoding changed meaning.' } }
                default { throw 'Unknown Explorer recovery scenario.' }
            }
        }
        foreach ($name in @('backup-equivalence','wrong-component','malformed-xml','omitted-defaults','shared-policy','legacy-version-radio')) {
            if (!$explorerNames.Contains($name)) { throw 'Native Explorer recovery coverage is incomplete.' }
        }
    }
    Invoke-QualificationGate -Name 'accessibility' -Body {
        $accessibilityPath = Join-Path $output 'accessibility-regression.json'
        $accessibilityExit = Invoke-Evaluator -Arguments ('--accessibility-regression "' + $accessibilityPath + '"') -TimeoutMs 360000
        $accessibility = Get-Content -LiteralPath $accessibilityPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $accessibility -Name 'accessibility-regression.json'
        $qualification.accessibilityScenarios = @($accessibility.scenarios).Count
        if ($accessibilityExit -ne 0) { throw "Native accessibility lifecycle regression failed (exit $accessibilityExit)." }
        if ($accessibility.schemaVersion -ne 1 -or $accessibility.expectedScenarios -ne 6 -or @($accessibility.scenarios).Count -ne 6 -or @($accessibility.failures).Count -or !$accessibility.fixtureValuesRestored) { throw 'Native accessibility report is incomplete or failed to restore fixture settings.' }
        $accessibilityNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        foreach ($scenario in $accessibility.scenarios) {
            if (!$accessibilityNames.Add([string]$scenario.scenario) -or !$scenario.passed -or !$scenario.liveParentsRetained -or !$scenario.childRetiredCleanly) { throw 'Native accessibility lost a live parent, repeated a case, or did not retire its child cleanly.' }
            if ($scenario.programsStyle -ne 0 -or $scenario.programsChildren -le 0 -or $scenario.leafChildren -le 0 -or $scenario.reopenedLeafChildren -le 0) { throw 'Native accessibility did not observe the configured nested cascade and reopened leaf.' }
            if ($scenario.closedLeafHresult -ne 2147549448 -or $scenario.retiredLeafAfterReopenHresult -ne 2147549448) { throw 'A retired native accessible proxy did not remain RPC_E_DISCONNECTED.' }
            if ($scenario.scenario -cmatch '^layout-([1-3])-(direct-msaa-default|posted-forward)$') {
                if ($scenario.menuStyle -ne ([int]$Matches[1] - 1)) { throw 'Native accessibility scenario used the wrong menu layout.' }
            } else { throw 'Unknown native accessibility scenario.' }
        }
        foreach ($layout in 1..3) {
            foreach ($route in @('direct-msaa-default','posted-forward')) {
                if (!$accessibilityNames.Contains("layout-$layout-$route")) { throw 'Native accessibility direct-action/keyboard coverage is incomplete.' }
            }
        }
    }
    Invoke-QualificationGate -Name 'workbench' -Body {
        $workbenchPath = Join-Path $output 'workbench-regression.json'
        $workbenchExit = Invoke-Evaluator -Arguments ('--workbench-regression "' + $workbenchPath + '"') -TimeoutMs 240000
        $workbench = Get-Content -LiteralPath $workbenchPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $workbench -Name 'workbench-regression.json'
        $qualification.workbenchScenarios = @($workbench.scenarios).Count
        if ($workbenchExit -ne 0) { throw "Native workbench resize/Tab regression failed (exit $workbenchExit)." }
        if ($workbench.schemaVersion -ne 1 -or $workbench.expectedScenarios -ne 4 -or @($workbench.scenarios).Count -ne 4 -or $workbench.expectedCaptures -ne 8 -or $workbench.captureCount -ne 8 -or @($workbench.failures).Count -or !$workbench.fixtureValuesRestored) { throw 'Native workbench report is incomplete or failed to restore fixture settings.' }
        Add-Type -AssemblyName System.Drawing
        $workbenchNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        $workbenchPaths = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        $columns = @{'three-columns'=3;'three-columns-short'=3;'two-columns'=2;'one-column'=1}
        foreach ($scenario in $workbench.scenarios) {
            $name = [string]$scenario.scenario
            if ($name -cnotin @($columns.Keys) -or !$workbenchNames.Add($name) -or !$scenario.passed -or !$scenario.childRetiredCleanly -or !$scenario.initialWindowFitsWorkArea -or !$scenario.resizedWindowFitsWorkArea -or !$scenario.nativeResizable) { throw 'Native workbench did not fit, expose resize controls or retire cleanly.' }
            if ($scenario.columns -ne $columns[$name] -or $scenario.expectedColumns -ne $columns[$name] -or $scenario.controls -ne 23 -or !$scenario.horizontalBoundsPassed -or !$scenario.interactiveNonoverlap -or $scenario.tabFocusChecks -ne 14 -or $scenario.tabTransitions -ne 13 -or !$scenario.allTabFocusVisible -or !$scenario.focusWrappedVisible -or $scenario.windowsDpi -le 0) { throw 'Native workbench reflow or complete Tab-focus geometry failed.' }
            $requiresScroll = $name -cne 'three-columns'
            if ($scenario.scrollRequired -ne $requiresScroll -or $scenario.maximumScrollPixels -lt 0 -or ($requiresScroll -and $scenario.maximumScrollPixels -le 0) -or @($scenario.captures).Count -ne 2) { throw 'Native workbench did not scroll through its short viewport or capture both focus positions.' }
            foreach ($capture in $scenario.captures) {
                $relative = [string]$capture.path
                if ($relative -cnotin @("workbench-$name-top.png","workbench-$name-last-focus.png") -or !$workbenchPaths.Add($relative) -or $capture.kind -cne 'native-window') { throw 'Unsafe, duplicate or unexpected native workbench capture.' }
                $file = Join-Path $output $relative
                $bitmap = [Drawing.Bitmap]::FromFile($file)
                try {
                    if ($bitmap.Width -ne $capture.width -or $bitmap.Height -ne $capture.height -or $bitmap.Width -lt 160 -or $bitmap.Height -lt 120 -or $bitmap.Width -gt 8192 -or $bitmap.Height -gt 8192) { throw "Native workbench capture dimensions disagree: $relative" }
                    $colours = New-Object 'System.Collections.Generic.HashSet[int]'
                    $dx = [Math]::Max(1, [int]($bitmap.Width / 64))
                    $dy = [Math]::Max(1, [int]($bitmap.Height / 64))
                    for ($y=0; $y -lt $bitmap.Height; $y+=$dy) {
                        for ($x=0; $x -lt $bitmap.Width; $x+=$dx) { [void]$colours.Add($bitmap.GetPixel($x,$y).ToArgb()) }
                    }
                    if ($colours.Count -lt 12) { throw "Native workbench capture appears blank: $relative" }
                    $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
                    $qualification.workbenchImages += [ordered]@{path=$relative;scenario=$name;width=$bitmap.Width;height=$bitmap.Height;windowsDpi=$scenario.windowsDpi;sha256=$hash;sampledColours=$colours.Count}
                } finally { $bitmap.Dispose() }
            }
        }
        if ($workbenchNames.Count -ne 4 -or $workbenchPaths.Count -ne 8) { throw 'Native workbench viewport coverage is incomplete.' }
    }
    Invoke-QualificationGate -Name 'split' -Body {
        $splitPath = Join-Path $output 'split-regression.json'
        $splitExit = Invoke-Evaluator -Arguments ('--split-regression "' + $splitPath + '"') -TimeoutMs 240000
        $split = Get-Content -LiteralPath $splitPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $split -Name 'split-regression.json'
        $qualification.splitScenarios = @($split.scenarios).Count
        if ($splitExit -ne 0) { throw "Native split interaction regression failed (exit $splitExit)." }
        if ($split.schemaVersion -ne 1 -or $split.expectedScenarios -ne 4 -or @($split.scenarios).Count -ne 4 -or $split.expectedCaptures -ne 16 -or @($split.captures).Count -ne 16 -or @($split.failures).Count -or !$split.fixtureValuesRestored -or !$split.fixtureFilesRemoved -or !$split.pointerRestored) { throw 'Native split report is incomplete or failed exact fixture/pointer cleanup.' }
        # Both native command routes require separate, exclusive observations.
        # Ordinary Enter closes the popup while its marked, owned host stays alive.
        if ($split.plainEnterQualified -ne $true) { throw 'Split report did not qualify ordinary Enter independently of keep-open activation.' }
        $expected = @{
            'split-workshop-classic1-gradient'=@('Extreme Workshop',0,'gradient')
            'split-foundry-classic2-gradient'=@('Extreme Foundry',1,'gradient')
            'split-slate-win7-flat'=@('Extreme Slate',2,'flat')
            'split-workshop-win7-system'=@('Extreme Workshop',2,'system-colours')
        }
        $splitNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        $splitPaths = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        $splitStates = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        foreach ($scenario in $split.scenarios) {
            $name = [string]$scenario.scenario
            if ($name -cnotin @($expected.Keys) -or !$splitNames.Add($name)) { throw 'Native split scenario identity is duplicated or unexpected.' }
            $identity = $expected[$name]
            if ($scenario.theme -cne $identity[0] -or $scenario.style -ne $identity[1] -or $scenario.mode -cne $identity[2] -or $scenario.dpi -ne 96) { throw 'Native split theme/layout/mode coverage changed.' }
            foreach ($field in @('normalObserved','labelFocused','arrowFocused','cascadeOpened','cascadeClosed','contextOpened','contextDismissed','keepOpenCommandObserved','menuRetainedForCommand','keepOpenSentinelRemoved','ordinaryCommandObserved','popupClosedForCommand','hostRetainedAfterCommand','noSentinelsDuringNavigation','nativeChildClosed','passed')) {
                if ($scenario.$field -ne $true) { throw "Native split interaction failed $field in $name." }
            }
            if ($scenario.unrelatedAlphaActivated -ne $false -or [string]$scenario.adverseCapture) { throw 'Native split command ownership or adverse-state check failed.' }
            $pixels = $scenario.screenColorrefs
            if (@($pixels.normal).Count -ne 2 -or @($pixels.label).Count -ne 2 -or @($pixels.arrow).Count -ne 2 -or $pixels.normal[0] -eq $pixels.label[0] -or $pixels.normal[1] -ne $pixels.label[1] -or $pixels.normal[0] -ne $pixels.arrow[0] -or $pixels.normal[1] -eq $pixels.arrow[1]) { throw 'Native split pixels do not prove independently selected halves.' }
            $rectangle = @($scenario.comparisonRect)
            if ($rectangle.Count -ne 4 -or $rectangle[2] -le $rectangle[0] -or $rectangle[3] -le $rectangle[1]) { throw 'Native split comparison rectangle is invalid.' }
        }
        Add-Type -AssemblyName System.Drawing
        foreach ($capture in $split.captures) {
            $name = [string]$capture.scenario
            $state = [string]$capture.state
            $relative = [string]$capture.path
            if (!$splitNames.Contains($name) -or $state -cnotin @('normal','label','arrow','cascade') -or !$splitStates.Add("$name/$state") -or $relative -cne "$name-$state.png" -or !$splitPaths.Add($relative)) { throw 'Native split capture identity or coverage is invalid.' }
            $windowCount = if ($state -ceq 'cascade') { 2 } else { 1 }
            if ($capture.kind -cne 'native-window' -or $capture.method -cne 'screen BitBlt of visible process-owned native window(s)' -or $capture.windowCount -ne $windowCount -or $capture.captureBackdropColor -cne '#303030' -or $capture.captureBackdrop -cne 'temporary opaque evaluator-owned Win32 window behind targets; screen BitBlt, no image compositing' -or !$capture.positionedForCapture -or !$capture.backdropTargetGeometryUnchanged -or !$capture.backdropForegroundUnchanged -or !$capture.backdropDestroyed) { throw 'Native split capture ownership/geometry contract failed.' }
            $file = Join-Path $output $relative
            $bitmap = [Drawing.Bitmap]::FromFile($file)
            try {
                if ($bitmap.Width -ne $capture.width -or $bitmap.Height -ne $capture.height -or $bitmap.Width -lt 160 -or $bitmap.Height -lt 120 -or $bitmap.Width -gt 8192 -or $bitmap.Height -gt 8192) { throw "Native split capture dimensions disagree: $relative" }
                $colours = New-Object 'System.Collections.Generic.HashSet[int]'
                $dx = [Math]::Max(1, [int]($bitmap.Width / 64))
                $dy = [Math]::Max(1, [int]($bitmap.Height / 64))
                for ($y=0; $y -lt $bitmap.Height; $y+=$dy) {
                    for ($x=0; $x -lt $bitmap.Width; $x+=$dx) { [void]$colours.Add($bitmap.GetPixel($x,$y).ToArgb()) }
                }
                if ($colours.Count -lt 12) { throw "Native split capture appears blank: $relative" }
                $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
                $qualification.splitImages += [ordered]@{path=$relative;scenario=$name;state=$state;width=$bitmap.Width;height=$bitmap.Height;sha256=$hash;sampledColours=$colours.Count}
            } finally { $bitmap.Dispose() }
        }
        if ($splitNames.Count -ne 4 -or $splitStates.Count -ne 16 -or $splitPaths.Count -ne 16) { throw 'Native split image coverage is incomplete.' }
    }
    Invoke-QualificationGate -Name 'commands' -Body {
        $commandPath = Join-Path $output 'command-handle-regression.json'
        $commandExit = Invoke-Evaluator -Arguments ('--command-handle-regression "' + $commandPath + '"') -TimeoutMs 240000
        $commands = Get-Content -LiteralPath $commandPath -Raw | ConvertFrom-Json
        Assert-ReportSource -Report $commands -Name 'command-handle-regression.json'
        $qualification.commandCount = $commands.commandsCompleted
        if ($commandExit -ne 0) { throw "Native command-handle regression failed (exit $commandExit)." }
        if ($commands.schemaVersion -ne 1 -or $commands.expectedWarmups -ne 4 -or $commands.warmupsCompleted -ne 4 -or $commands.expectedCommands -ne 48 -or $commands.commandsCompleted -ne 48 -or $commands.expectedRounds -ne 3 -or $commands.roundsCompleted -ne 3 -or @($commands.rounds).Count -ne 3 -or @($commands.observations).Count -ne 52 -or @($commands.failures).Count) { throw 'Native command-handle evidence is incomplete.' }
        foreach ($field in @('commandContractPassed','contractPassed','nativeChildClosed','fixtureValuesRestored','fixtureFilesRemoved','pointerRestored')) {
            if ($commands.$field -ne $true) { throw "Native command-handle regression failed $field." }
        }
        if ($commands.unrelatedAlphaActivated -ne $false -or $commands.plainEnterQualified -ne $false -or $commands.menuFadeSpeedFixture -ne 0 -or $commands.allowedNetGrowth -ne 4 -or $commands.repeatedGrowth -ne $false -or $commands.processId -le 0) { throw 'Native command-handle ownership or measurement scope changed.' }
        if ($commands.initialHandles -lt 0 -or $commands.postWarmupHandles -lt 0 -or $commands.afterHandles -lt 0 -or $commands.netGrowth -ne ($commands.afterHandles-$commands.postWarmupHandles) -or $commands.netGrowth -gt 4) { throw 'Native repeated commands retain excessive process handles after warmup.' }
        $roundIds = New-Object 'System.Collections.Generic.HashSet[int]'
        $previous = $commands.postWarmupHandles
        $deltaSum = 0
        foreach ($round in $commands.rounds) {
            if ($round.round -notin @(1,2,3) -or !$roundIds.Add([int]$round.round) -or $round.round -ne ($roundIds.Count) -or $round.commands -ne 16 -or $round.before -ne $previous -or $round.after -lt 0 -or $round.delta -ne ($round.after-$round.before)) { throw 'Native command-handle round accounting is inconsistent.' }
            $previous = $round.after
            $deltaSum += $round.delta
        }
        if ($previous -ne $commands.afterHandles -or $deltaSum -ne $commands.netGrowth) { throw 'Native command-handle totals disagree with measured rounds.' }
        $observationIds = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
        foreach ($row in $commands.observations) {
            if ($row.exactSentinel -ne $true -or $row.menuRetained -ne $true -or $row.handles -lt 0) { throw 'Native repeated command did not activate its exclusive sentinel in the persistent menu.' }
            if ($row.phase -ceq 'warmup') {
                if ($row.index -notin @(1,2,3,4) -or !$observationIds.Add("warmup/$($row.index)")) { throw 'Native command warmup coverage is invalid.' }
                if ($row.index -eq 4 -and $row.handles -ne $commands.postWarmupHandles) { throw 'Native post-warmup handle count disagrees.' }
            } elseif ($row.phase -ceq 'measured') {
                if ($row.round -notin @(1,2,3) -or $row.index -notin @(1..16) -or !$observationIds.Add("measured/$($row.round)/$($row.index)")) { throw 'Native measured command coverage is invalid.' }
                if ($row.index -eq 16) {
                    $round = @($commands.rounds | Where-Object { $_.round -eq $row.round })
                    if ($round.Count -ne 1 -or $row.handles -ne $round[0].after) { throw 'Native final observation and round handle count disagree.' }
                }
            } else { throw 'Unknown native command observation phase.' }
        }
        if ($observationIds.Count -ne 52) { throw 'Native command observation coverage is incomplete.' }
    }
    & (Join-Path $package 'Verify-Package.ps1') -PackageRoot $package -ExpectedSource $manifest.source.commit | Out-Null
    $os = Get-CimInstance Win32_OperatingSystem
    [ordered]@{
        schemaVersion=1
        sourceCommit=$manifest.source.commit
        environment=[ordered]@{os=$os.Caption;version=$os.Version;build=$os.BuildNumber;githubHosted=$ciHost;windowsSandbox=$sandboxHost}
        qualification='actual native UI captures and automated checks; physical shell/owner acceptance pending'
        negativeHostGuardChecked=($ciHost -and !$sandboxHost)
        markedDllGuardChecked=$true
        nativeSkinProbePassed=$qualification.gates.skins
        nativeSkinLifetimePassed=$qualification.gates.skins
        nativeSkinCacheTransitionsPassed=$qualification.gates.skins
        nativeInvalidMaskRecoveryPassed=$qualification.gates.skins
        nativeSplitAtlasStatesPassed=$qualification.gates.skins
        nativeUpstreamSkinCompatibilityPassed=$qualification.gates.skins
        nativeCaptureMatrixPassed=$qualification.gates.captures
        nativeExplorerRecoveryPassed=$qualification.gates.explorer
        nativeExplorerScenarios=$qualification.explorerScenarios
        nativeAccessibilityRegressionPassed=$qualification.gates.accessibility
        nativeAccessibilityScenarios=$qualification.accessibilityScenarios
        nativeWorkbenchRegressionPassed=$qualification.gates.workbench
        nativeWorkbenchScenarios=$qualification.workbenchScenarios
        workbenchImages=$qualification.workbenchImages
        nativeSplitInteractionPassed=$qualification.gates.split
        nativeSplitInteractionScenarios=$qualification.splitScenarios
        splitImages=$qualification.splitImages
        nativeCommandHandleRegressionPassed=$qualification.gates.commands
        nativeCommandHandleCommands=$qualification.commandCount
        nativePresetRegressionPassed=$qualification.gates.presets
        nativePresetScenarios=$qualification.presetScenarios
        nativeSearchRegressionPassed=$qualification.gates.search
        nativeSearchScenarios=$qualification.searchScenarios
        gates=$qualification.gates
        failures=@($qualification.failures.ToArray())
        images=$qualification.images
    } | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $output 'capture-checks.json') -Encoding utf8
    if ($qualification.failures.Count) { throw "$($qualification.failures.Count) native qualification gate(s) failed; inspect capture-checks.json and the retained reports." }
    Write-Host "Validated $($qualification.images.Count) menu/settings, $($qualification.workbenchImages.Count) workbench and $($qualification.splitImages.Count) split-state native captures for $($manifest.source.commit)."
} finally {
    # Retain machine-readable adverse reports in logs as well as the artifact.
    foreach ($name in @('guard-probe.json', 'dll-guard-probe.json', 'skin-probe.json', 'capture-report.json', 'search-regression.json', 'preset-regression.json', 'explorer-regression.json', 'accessibility-regression.json', 'workbench-regression.json', 'split-regression.json', 'command-handle-regression.json', 'capture-checks.json')) {
        $file = Join-Path $output $name
        if ((Test-Path -LiteralPath $file) -and (Get-Item -LiteralPath $file).Length -lt 1048576) {
            try {
                $json = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json | ConvertTo-Json -Depth 32 -Compress
                Write-Host ('EXTREME_REPORT_JSON:' + $name + ':' + $json)
            } catch { Write-Warning "Could not parse retained native report $name; inspect the artifact." }
        }
    }
    # Three fixture-only native windows can also be reviewed through the CI log if
    # an executor is disconnected. The normal image artifact remains the primary record.
    foreach ($name in @('menu-1-layout-2-96dpi.png', 'menu-2-layout-3-96dpi.png', 'menu-3-layout-3-96dpi.png')) {
        $file = Join-Path $output $name
        if (Test-Path -LiteralPath $file) {
            $bytes = [IO.File]::ReadAllBytes($file)
            if ($bytes.Length -ge 8 -and $bytes.Length -lt 1048576 -and [BitConverter]::ToString($bytes,0,8) -eq '89-50-4E-47-0D-0A-1A-0A') {
                Write-Host ('EXTREME_CAPTURE_BASE64:' + $name + ':' + [Convert]::ToBase64String($bytes))
            }
        }
    }
    Stop-EvaluatorProcesses
}
