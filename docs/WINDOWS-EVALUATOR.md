# Open-Shell Extreme: isolated Windows evaluator

The evaluator runs the fork's actual native Start menu, settings panels and skin loader in a disposable environment. It is an experimental review package. The owner's active Start menu, taskbar, Explorer registration and production settings are outside its scope.

## Start the supplied package

Use the **Open-Shell-Extreme-Evaluator-x64** artifact linked by the mission PR. Extract the inner ZIP to a local writable folder. Its full source commit, tree, build toolchain and file hashes are recorded in package-manifest.json and build-receipt.json.

Prerequisites are Windows 11 x64 with Windows Sandbox already enabled, virtualization available, and enough free memory for a 4 GB sandbox. The evaluator uses the static C++ runtime. The launcher uses Windows PowerShell, which ships with Windows. It does not require a separately installed .NET Desktop Runtime.

Run **Evaluate.cmd**. The launcher verifies the package, writes a .wsb configuration and a new Evidence folder, then opens Windows Sandbox. It does not enable Windows features or install, register or launch a shell replacement on the host. Its PowerShell execution-policy setting applies to that launcher process; it does not change a persisted policy.

The sandbox receives a read-only view of the package and one read-write Evidence folder for this task's screenshots and reports. Its XML settings follow [Microsoft's Windows Sandbox configuration reference](https://learn.microsoft.com/en-us/windows/security/application-security/application-isolation/windows-sandbox/windows-sandbox-configure-using-wsb-file). Networking, clipboard redirection, printers, microphone, camera and virtual GPU access are disabled in the generated configuration. The sandbox copies only manifest-listed files to its own working directory before starting the native workbench.

Close Windows Sandbox when finished. Its menu settings, fixture files and shell processes are discarded. Captures and reports remain in the package's Evidence directory. Delete the extracted package and Evidence directory if they are no longer wanted; no host uninstall operation is needed.

If Windows Sandbox is unavailable, the launcher stops with an explanation. It never enables the Windows feature or substitutes the daily desktop. A general VM is useful for the later physical-shell protocol, but the automatic-launch guard recognizes only the supplied Sandbox route and an ephemeral GitHub-hosted runner. No general "allow unsafe host" switch is supplied.

## What the evaluator exercises

The native workbench drives the existing Open-Shell binaries. Theme choices are compiled .skin and .skin7 resource DLLs consumed by the upstream skin engine. Native search/menu behavior and native settings controls are exercised by the same DLL that the fork builds for shell use.

The workbench does not install a Start button or replace the Windows shell. Its menu uses the upstream no-hook route inside the disposable environment. That route can still write settings and affect process/session behavior, so it is not advertised as a safe host-side portable Start menu.

The evaluator package contains a file named **EVALUATOR-ONLY** beside its executables and DLLs. Keep the package intact. The native guard refuses ordinary-host startup before settings initialization when this marker is present. This guard prevents accidental launches; environment variables and account names are not cryptographic VM attestation. Windows Sandbox provides the actual isolation boundary.

Opening a file or command through a menu inside Sandbox acts on the sandbox, not on the host's installed applications. The seeded program catalogue is a deterministic fixture for layout, navigation and search review; it is not a scan of the owner's applications.

## Use the native workbench

| Goal | Native controls and result |
|---|---|
| Fit a small or highly scaled desktop | Resize or maximize the workbench. Native controls reflow into three, two or one columns; a vertical scrollbar and keyboard focus reveal controls in short windows. |
| Compare an authored composition | Choose Theme family, Colourway and Menu layout, then use Apply selection and open menu. Changing family selects its authored spacing and point size; either remains editable. |
| Customize the menu further | Open All menu settings. The existing skin, menu-item, navigation, search and behavior controls remain available. |
| Try a workspace | In native settings, select Workspace presets, inspect Current/Proposed, then Stage preset. OK saves; Cancel followed by No in the save prompt discards the staged changes. The supplied MENU-WORKSPACES.md explains the four compositions. |
| Review a saved customization | Use Reopen current menu. It uses the current saved settings without reapplying the workbench's family/layout selection. |
| Inspect Explorer options | Open Explorer settings. These are the existing native controls; the evaluator does not attach the extension to the host's Explorer. |
| Retain visual evidence | Use Capture comparison set and leave the disposable desktop visible. On completion, the report records whether prior settings values were restored. Captures use the actual native windows and retain failures. |
| Inspect compiled theme resources | Use Validate compiled skins. The evidence report identifies the exact source and native loader outcomes. |

A marked menu session remains owned by the workbench after Escape or a command closes its popup. Use Reopen current menu to open a fresh menu, choose another component action, or close the workbench when finished. The evaluator closes its exact previous child before starting another component; popup closure alone does not abandon a command being launched. Finish settings dialogs with OK or Cancel before moving to another component.

Closing Sandbox is the rollback for the entire evaluation. Settings restoration reported by a completed fixture is an additional convenience within that session; it is not a promise to recover interrupted or forcibly terminated tests. A failed or incomplete report remains a failed evaluation.

## Evidence and what it proves

| Evidence | Meaning | Remaining limitation |
|---|---|---|
| Native MSBuild success | The specified C++/ATL sources and resource DLLs compile under the recorded VS/MSVC/SDK versions. | Compilation does not prove menu behavior or shell recovery. |
| Native search/preset contracts | The extracted production algorithms and Windows NLS behavior pass their named fixtures. | They do not replace interactive keyboard, accessibility or real-catalogue checks. |
| Package contract fixtures | Source mismatch, content mutation, traversal paths, duplicate paths, missing guard and updater inclusion are rejected. | Hash manifests detect drift; this personal package is unsigned. |
| Direct module refusal | The actual marked menu, Explorer and StartMenuHelper DLLs reject loading in an unauthorized PowerShell process with error 1114; the inspected settings registry trees remain unchanged. | An accidental-launch check in disposable CI, not a tamper-proof security boundary. |
| Native skin probe | The real skin loader checks generated resources, reused-object cache transitions, repeated successful/failed load cleanup, and all split-control bitmap states across seven authored DPIs. It also checks 758 retained upstream/default resource loads and comparisons across their supported layouts at three requested DPIs. | Bounded native resource tests do not establish physical shell lifetime or visual composition. |
| Native interaction regressions | Six replacement-query/Enter cases and nine workspace staging, cancellation, save, reopen and policy-lock cases drive actual native controls. | Posted Win32 input and MSAA selection do not establish physical keyboard or screen-reader acceptance. |
| Native accessibility lifecycle | Six direct-action/keyboard cases exercise cascading creation, synchronous sibling replacement, retained live parents and permanent disconnection of retired interfaces. | MSAA automation is not a Narrator/NVDA or physical input acceptance result. |
| Native Explorer XML recovery | Six synthetic cases exercise the actual component backup/import functions after native modal initialization, including malformed/wrong-component rejection and shared/policy preservation. | This is component serialization evidence; installer, historical profile and Explorer attachment migration remain physical gates. |
| Native workbench layout | Four real viewports check reflow, work-area bounds, control overlap, all 13 Tab transitions and visible focus, with eight native captures. | Resizing at the runner's actual DPI does not establish physical monitor-DPI transitions. |
| Native split controls | Four cases capture normal, label-selected, arrow-selected and open-cascade states, verify independent pixel changes, real Escape focus and separate exclusive Shift+Enter and ordinary-Enter activations. | These are marked evaluator sessions; installed-shell command behavior and physical input remain separate gates. |
| Native command handles | One persistent actual menu runs four warmups and 48 measured exclusive commands; three rounds check bounded process-handle growth and complete cleanup. | The fixture disables menu fading and uses Shift+Enter; this does not qualify every shell cache, allocation failure or external command route. |
| Native UI captures | The supplied windows rendered; the source, dimensions, DPI, hashes and environment are recorded. | Hosted CI runs Windows Server, not the owner's Windows 11 desktop. |
| Physical shell protocol | Only an explicit completed record establishes installation, logon, exit, crash and uninstall behavior. | This remains pending until the snapshot-VM and owner gates pass. |

Capture-Evaluator.ps1 rejects a failed native exit, a mismatched source receipt, an incomplete matrix, missing images and plainly blank renderings. It runs the skin, capture, search, workspace, Explorer recovery, accessibility, workbench-layout, split-interaction and command-handle suites independently so one failed suite does not hide results from the others. Every suite must pass for the final check to pass. It checks PNG/BMP dimensions and hashes instead of treating a screenshot filename as proof. A final visual review still has to judge alignment, readability, color and clipping.

The complete automated qualification retains 28 menu/settings images, eight resized-workbench images and 16 split-control images when all image gates pass. The workbench's Capture comparison set button runs the original 28-image matrix; the complete qualification script runs the independent suites as well.

CI captures are actual GDI-rendered application windows, not browser mockups. A menu's forced/requested DPI in a capture is a layout test. It is not evidence of a real monitor DPI change, cross-monitor motion or hotplug behavior. Record those separately using PHYSICAL-SHELL-QUALIFICATION.md.

### Custom-command lifetime boundary

The original no-hook host could retire after popup closure while its detached command worker was still launching. Its four-case ordinary-Enter reports remain FAIL in the engineering evidence. A paired native witness qualifies a narrow correction: only a validated, marked no-hook evaluator session retains its existing hidden host and message loop until the owning evaluator explicitly closes it. That host rejects taskbar rehook, hook-timer, shell-forwarding and clear messages. Unmarked host behavior, command construction, worker scheduling and launch flags remain unchanged.

The cumulative split gate requires both actions independently. Shift+Enter must produce the exclusive source-bound Beta sentinel and retain the menu. The fixture verifies and removes that observation before ordinary Enter; a fresh Beta must appear, no Alpha may appear, the popup must close, and the same exact-PID hidden host must remain for graceful owner cleanup. Only all four successful cases with complete restoration can set `plainEnterQualified:true`. The separate command-handle regression deliberately retains `plainEnterQualified:false` because its measurement uses only Shift+Enter.

The host correction does not wait for arbitrary external programs to finish and does not change installed-session lifetime. Closing the workbench or Sandbox intentionally ends its owned evaluation session. Installed-shell execution, physical input, and unmarked developer-host use remain outside this bounded result. Ordinary shortcut fixtures use their existing separate native activation route.

## Reproduce the build

This section is for the engineer maintaining the fork. The owner receives the already built artifact and is not asked to compile it.

Use a clean checkout of the exact source commit from the manifest on a disposable Windows build machine. Install Visual Studio 2022 Desktop C++ and ATL, the Windows 11 SDK 10.0.22621.0, Git and Node.js. NuGet restore retrieves the existing pinned nlohmann.json 3.11.2 package. No external fonts or image downloads are required to generate the Extreme skins.

The CI workflow is .github/workflows/build.yml. Its actions are pinned to complete commit hashes, its token has read-only repository contents access, and it has no signing, release or deployment job. The retained AppVeyor configuration also has deployment disabled. Source builds do not use a moving release tag for their identity.

From the checkout, an engineer runs:

~~~powershell
$ErrorActionPreference = 'Stop'
./tools/windows/Build-Evaluator.ps1 -SdkVersion '10.0.22621.0'
./tools/windows/Capture-Evaluator.ps1 -PackageRoot './artifacts/evaluator' -OutputRoot './artifacts/ui-captures' -ExpectedSource ((git rev-parse HEAD).Trim())
~~~

For another build or source revision, use a fresh clean worktree or move the previous artifacts directory aside; the scripts refuse to overwrite an existing native checkpoint or evaluator package.

The second command requires the disposable CI or Sandbox environment; it refuses the ordinary build desktop. A local engineer can compile without executing shell windows, then use the produced Sandbox package.

Build-Native.ps1 uses the upstream Setup configuration because ordinary upstream Release/Debug targets can register Explorer and StartMenuHelper COM DLLs after linking. Dependencies are built through the solution to retain upstream configuration mappings. The evaluator itself is a separate Release x64 Win32 executable with no shell-registration step.

The build records the actual Visual Studio, MSVC, MSBuild, SDK, Node.js, Git and hosted runner image versions. To reproduce an existing build, use the MSVC version in the receipt with the -MsvcVersion parameter. The hosted image label can receive servicing updates. The recipe and source are reproducible, but byte-for-byte reproducibility across serviced toolchains, PDB paths and timestamps is not claimed.

Generated files under Src/Skins/Extreme/generated come from the committed theme catalogue and deterministic generator. The build compiles them as architecture-neutral resource DLLs. The final package manifest hashes the actual compiled output, including every supplied skin, script, translation file and document.

## Offline fork policy

The common native build defines OPEN_SHELL_EXTREME_OFFLINE. CheckForNewVersion returns before reading old update settings, creating a worker, writing update timestamps or contacting upstream. The updater HTTP transport is compiled out, and a legacy Update.exe entry point returns without starting its UI. An old saved Update=1 value cannot re-enable these paths.

The evaluator omits Update.exe and all installers. The installer source also disables and hides the updater feature, but that source change is not a completed MSI upgrade/uninstall test. Existing installed copies on another machine are not changed by building or running this evaluator.

Build qualification inspects the actual native PE imports for updater HTTP entry points and requires the produced native binaries to be unsigned. This is an updater transport check. It does not claim that every Windows shell API is incapable of accessing a user-requested network folder. The generated Sandbox configuration disables networking for evaluation.

Explicit upstream help/documentation links remain available as user actions. These are separate from automatic update polling. The fork does not alter Windows Update.

## Settings, recovery and rollback

The evaluator writes settings only inside the disposable environment. The comparison capture and interaction regressions snapshot the values in their exact menu, Explorer or shared settings keys and restore them after their child processes retire. Restoration includes values that were originally absent and is recorded as `fixtureValuesRestored`; empty keys may remain. This protects choices made earlier in the same Sandbox session and is not a backup of the full registry tree. It does not import or export the host's production registry. Layout presets apply through the native settings contract and leave locked/policy-controlled settings protected; an existing production installation is not a migration fixture by accident.

Close the evaluator and the sandbox to roll back an evaluation. Do not copy the package binaries into an installed Open-Shell directory, remove the marker or run installer batch files on the daily machine.

The native Explorer XML regression uses six fresh marked child processes and the existing component import/export functions after the actual settings dialog has initialized. It checks backup/change/restore equivalence, wrong-component and malformed-document rejection, omitted-field defaults, shared/policy protection, and the sourced historical version/radio encoding path.

Explorer XML is a portable component subset. The upstream exporter omits default, locked, shared, nonpersistent and linked fields. A valid import resets omitted ordinary fields to defaults. It is therefore different from the exact-value registry snapshots used to restore the evaluator's disposable fixtures. The synthetic older-version case exercises the existing parser and symbolic radio encoding; Explorer's upstream upgrade hook is empty, so the result does not establish migration of an arbitrary historical installation.

A future installation or migration test requires a disposable Windows 11 VM, a saved snapshot, an exact source-matched installer, backups of that VM's existing settings and a completed recovery record. The linked UX-020 prerequisite remains open until those results exist. The source/evaluator work in this mission does not constitute owner-tested production acceptance.

Source-specific checkpoints and controlled defect witnesses are in [ENGINEERING-EVIDENCE.md](ENGINEERING-EVIDENCE.md). The final source/artifact table remains on the mission PR; a newer source must pass its own complete runtime gates.
