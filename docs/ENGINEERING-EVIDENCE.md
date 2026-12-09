# DESKTOP-INTERFACE-RENAISSANCE-001: engineering evidence

This record separates observed native behavior from source review and the remaining physical Windows shell qualification. The mission works from upstream/fork base `729c3686d093da88ac70095aff18d09f4f1352cf`; the review branch and [draft pull request](https://github.com/techrote/Open-Shell-Menu-Extreme/pull/2) carry the implementation. The parent supervised exactly three actual specialists: visual customization, menu functionality, and native Windows engineering.

## Use the exact candidate

Use the full source commit and tree in the supplied `package-manifest.json`, the actual compiler versions in `build-receipt.json`, and the same source in every runtime report. A passing older run does not qualify a newer commit. The PR's delivery table identifies the final candidate, evaluator ZIP and native evidence archive.

The records below are immutable engineering checkpoints, including failures that explain the changes. They do not imply owner acceptance. Hosted execution here used Microsoft Windows Server 2022 Datacenter, version 10.0.20348, build 20348. Real Windows 11 installation and Explorer attachment have a separate [physical qualification protocol](PHYSICAL-SHELL-QUALIFICATION.md).

## Integrated checkpoint

Source [`920bc128b3e2965b154f2cd562fea8a7835a7949`](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/920bc128b3e2965b154f2cd562fea8a7835a7949), tree `9191a653d765c3e92d1909964f2bcb31d451ab6d`, passed [run 48198403372](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198403372). This checkpoint precedes the subsequently investigated accessibility-context correction.

| Evidence | Observed result | Scope |
|---|---|---|
| Native compilation | Setup x64 menu, helper and Explorer targets; Release x64 workbench; resource skins | VS 17.14.37906.3, MSVC 14.44.35207, MSBuild 17.14.60.43110, SDK 10.0.22621.0; actual Node/Git versions recorded |
| Native Windows search contracts | 40,416 assertions passed | Same tokenizer, NLS flags and ranking semantics; 10,000-item fixture reduced tokenization calls from 20,000 to 2, not an elapsed-time benchmark |
| Preset contracts | 727 assertions passed | Whole-preset preflight, every owned policy position and missing fields; separate native tests cover real settings sessions |
| Theme authoring | 9 tests, 489 generated files | Deterministic assets and 756 geometry combinations across authored scales/options |
| Native skins | 480 positive resource/option contracts; 1,344 further load/reset calls; 54 reused-object transitions; 64 expected malformed-mask rejections | Bounded tests with zero measured repeated/invalid-mask GDI growth; not an unlimited shell-lifetime claim |
| Actual UI | 28 of 28 required captures passed | Three families, three layouts, all colourways, selected forced DPI values, large type, Unicode/empty cascades and native settings |
| Search interaction | 6 of 6 cases passed | A focused old result was replaced and Enter arrived inside the configured debounce interval; only the current fixture action launched |
| Workspace sessions | 9 of 9 cases passed | Four presets each save/reopen and cancel/reopen, plus a native policy-lock case |
| Explorer XML recovery | 6 of 6 cases, 58 semantic assertions passed | Real native modal initialization and existing component import/export functions in fresh marked children |
| Accidental-launch refusal | Workbench exit 2; all three marked DLL loads rejected with error 1114; inspected registry unchanged | Guard checks in disposable CI, not VM attestation |
| Package/Sandbox contracts | Nine package cases, configuration restrictions and real NTFS junction refusal passed | Exact source/content/path checks; fresh Evidence directories and no reparse ancestry |
| Fixture cleanup | Capture, search, workspace and Explorer reports all recorded `fixtureValuesRestored=true` | Exact values in the fixture's keys, including originally absent values; empty keys may remain |

The [checkpoint evaluator artifact](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198403372/artifacts/16235701596) and [native evidence artifact](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198403372/artifacts/16236036299) retain the actual outputs. The parent independently downloaded the package and verified all 52 manifest file hashes, then viewed native menu, workspace, workbench, Explorer and Unicode-cascade images.

The inner evaluator ZIP's SHA-256 is `b2a594364b78cc03ee7d06b15de336069a77507d5e8368ba04787e2c82004cc8`. The outer GitHub evaluator archive is `1014f665c6b75e7ef7b85397f958ac9c22a1fdfa0c6f0593abc45da30321113f`; the UI archive is `46d69a2b811b107da4624e87d3e22eeeef70455e9506fe1bde4ca55ec0deb475`. Inner and outer archives are different files.

## Controlled defect witnesses

These diagnostic branches deliberately retain a faulty state or add observations around it. Their workflows are not included in the integration branch.

| Investigation | Before / control | Corrected observation | What it establishes |
|---|---|---|---|
| Skin cache identity and malformed-mask cleanup | [`d1e0ca0`, run 48191547082](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48191547082): 24 cache failures among 54 transitions; 64 malformed-mask attempts leaked 64 GDI objects | [`2e42c69`, run 48192524816](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48192524816): all 54 transitions pass; the same 64 expected failures leave zero GDI growth | The two small SkinManager changes address demonstrated failures using the same native probes |
| Enter during search debounce | [`8bc49d5`, run 48196496277](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48196496277): removing only pending-query submission launches old Alpha in all six cases; no Beta launch | [`25acec0`, run 48197061105](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48197061105): identical refined native harness activates only current Beta in all six cases | Enter must submit pending text before result activation; elapsed input intervals establish the debounce condition, not general search latency |
| Accessible default-action context | [`aab5822`, run 48195880101](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48195880101): direct MSAA actions create visible cascades in all three layouts, but subsequent lookup returns `RPC_E_WRONG_THREAD` (`0x8001010E`); posted-key controls expose 15 children | [`02746e6`, run 48197048963](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48197048963): capturing the root UI context and initializing child accessibility there passes all six direct/posted cases | The failure is COM context affinity, not missing fixture content or simply the wrong window handle |
| Synchronous sibling teardown | [`7e7782a`, run 48198150148](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198150148): initialization-only candidate passes six external proxy-disconnection cases but returns wrong-thread on six of 30 diagnostic calls through the stored proxy during synchronous destruction | [`66f676d`, run 48198155384](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198155384): creation and teardown use the captured UI context; all six client cases and all 30 access/disconnect observations pass | Teardown must preserve the same context invariant. The first candidate did close the menus; its demonstrated failure was the diagnostic ownership invariant |

The selected accessibility implementation uses the standard COM Global Interface Table instead of the earlier retained-UI-context candidate. [Source `e1677392edc8932369a29ff0bfe81739a58586b6`, run 48201351615](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48201351615) passed all six held-client cases and all 150 diagnostic observations: 30 registrations, 30 WM_GETOBJECT retrievals, 30 teardown retrievals, 30 private-context disconnects and 30 revocations. Six teardown retrievals occurred in a different COM context on the same UI thread and succeeded. Every revoked cookie rejected a subsequent lookup with E_INVALIDARG. All four fixture registry keys restored.

The product keeps a cookie and resolves/releases a proxy in the context that needs it. It invalidates the cookie before notifying observers and tearing down the menu, then retains the existing private-context disconnect and revokes registration. This removes the extra outer teardown callback. The original inner disconnect failure policy and infinite wait remain; the result does not qualify a hung COM client or injected infrastructure failure. [Detailed menu evidence](../Docs/Extreme/Menu-evidence.md) includes primary API references and the complete investigation.

An earlier Enter witness, [run 48195417344](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48195417344), had four conclusive failures and two inconclusive cases because a visible top-level window preceded creation of its search edit. That report remains intact. The refined harness waits for the exact child-owned search edit before beginning the measured interaction; it does not widen the 1,000 ms debounce requirement.

The first expanded capture run, [48192951233](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48192951233), passed 26 of 28 images and correctly failed its final gate while preserving successful search, preset and skin results. Investigation of those adverse cascade images led to the direct-action context diagnosis. The capture route uses ordinary native focus and forward-key navigation; a separate direct-action regression exercises COM behavior.

## Retained upstream resource compatibility

The existing 480 positive skin contracts, 1,344 repeated loads, 54 cache cases, 64 malformed-mask attempts and 252 split-atlas cases exercise the Extreme resources. They did not establish retained upstream/default coverage. The additional witness addresses that shared-loader preservation question without changing the loader, renderer or skin assets.

The product baseline is [2304b86b70465c832a708cf37615c9d6fa5c0209](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/2304b86b70465c832a708cf37615c9d6fa5c0209), tree `190d87f97590cc6b483cc0ae3f8ef63762b2c260`. Diagnostic source [ec0b582bbf1a573ea815902b32590935c8775b9c](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/ec0b582bbf1a573ea815902b32590935c8775b9c), tree `13ec3f2a8536b5f9fa80d65bf9eede13c6f93827`, passed [run 48219781236](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48219781236), job **148016754740**. Its [JSON/TXT evidence artifact 16244378264](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48219781236/artifacts/16244378264) is **14,931 bytes**, with outer ZIP SHA-256 `d4333c3b5bcaa91b6851ac0c37c681c69ea448902637c7d82c26d59d48136328`.

The [exact retained inventory and layout mapping](extreme-appearance.md#retained-upstream-resource-coverage) contains nine .skin files supporting Classic one column, Classic two columns and All Programs, and seven .skin7 files supporting Windows 7 style: **34 disk-file/layout pairs**. The built-in default contributes **four separate contexts**, using SKIN resource 1 for Classic/All Programs and resource 2 for Windows 7. The 30 other disk-file/layout combinations are explicitly inapplicable and were not attempted. Native versions match the sources: 2 or 3 for the files and the implicit version 1 for the built-in default. Luna's three native variations are Blue, Olive green and Silver.

| Native exercise | Observed passing coverage |
|---|---|
| Four resource rounds at 96, 144 and 192 DPI | 564 rows: 408 disk defaults, 108 explicit Luna variations and 48 built-in defaults |
| Metadata, reused full load and fresh full load | 38 cases × 3 calls = 114; 34 disk cases plus four explicitly reset/reloaded built-in controls |
| Classic one column → Classic two columns → All Programs → Classic one column | 40 recorded rows × 2 calls = 80 across nine classic files and the built-in default; includes ten initial baseline rows and 30 style changes |
| Total native loader calls | 758, with no reported failures |
| GDI objects after the warmup and three measured resource rounds | 83 / 83 / 83 / 83; measured deltas 0 / 0 / 0; cache-stage growth 0; after closing managers 43; sampling errors 0 |

The checks require the intended resolved resource, expected native version/variation metadata, immediate empty loader error, relevant font/type/DPI fields and valid optional bitmap extents. All Programs uses submenu fields rather than requiring main-menu resources. Reused and fresh loads are compared through recorded semantic fields, not raw GDI handle identity. Built-in controls explicitly reset and reload; they are not claimed as cache hits.

The receipt proves byte-identical SkinManager and SettingsParser sources between product and diagnostic, all 16 compiled original skin files reused from the delivered 2304 evaluator, and matching built-in SKIN 1/2 text bytes. The observer rebuilt StartMenuDLL: **this is diagnostic execution over unchanged product loading code and delivered resource bytes, not execution of the delivered DLL binary**. The delivered package was not modified, no installer or shell registration ran, the owned session was removed, and no diagnostic binary was uploaded. Retaining this observer in the main skin gate is additive; a subsequent evaluator still requires its own matching native report. This checkpoint does not retrospectively add upstream coverage to the original 2304 main probe.

This is bounded resource loading and recorded fresh/reused equivalence. It does not establish full visual appearance, every option or combination, physical monitor-DPI behavior, installed shell lifecycle or arbitrary third-party skin compatibility.

**Preventive workflow cleanup:** the earlier 56063 diagnostic run **48219632393** was cancelled and artifact **16243669411** removed because build binlogs could inherit a temporary job token. No payload was inspected, and no secret disclosure was established. The corrected run clears the token environment before MSBuild and uploads JSON/TXT reports only. [Cleanup run 48220072246](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48220072246) passed, and the removed artifact was confirmed absent. The corrected run and artifact above are the retained evidence.

## Responsive workbench and split-control evidence

[Source 97850abd358cc3a02e584d26d0f41f262a50e2fe, run 48203546622](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48203546622) passed all seven cumulative suites and retained 36 actual native images. Four real client viewports (900×560, 900×260, 600×380 and 360×300 pixels at actual runner 96 DPI) exercised three/two/one-column reflow. All 56 actual-focus checks and 52 posted Tab transitions passed; children retired cleanly and fixture values restored. These are resizing observations, not monitor-DPI transitions.

That source also passed 252 loaded split-atlas cases, inspecting 1,197 bitmaps and 3,591 state regions across three families, four skin types, seven authored DPIs and flat/gradient/system-colour options. The authored atlas now contains the two halves and three state rows addressed by the unchanged renderer. Ordinary item state zero is transparent; shutdown state zero is opaque to match its foreground convention. A loaded pressed-state resource is not a physical mouse-press observation.

A separate [Win32 compile witness, run 48204770205](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48204770205), explicitly checked out the same 97850 source and cc26d43945230bf344558c0efacb2c378fa78ec2 tree. The workflow commit c03cec6c738ccf51b7bad85b48e895283ac34901 is distinct from compiled source. Four unsigned PE32/i386 outputs compiled using Setup|Win32; none was executed, registered or packaged as a runtime. Toolchain: VS 17.14.37906.3, MSVC 14.44.35207, SDK 10.0.22621.0, MSBuild 17.14.60.43110. [Receipt/log artifact 16238165392](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48204770205/artifacts/16238165392) has ZIP SHA-256 21c93eb2f7b595055fdcb4fc964fd13985b2e87a07fedb041cfcbebdb27b2570. This is not x86 execution or physical Windows qualification.

### Split interaction and ordinary Enter

The first [split witness 94591eeb, run 48203826170](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48203826170) retained all 16 actual images and passed its normal/label/arrow/cascade/context stages. All four ordinary-Enter command-sentinel assertions failed after the menu process exited. The adverse report remains FAIL.

Peer review strengthened two fixture assertions. Beta became exclusive to the split-label command while other executable fixtures produce Alpha. Navigation/context cancellation require neither sentinel; activation requires exact source-bound Beta with no Alpha. Focus return additionally requires GetGUIThreadInfo.hwndFocus to equal the root menu and foreground ownership to match, because the upstream MSAA focused-state bit alone represents the hot row.

The strengthened [dded198e control, run 48205093686](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48205093686) passed four cases and retained 16 original captures. It uses the existing native Shift+Enter keep-open behavior. Every report explicitly records plainEnterQualified:false. Independent half pixels, cascade/context dismissal, exclusive command activation, actual focus, child retirement, registry restoration, owned-file removal and pointer restoration passed. All 16 images are byte-identical to the first witness. [Artifact 16239071129](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48205093686/artifacts/16239071129) has ZIP SHA-256 0a220da303e961d8bb681626f93855c5ed26469afeec6a256bf7ba08605c787a.

A separate [instrumented ordinary-Enter source 5feefcba, run 48206158916](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48206158916) again failed all four sentinels. In each case thread creation, worker COM initialization and the pre-ShellExecuteEx observation succeeded. The host completed menu/managers/OLE teardown and returned before any post-ShellExecuteEx or worker-return record; the exact child exited zero. This places host retirement before recorded launch completion. The absent post-call record cannot distinguish termination inside ShellExecuteEx from the short interval after return but before the record was persisted; it supplies no returned API error code. Launch flags, waits and command behavior were unchanged in this diagnostic. It does not establish that every external launch path has the same cause or that a different API flag alone would fix host retirement.


### Marked evaluator host correction

The paired [af197f5d candidate, run 48209831536](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48209831536) starts from the exact instrumented 5feefcba witness. It preserves the strengthened plain-Enter fixture, command bytes, worker ownership and launch flags. The candidate changes the validated marked no-hook host boundary and adds diagnostic observations; the clean [f2adc8bd checkpoint](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/f2adc8bde9629e0bd3201616bd75d2c9500c05ed) carries only StartMenu.cpp, with 29 additions and two deletions.

| Same plain-Enter witness | Original host | Marked-session correction |
|---|---|---|
| Exclusive source-bound Beta observed | 0 of 4 | 4 of 4 |
| ShellExecuteEx completion recorded | 0 of 4 | 4 of 4, all TRUE |
| Worker return recorded before host retirement | 0 of 4 | 4 of 4 |
| Popup closes while same hidden host remains | Failed lifetime | 4 of 4 |
| Explicit owner close, normal child exit and fixture cleanup | Host had already exited | 4 of 4 |

The positive trace contains 131 observations. Every candidate host rejects one injected taskbar-created notification, direct hook timer, WM_OPEN and WM_CLEAR. Each records exactly the initial HOOK_NONE request and zero shell-command forwards. The diagnostic absent-endpoint probe after manager initialization follows the checked cleanup branch, returns code 3 and makes no hook request. It is a test of that branch, not arbitrary allocator fault injection; its diagnostic switch is absent from the clean source.

[Original candidate artifact 16239948032](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48209831536/artifacts/16239948032) is 2,091,048 bytes with ZIP SHA-256 66aed70c62b1e1a832dae2dc20338f8316a69b3a21d83fdae8a33a8af3738e27. The original negative [artifact 16239300894](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48206158916/artifacts/16239300894) has ZIP SHA-256 f9545765cc2ee88a8366bfec46b7b944a304c6a9a0d1a0af3aa0e8b653ade107.

The clean correction keeps the existing hidden window/message loop until explicit owner closure. It introduces no new wait, worker registry, callback export or change to unmarked host behavior. The cumulative split suite requires separate Shift+Enter and ordinary-Enter observations: it verifies and removes the first sentinel, requires a fresh second observation, confirms popup destruction and the same exact-PID hidden host, and then requires graceful owner cleanup. The earlier keep-open reports remain scoped to their original source and plainEnterQualified:false.

These observations qualify four direct executable fixture commands and the marked-host boundary. They do not establish file-association/URI handlers, arbitrary external application lifetime, immediate owner closure during launch, unmarked developer-host behavior or installed Windows 11 shell acceptance. Closing the workbench or Sandbox intentionally ends the owned session.

## Asynchronous command-handle ownership

The unchanged native observer ran four warmup and 48 measured Shift+Enter commands in a single persistent Foundry/Windows 7 menu, with a fresh source-bound Beta sentinel for each command and no unrelated Alpha. MenuFadeSpeed=0 is a fixture setting that excludes the separate fade worker. Handle counts are sampled from the exact menu process after five stable observations; these observer waits do not change product timing.

| Source and native run | After warmup → after 48 commands | Round deltas | Result |
|---|---|---|---|
| [Unrepaired e2d0b162, run 48206538524](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48206538524) | 580 → 629, net +49 | +17, +16, +16 | Expected native handle-contract FAIL; all command ownership and cleanup checks pass |
| [Ownership-only 3675e543, run 48208544166](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48208544166) | 576 → 577, net +1 | +1, 0, 0 | Native bounded-handle contract PASS; all command ownership and cleanup checks pass |

The source-held difference is argument/returned-thread-handle ownership in MenuCommands.cpp. Allocation failure returns without starting a worker; failed thread creation frees the unconsumed copy; successful creation releases the caller's HANDLE without waiting for or terminating the worker. The worker's command bytes, flags, COM setup and asynchronous behavior are unchanged. Both runs observe all 52 intended activations and complete registry/file/pointer/child cleanup. The 48-handle growth difference matches the 48 returned handles now closed; the other one-handle change is not attributed.

[RED artifact 16238837769](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48206538524/artifacts/16238837769) has ZIP SHA-256 c1f0e0498bedfad6634d1160aa15ad1439df23455161668f161072b1d888f9a0. [GREEN artifact 16240020937](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48208544166/artifacts/16240020937) has ZIP SHA-256 2ba9f60b2cb1c303ea2057e05575902a807dd0381d45e18ee4435721daa72ebc. The RED workflow itself succeeds only when it records the intended native failure and verifies the unrelated contracts; that workflow status is not a native PASS. An earlier observer preparation checkpoint is not used as the causal result.

The regression does not fault-inject allocation/CreateThread failure or qualify every command type, shell cache, animation worker or installed-session lifetime. Ordinary-Enter host retirement is investigated separately; the handle repair does not claim to fix it.


### Nine-suite cumulative checkpoint

[Source 009d43db6e1f823ae042ba65898dc04bd0b90cb5, tree 2e67dd8efc1224fafab8823c42d8d50a3f241b28, run 48209859846](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48209859846) passed all nine independent suites and retained 52 original native PNGs: 28 menu/settings, eight responsive-workbench and 16 split-control images. The cumulative handle report observed all 52 intended commands, net growth +1 after warmup across 48 measured commands, rounds +1/0/0, no Alpha activation and complete child/value/file/pointer cleanup.

Its [evaluator artifact 16240542239](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48209859846/artifacts/16240542239) is 4,517,234 bytes with outer ZIP SHA-256 5e68abf9810a49b21b735826e2da139d45d584885abadd662f9c0d5820b2860b. Its [UI evidence artifact 16239678956](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48209859846/artifacts/16239678956) is 1,001,632 bytes with outer ZIP SHA-256 96e94d4d5715c795313d2898e9dcedccc844ee30beee721d0e778f75fac252b4.

That checkpoint predates the marked-host integration and retains the keep-open-only split scope. The final source must pass its own cumulative suite with both actions; its identity belongs to the PR and package receipts.

## What the captures contain

The images come from real compiled Open-Shell windows captured with GDI. An evaluator-owned native `#303030` backdrop covers otherwise unrelated desktop content between cascades. It is a real temporary window behind the captured menus, not a painted edit to a screenshot. Its process, position and Z-order are checked, and it is retired afterward.

A before/after comparison of the two cascade images found identical menu dimensions and identical non-backdrop pixels: 131,590 pixels for the Unicode cascade and 116,326 for the empty cascade. The empty-folder image selects the unavailable placeholder; it does not prove the unselected muted-text appearance or a screen reader's announcement.

The capture reports record source, scenario, native HWND ownership, dimensions, requested DPI and hashes. Forced Open-Shell DPI exercises layout; it does not change monitor scaling or qualify cross-monitor behavior. Actual font resolution, Windows accessibility text size, contrast-theme switching and physical input remain explicit observation requirements.

## Recovery and promotion decisions

All automated fixture settings are synthetic and confined to the disposable Windows environment. Restoration occurs after exact child processes retire. A completed report can establish restoration of those recorded values; a crash or forced termination cannot be relabelled a successful restoration. Closing Windows Sandbox remains the full evaluation rollback.

Explorer XML backup is a component subset: default, policy-locked, shared, nonpersistent and linked fields can be omitted. A valid partial import resets omitted ordinary fields. The six XML tests do not establish arbitrary historical installer migration or a full-profile backup.

The evaluator has no installer, updater or shell-registration step. It does not attach the extension to the owner's Explorer. The [UX-020 prerequisite](https://github.com/techrote/Open-Shell-Menu-Extreme/issues/1) remains open for source-matched installer production and snapshot-VM installation, login, exit, forced termination, Explorer restart, migration, uninstall and stock-shell recovery. The user-authorized renaissance mission adds menu/theme work while retaining those promotion gates.

The reference UXUI-Extreme and RetroBar Extreme repositories were read only. The proposed [appearance data contract](extreme-appearance.md) describes explicit token mappings and unsupported effects; no runtime adapter, synchronized settings or paired-shell qualification is claimed.
