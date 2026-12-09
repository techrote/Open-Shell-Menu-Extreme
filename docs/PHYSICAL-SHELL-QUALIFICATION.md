# Physical Windows shell qualification — required before promotion

Disposition: **Draft / HOLD** until the exact build passes the snapshot-VM checks and the owner reports visual/behavior acceptance. The evaluator provides native rendering evidence and an isolated review path; it does not certify Explorer injection, login recovery or the owner's active desktop.

## Record the exact candidate

Fill this record for each tested build. A result on an older SHA does not transfer to a newer one.

| Field | Required record |
|---|---|
| Source | Full commit and tree from package/build receipt |
| Artifacts | Workflow run, attempt, artifact identity, ZIP SHA-256, executable hashes |
| Environment | Actual Windows edition, full build, architecture, GPU/driver and virtualization |
| Display | Each monitor's resolution, Windows DPI, primary monitor and taskbar position |
| Starting state | Stock shell or exact prior Open-Shell version; registry/settings backup |
| VM rollback | Snapshot identifier and proof the snapshot can be restored |
| Pairing, if exercised | Exact RetroBar Extreme source/artifact and settings |
| Observer | Who performed each action; time and result; capture/report path |
| Disposition | PASS, FAIL or NOT RUN for each case; never infer from source review |

The ordinary owner test uses the supplied Sandbox evaluator and changes no host shell settings. The deeper protocol below belongs in an isolated Windows 11 VM before any daily-machine installation is considered. An installer must be separately produced and qualified for the exact candidate; the native compilation checkpoint and symbols are not installers.

## First assess the isolated evaluator

| Case | Action | Passing observation |
|---|---|---|
| Ordinary host refusal | In an automated clean test host, exercise the workbench refusal probe with CI indicators removed. | Exit 2, no settings changes, no DLL/settings initialization. This tests the accidental-launch guard only. |
| Package integrity | Verify the manifest and compare source/run identity before launch. | Every required file and SHA-256 matches; updater absent; marker present. |
| Native theme matrix | Open Workshop, Foundry and Slate in classic, two-column and Windows 7 layouts where supported. | Text, selections, separators, captions, search and shutdown areas remain readable; no opaque gaps or texture seams. |
| Layout and presets | Apply each workspace preset, change density/navigation settings and open ordinary upstream settings. | Expected fields change; unrelated settings remain intact; locked controls are respected. |
| Keyboard and search | Tab, arrows, Home/End, Page Up/Down, Escape and Enter; type rapidly, erase and replace a query. | Focus remains visible; no stale query launches; final query results are coherent and responsive. |
| Context and organization | Open program folders and context menus, invoke fixture actions and navigate back. Check each split half and ordinary Enter/Shift+Enter independently. | Correct item ownership, normal/hot/pressed drawing and dismissal; no unintended duplicate launch. Observe each command route independently. Historical no-hook failures remain FAIL; the corrected marked-session CI result does not establish physical input acceptance. |
| Explorer settings | Open the native Explorer settings panel, switch pages, edit and cancel. | Actual native controls render and close without starting a host Explorer extension. |
| Close/reopen | Close a menu popup, reopen it through the workbench, then close the workbench; open a new sandbox session. | Popup closure keeps only the exact owned marked session alive. Reopen retires it before starting a fresh child; workbench closure retires its child. The next Sandbox session starts fresh. |

Retain adverse captures and failure reports. Do not replace a missing native capture with a browser reconstruction.

## Installation and lifecycle in a snapshot VM

These checks are **NOT RUN** until an engineer fills the record with observations. No step below authorizes a daily-desktop installation.

| Case | Action | Passing observation |
|---|---|---|
| Clean install | Install the exact unsigned, offline candidate in the snapshot VM. | Installer completes, expected components only, no updater service/task/shortcut; record UAC prompts. |
| Startup | Start the menu through its intended installed path. | One instance, usable menu, stock taskbar remains recoverable, no updater contact. |
| Login | Log out and back in; restart the VM once. | Desktop and stock-shell fallback remain accessible; no login loop or duplicate menu process. |
| Custom command launch | In the installed snapshot-VM host, execute a harmless custom command by ordinary Enter/click and by Shift+Enter; also repeat the marked evaluator control and, if supported, record unmarked developer-host behavior separately. | Exactly the chosen command runs; closing the menu does not abandon an in-flight launch. Record each route independently. |
| Normal exit | Exit Open-Shell using its own controls. | Windows Start/taskbar behavior returns, with no blank taskbar or stranded hook. |
| Forced termination | Terminate only the candidate process in the VM, then test stock Start and restart the candidate. | Stock shell remains usable; restart has no duplicate ownership or unreleased objects. |
| Explorer restart | Restart Explorer using Task Manager in the VM while the candidate is running, then exit the candidate. | No persistent hook to a dead taskbar; ownership recovers without hanging login. |
| Uninstall | Uninstall the exact candidate and log in again. | Stock Start, Explorer navigation and taskbar restore; no leftover autostart/updater registration. |
| Snapshot rollback | Restore the known pretest snapshot. | The previous shell, settings and startup state return. Save the restored-state observation. |

A cleanup function or green build does not substitute for these observations. If a step fails, stop that VM test sequence, preserve the record, restore the snapshot and diagnose the cause before repeating.

## Migration and policy

Test clean settings and a copy of each supported prior settings format in the VM. Include both an ordinary old configuration and one whose updater setting was true.

| Case | Passing observation |
|---|---|
| Old Classic Shell/Open-Shell import | Existing user choices remain interpretable; newly introduced settings get explicit defaults; no silent reset of unrelated fields. |
| Repeated load/save | Two restart/save cycles preserve equivalent settings without duplicating entries. |
| Legacy Update=1 | No updater polling, worker callback or executable launch occurs. |
| Policy-locked values | Presets, imports and controls leave locked values unchanged; the UI identifies restricted fields. |
| Cancel | Cancel leaves the pre-dialog settings intact where upstream promises cancellation. |
| Export/import inside VM | An exact backup can restore the supported configuration; distinguish a theme/profile from a full settings backup. |
| Failed/malformed import | Existing settings remain usable and failure is visible; no half-applied state is treated as success. |

Do not copy a user's live registry into an automated public CI artifact. Use synthetic fixtures or explicitly supplied redacted backups.

## Real DPI, accessibility and hardware checks

Native captures at forced DPI are useful layout evidence. The following require actual Windows monitor configuration.

| Case | Required observation |
|---|---|
| Windows 100%, 125%, 150%, 175%, 200%, 225%, 250% scaling | No cropped text, invisible focus rectangle, displaced hit target or incorrect icon size. Mark each actual scale PASS, FAIL or NOT RUN; the authored-resource matrix does not supply these monitor observations. |
| Mixed-DPI monitors | Move settings and open menus on each monitor; record the correct opening location and size. |
| DPI change while open | Change the relevant monitor scale in the VM and reopen/resize as appropriate; record supported behavior. |
| Taskbar edges and multiple monitors | Menu anchoring stays on the intended taskbar/monitor with correct work-area bounds. |
| High contrast | Selection and labels remain distinguishable; native high-contrast behavior is not overridden unreadably. |
| Keyboard-only settings/workbench | Every new control is reachable, correctly labelled and usable without the mouse; inspect the preset diff, stage, cancel and return focus. Resize the workbench to short and narrow viewports, check three/two/one-column reflow, scrollbars and focus visibility. Record actual Tab/Shift+Tab and activation behavior. |
| Screen-reader menu/cascade transitions | Record Windows, Narrator and/or NVDA version and EnableAccessibility state. Follow root → Programs → nested folder → back. Check names, menu-item roles, expanded/collapsed state and focus announcements as separate popups open and close. Retain speech/log observations, not only screenshots. |
| Search focus and keyboard mode | Windows 7 search intentionally keeps edit focus and does not Tab through results. Check Up/Down and Page keys, Ctrl+F, replacing text, Enter, first Escape clearing text and later Escape closing. Confirm announcements identify the selected result while typing remains in the edit. Repeat applicable navigation in both classic layouts. |
| Empty folder semantics | Open the actual empty cascade. Its placeholder must announce unavailable and expose no default action; retained focus/context/drop behavior must not execute a program. Test keyboard context-menu invocation where enabled. |
| Names and accelerators | Test long labels, literal '&', escaped '&&', CJK/RTL and supplementary-plane glyphs with the actual font. Record rendered versus announced names separately. Existing supplementary-character accelerators are unsupported; a Unicode screenshot does not qualify them. |
| Keyboard context and focus return | Exercise Shift+F10/Applications and Escape on a fixture item, submenu and search result where enabled. The correct item owns the context menu and focus returns visibly after dismissal. |
| Font and contrast transitions | Record requested and resolved font, Windows text scale, Windows contrast theme and skin SYSTEM_COLORS choice. Test explicit system-colour fallback, selected text and unavailable text. Changing the OS contrast theme is not proof of automatic skin switching. |
| Windows accessibility text size | Exercise text size independently of display DPI. Record which menu and native settings elements respond, and check readability/clipping; do not infer automatic text-size support from a menu DPI override. |
| Long/translated labels | No truncation hiding meaning; right-to-left behavior assessed where upstream supports it. |
| Long catalogue and slow resources | Search remains responsive; cancellation and process exit remain bounded; do not promise a fixed latency without measuring. |

### Source limits to keep with the observation record

The native menu exposes its custom [IAccessible implementation](../Src/StartMenu/StartMenuDLL/Accessibility.cpp), not a newly added UI Automation provider. Children are MSAA child IDs, not child IAccessible objects; child NAVDIR_LEFT/NAVDIR_RIGHT return S_FALSE. Cascades are separate native popup windows. An inspector or screen reader must follow the actual popup/focus events rather than assume one recursive accessible object tree. Source review and a successful automation lookup do not establish a Narrator or NVDA PASS.

get_accSelection returns an empty value, and get_accFocus reports the hot menu item only when that menu HWND itself owns focus. In Windows 7 search, [MenuContainer.cpp](../Src/StartMenu/StartMenuDLL/MenuContainer.cpp) deliberately leaves focus in the search edit and ignores Tab in search mode while forwarding result-navigation keys. The physical test must observe the spoken selection as well as visible highlighting. The empty-folder placeholder remains focusable for existing context/drop behavior; its unavailable state and absence of a default action must not be mistaken for an ordinary executable item.

The existing accessible-name implementation uses a 256-wchar_t buffer and removes every '&'. Very long names and literal ampersands therefore need separate rendered-name and announced-name observations. OnChar explicitly rejects high-surrogate input for menu accelerators. This inherited supplementary-character accelerator limitation is not resolved by rendering a supplementary glyph, and it must remain documented when such shortcuts matter to the owner.

The skin's system-colour fallback is an explicit option. Its authored defaults and numerical palette checks do not establish automatic Windows contrast-theme following, screen-reader usability, touch-target qualification or identical GDI/WPF font metrics. Preserve any adverse result and keep the corresponding case FAIL or NOT RUN until it is observed on the tested build.

For the owner's first physical review, use their actual Windows build and display setup. Historical hardware/DPI records are context, not a current measurement.

## RetroBar appearance interoperability

This mission documents an appearance data contract. It does not modify RetroBar Extreme or establish paired runtime compatibility.

Before claiming interoperability, validate a contract document against the supplied schema and reject unknown schema fields outside its bounded extensions object. Map each supported token explicitly. A known semantic value that the selected base theme cannot represent belongs in the mapping report as an unsupported effect; retaining it as metadata does not mean it applied. Reject the application unless an explicitly reviewed partial mapping is accepted. Test the exact two module builds in the VM and record menu invocation, placement, Windows-key behavior, taskbar recovery and theme/color/DPI coherence. Check the [appearance proposal's native option, font and RetroBar capability boundaries](extreme-appearance.md), including static-colour precedence and shared classic-theme resources. A common palette alone is not full settings compatibility.

## Owner test card

The delivery agent fills a short card using the final artifact identity:

| Field | Content |
|---|---|
| Download | Direct evaluator artifact link, exact SHA and Windows Sandbox prerequisite |
| Try | Launch Evaluate.cmd; compare three themes/layouts; type and replace a query; inspect Explorer settings; close the sandbox |
| Good | Native controls remain readable and responsive; the host Start menu/taskbar do not change; output appears only under Evidence |
| Reply | PASS/FAIL with the tested SHA, actual Windows build/DPI and a useful screenshot if there is a visual defect |

Record the actual owner response. Pending, compiled and captured must not be relabelled owner-tested.
