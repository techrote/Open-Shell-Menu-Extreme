# Fork architecture and upstream boundaries

This fork starts from Open-Shell source commit `729c3686d093da88ac70095aff18d09f4f1352cf`. The implementation keeps the existing C++/ATL shell, settings, localization, menu customization and skin renderer. New code lives in focused files; source integration hooks carry `UXUI-Extreme:` comments.

## Component map

| Responsibility | Added implementation | Existing boundary |
|---|---|---|
| Theme authoring | `Src/Skins/Extreme/catalog.json`, `tools/extreme_skins_core.mjs`, `tools/generate_extreme_skins.mjs` | Generates native bitmap, skin and resource-project inputs; `MenuSkin::LoadMenuSkin` remains the renderer/parser. |
| Search query preparation | `ExtremeSearch.h` and small `SearchManager` / `MenuContainer` hooks | Reuses the upstream tokenizer and Windows NLS matcher, result ordering, scopes and providers. |
| Workspace presets | `ExtremeMenuPresets.h`, `ExtremeMenuPresetsUI.h`, isolated resource IDs/templates | Stages existing settings through the normal lock, policy, dirty-state and OK/Cancel machinery. |
| Disposable workbench | `Src/ExtremeEvaluator` | Separate native process drives the source-matched menu's no-hook and settings routes, and the existing Explorer settings export. |
| Evaluation guard | `Src/Lib/ExtremeEvaluation.h` | Marker checks in menu, helper and Explorer DLL entry points precede settings initialization; the workbench validates its disposable environment before work. |
| Accessibility ownership | Standard COM Global Interface Table cookie in `MenuContainer` | Resolves a local MSAA proxy for each native request while preserving immediate item activation and the private disconnectable context. |
| Native evidence | `ExtremeEvidence.h`, `ExtremeSkinProbe.cpp`, workbench capture and interaction reports | Exercises actual compiled resources and process-owned windows, with source identity in every report. |
| Build and package | `tools/windows`, GitHub workflow and AppVeyor recipe | Existing Setup configuration avoids COM registration; unsigned x64 binaries and native resource skins are packaged with receipts and hashes. |
| Appearance interchange | `docs/contracts/appearance-v1.schema.json` and example | Documentation-only input contract for a future explicit adapter; no cross-repository modification or background synchronization. |

The workbench is not linked into Explorer and is not a replacement Start menu implementation. Its screenshots come from the actual menu DLL and native settings panels. Its additive layout helper reflows native controls and scrolls short viewports; native resize/Tab checks are kept separate from physical display-DPI qualification.

## Settings and migration

Workspace presets own a bounded list of existing integer/boolean settings. A complete preflight checks required fields, policy locks and forced defaults before any staged write. Pins, custom menu entries, search scope/tracking, skin choices, hotkeys and autostart are not preset payloads. Pinned/recent mode values are explicitly retained across upstream style-default recalculation.

The native settings session remains responsible for persistence. OK uses upstream registry/XML serialization. Cancel with discard restores the session's recorded values and flags. No second configuration database, import engine or automatic migration is introduced. New search delay uses the upstream 100 ms default and bounds effective values to 10–1000 ms.

The evaluator seeds synthetic settings only inside its disposable Windows environment. Its marked StartMenu route skips legacy profile import. Capture and interaction fixtures preserve the exact prior values of their settings keys and require verified restoration before passing. Six native Explorer XML cases exercise portable component backup/import, invalid-document rejection, omitted-field defaults, policy/shared preservation and the sourced historical radio-value encoding. XML exports are a subset rather than exact registry snapshots; valid partial imports reset omitted ordinary settings. Real historical installer/profile migration remains a snapshot-VM qualification requirement.

## Native skin corrections

Two demonstrated upstream defects receive five added lines in `SkinManager.cpp`: the cache identity now includes the requested layout and resource-loading flag, and a base bitmap is freed if its mask cannot be loaded before ownership transfers. Controlled native before/after evidence is documented in [extreme-appearance.md](extreme-appearance.md). The skin format, renderer and successful-load ownership rules remain upstream. The authored split-control bitmap resources contain the two halves and three states consumed by that renderer; flat, gradient and system-colour routes use separately checked atlases. These resource corrections do not change menu painting or shutdown behavior.

## Search lifecycle

A search generation identifies the current query. Replacing it invalidates old indexed and autocomplete results while holding the existing data lock. Provider publication verifies the generation before exposing results. Enter submits the current edit text before activating a result when a debounce timer is pending.

The fork prepares query tokens once instead of repeating query tokenization for every catalogue entry. It retains the mutable full-cache sort and upstream comparison so equal-ranked items preserve the original behavior. Timing claims require native measurements; operation-count assertions establish the reduced repeated work.

Shutdown signals exit before joining workers and does not wait for handles that were never created. A third-party shell/provider call can still block inside Windows COM; forcibly freeing state under a live worker would be unsafe. The physical protocol covers slow providers and Explorer lifecycle behavior.

## Command-worker handle ownership

The asynchronous command worker retains its existing scheduling, launch flags and COM setup. The caller now checks the copied argument allocation, closes its returned thread handle after successful creation, and frees the unconsumed argument if creation fails. Closing that handle does not wait for or terminate the worker. This is a small ownership correction in MenuCommands.cpp, not a new launcher or execution queue.

The same native observer measured 48 commands after four warmups in one persistent menu. The original source grew by 49 handles (+17/+16/+16 per round); the ownership-only candidate grew by one (+1/0/0), with exact command sentinels and cleanup in both. The 48-handle difference matches the 48 returned thread handles now closed; the remaining one is not attributed. Fault injection and other shell/cache lifetimes remain outside this bounded regression.

## Accessibility context ownership

A native MSAA default action can create a submenu inside its parent's COM context. The fork stores a standard Global Interface Table registration cookie and resolves/releases a local proxy for each WM_GETOBJECT request. It clears the cookie before popup-end notification and teardown, so a reentrant request cannot resolve a dying menu. Native UI message dispatch serializes Get/Revoke ownership; no deferred row identity, parent window retention or extra outer context callback is introduced.

Six native regression cases cover direct default actions and a posted-key control in all three layouts. They retain old leaf interfaces during synchronous sibling replacement, require permanent RPC_E_DISCONNECTED results, verify live parents and require graceful child retirement. A separate controlled diagnostic observed successful registration, retrieval, disconnect and revocation across both same-thread COM contexts. [Menu evidence](../Docs/Extreme/Menu-evidence.md) records the faulty baseline and the alternatives investigated.

The original private-context disconnect and its unbounded wait remain. A hung external COM client or an infrastructure failure is not qualified by successful native fixtures. Physical Narrator/NVDA behavior remains a separate gate.

## Evaluation boundary

`EVALUATOR-ONLY` travels with the package. The native guard recognizes Windows Sandbox's account or the documented GitHub-hosted runner indicators, and limits marked DLL hosts to the workbench/menu process with a process-local handshake. The loader-lock path uses Kernel32 operations; account validation runs before the workbench loads native components.

These checks prevent accidental host launches. Account names and environment variables are not VM attestation, and removing package controls is not a supported use. Windows Sandbox supplies the actual boundary: read-only package mapping, a dedicated writable Evidence directory, disabled networking and sharing, and disposal on close.

The evaluator uses a fresh child for each menu/settings cycle. Only a validated marked no-hook session retains its existing hidden host and message loop after the menu popup closes. The owner retires that exact child through the existing WM_CLOSE/job boundary; no worker registry, new wait, export or manager reinitialization is introduced. Its host rejects taskbar-created, hook-timer, shell-forwarding and clear messages so a retained session cannot request a shell rehook through those handlers. Failure to create its hidden endpoint closes managers/OLE and returns code 3. Unmarked and installed host behavior remains unchanged.

The skin probe initializes managers once, loads and resets many skin objects, then closes managers once. Hot unloading/reinitializing the entire DLL in one process is not qualified; upstream manager caches do not promise that lifecycle.

Each workbench child starts suspended, enters an exact owned job with kill-on-close, then resumes. Potentially allocating command construction precedes raw-handle acquisition. If an expected module export is missing, its fresh evaluator process retains the DLL until exit so an asynchronous initialization thread cannot run in unloaded code. Cleanup first requests normal window closure and records forced termination as a failed lifecycle result. It never terminates processes by a global name.

Split-control evidence is an additional evaluator header, not a new renderer. It captures four native states per case, measures each independently selected half and observes real GUI-thread focus after cascade/context dismissal. Exclusive Alpha/Beta sentinels distinguish the intended command from other fixture items. Shift+Enter keep-open activation and ordinary Enter require separate fresh sentinel observations. Ordinary Enter must close all native menu popups while preserving the same exact-PID hidden host for graceful cleanup. The original no-hook lifetime failures and the paired marked-session correction remain separate immutable evidence; a keep-open result cannot satisfy an ordinary-Enter assertion.

The capture runner accepts only visible windows owned by the launched child. It positions those windows on the disposable desktop without resizing the rendered content, captures pixels through GDI, and rejects clipped/blank/incomplete evidence. An Open-Shell DPI override tests layout; it does not simulate a physical monitor change.

## Offline build policy

`OPEN_SHELL_EXTREME_OFFLINE` removes automatic update work before settings reads, worker creation and network transport. The legacy updater entry point is inert, its setup feature is disabled/hidden, and the evaluator never includes the updater. Existing user-requested help links and shell paths retain their upstream meaning.

The build uses Setup x64 for shell targets because upstream Release/Debug configurations can register COM outputs. No unattended installation, registration, signing, release publication or active-shell replacement occurs in the evaluator workflow.

## Promotion and review

The mission PR stays Draft / HOLD until the exact candidate is qualified. [WINDOWS-EVALUATOR.md](WINDOWS-EVALUATOR.md) explains reproducible source/toolchain inputs and package verification. [PHYSICAL-SHELL-QUALIFICATION.md](PHYSICAL-SHELL-QUALIFICATION.md) records the separate Windows 11 snapshot, login, exit, restart, migration, DPI, accessibility and recovery gates.

A later feature should prefer a new focused file and a small explicit hook. Preserve the upstream renderer, settings database and shell lifecycle unless a separately demonstrated defect requires a targeted correction. Pairing with RetroBar requires exact source/artifact records for both modules and explicit token mappings; a shared palette alone does not establish runtime interoperability.

The [engineering evidence record](ENGINEERING-EVIDENCE.md) links immutable source-specific checkpoints and controlled adverse results. Final delivery identity belongs to the PR and package receipts.
