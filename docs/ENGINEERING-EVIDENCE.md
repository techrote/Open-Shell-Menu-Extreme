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

## What the captures contain

The images come from real compiled Open-Shell windows captured with GDI. An evaluator-owned native `#303030` backdrop covers otherwise unrelated desktop content between cascades. It is a real temporary window behind the captured menus, not a painted edit to a screenshot. Its process, position and Z-order are checked, and it is retired afterward.

A before/after comparison of the two cascade images found identical menu dimensions and identical non-backdrop pixels: 131,590 pixels for the Unicode cascade and 116,326 for the empty cascade. The empty-folder image selects the unavailable placeholder; it does not prove the unselected muted-text appearance or a screen reader's announcement.

The capture reports record source, scenario, native HWND ownership, dimensions, requested DPI and hashes. Forced Open-Shell DPI exercises layout; it does not change monitor scaling or qualify cross-monitor behavior. Actual font resolution, Windows accessibility text size, contrast-theme switching and physical input remain explicit observation requirements.

## Recovery and promotion decisions

All automated fixture settings are synthetic and confined to the disposable Windows environment. Restoration occurs after exact child processes retire. A completed report can establish restoration of those recorded values; a crash or forced termination cannot be relabelled a successful restoration. Closing Windows Sandbox remains the full evaluation rollback.

Explorer XML backup is a component subset: default, policy-locked, shared, nonpersistent and linked fields can be omitted. A valid partial import resets omitted ordinary fields. The six XML tests do not establish arbitrary historical installer migration or a full-profile backup.

The evaluator has no installer, updater or shell-registration step. It does not attach the extension to the owner's Explorer. The [UX-020 prerequisite](https://github.com/techrote/Open-Shell-Menu-Extreme/issues/1) remains open for source-matched installer production and snapshot-VM installation, login, exit, forced termination, Explorer restart, migration, uninstall and stock-shell recovery. The user-authorized renaissance mission adds menu/theme work while retaining those promotion gates.

The reference UXUI-Extreme and RetroBar Extreme repositories were read only. The proposed [appearance data contract](extreme-appearance.md) describes explicit token mappings and unsupported effects; no runtime adapter, synchronized settings or paired-shell qualification is claimed.
