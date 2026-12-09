# Native menu contracts

These executables exercise the same additive headers included by the Windows menu.
They do not load Explorer, write a registry key, launch an application, or establish
physical shell acceptance.

## Search matching

`search_contract.cpp` compares the compiled query against the legacy per-item
matching loop from base commit `729c3686d093da88ac70095aff18d09f4f1352cf`.
It includes quoted/unterminated phrases, empty strings, all word delimiters,
99-character token boundaries, 5,000 seeded adversarial queries, and a 10,000-item
catalogue. The catalogue counts tokenization calls rather than claiming a latency
improvement.

On Windows both paths call the actual Windows NLS API with the same locale,
case and diacritic flags. The Linux path uses a portable ASCII comparator and
does not qualify Windows linguistic behaviour.

## Preset staging

`presets_contract.cpp` checks bounded values, complete preflight before writes,
all four presets, policy denial at every field, missing upstream settings,
unknown preset identifiers, and preservation of unrelated user state.
The native adapter separately respects registry locks, group-policy locks and
forced defaults before writing integer settings.

## Commands

From a VS 2022 Developer Command Prompt in the repository root:

```bat
cl /nologo /std:c++17 /EHsc /W4 Tests\Menu\search_contract.cpp /Fe:search-contract.exe
search-contract.exe
cl /nologo /std:c++17 /EHsc /W4 Tests\Menu\presets_contract.cpp /Fe:presets-contract.exe
presets-contract.exe
```

Portable development checks (GCC or Clang):

```sh
g++ -std=c++17 -Wall -Wextra -Werror -O2 Tests/Menu/search_contract.cpp -o /tmp/search-contract
/tmp/search-contract
g++ -std=c++17 -Wall -Wextra -Werror -O2 Tests/Menu/presets_contract.cpp -o /tmp/presets-contract
/tmp/presets-contract
```

## Native stale-Enter regression

The cumulative disposable evaluator provides `--search-regression <absolute-report.json>`.
It launches the actual source-matched Start menu with its native search edit and
MSAA selection path. Before measuring input, a bounded ten-second wait observes
the actual visible search edit owned by the launched process; process exit or
lost window ownership fails the probe. Six scenarios cover all three menu styles, replacing a
selected program result with another program and replacing a selected path
completion with a program. A delayed query is replaced and Enter is sent inside
the configured 1000 ms debounce interval; exceeding that interval is an
inconclusive failure, not a pass.

Two fixed, harmless shortcuts write separate source-bound sentinel files inside
a freshly owned temporary probe directory. The old result must not activate;
the new result must activate. Targets live below a fixture subfolder, so the test
cannot mistake a normal pinned item for a completed search result. Each child
uses the evaluator's bounded process job and exact executable. The report records
all six outcomes, elapsed input intervals and any failure reasons. Fixture files
are isolated from the owner profile by the evaluator's mandatory disposable-session
guard. Run this command only through the packaged evaluator in the documented
Sandbox/hosted-CI environment.

This is an automated Win32/MSAA interaction test. It does not substitute for
physical keyboard input, slow third-party providers, search indexing or actual
Explorer shell lifecycle qualification. A report must have the expected source
commit, six passed scenarios, an empty failures array and `fixtureValuesRestored`
set to true before it is counted as evidence. The search probe restores the exact
previous menu/shared settings values after its child processes retire; it does
not replace the previous typing delay with a fixed default.

## Native workspace-session regression

The cumulative evaluator also provides `--preset-regression <absolute-report.json>`.
Nine scenarios operate the real settings dialog and its native combo, Stage,
OK and Cancel controls: every preset is staged/cancelled/reopened and separately
staged/saved/reopened; one policy-locked fixture attempts staging through both
the disabled UI and its command handler. No settings changes may occur during
preview, and Stage must leave the registry unchanged until OK is chosen.

The test reads the actual Current and Proposed list-view cells using bounded
Win32 messages and data-only buffers in the exact evaluator-owned menu process.
It compares displayed effective values after reopening, checks the two retained
modes with both explicit values and inherited defaults, and compares the raw
custom menu, skin, pinned-path, hotkey and search-scope registry values. This
exercises the native adapter and upstream persistence/Cancel paths instead of
repeating the portable model's implementation. Source-bound reports contain the
before, proposed, staged and reopened values for each scenario.

Synthetic values are confined to the disposable profile. The test restores all
original values in its four exact evaluator registry keys after all child
processes have retired. Count evidence only if the report matches the package
source, all nine scenarios pass, `fixtureValuesRestored` is true and the failures
array is empty. The native policy case covers one actual locked setting; the
portable model separately checks denial at every owned field. Physical shell
qualification and other real policy combinations remain required.

## Native accessibility lifecycle regression

The cumulative evaluator provides `--accessibility-regression <absolute-report.json>`.
Six scenarios cover all three menu styles with cascading Programs, using direct
MSAA default actions and native posted-forward-key controls. The actual provider
must expose the popup-menu role and real child entries. The test opens Programs
and Typography, keeps the leaf's `IAccessible` alive, replaces it with Empty
category, and reopens Typography.

Replacing a sibling can destroy the previous popup synchronously inside the
parent's accessibility COM context. The old client must return
`RPC_E_DISCONNECTED` while both parent menus and the new leaf remain usable.
The retired client must stay disconnected after a replacement window is created.
A final native leaf-close action also exercises normal posted-window teardown.
Each complete child process must retire cleanly; fixture values in the four
menu/shared root and Settings keys are restored through the same shared helper
used by search and preset tests.

Count evidence only when the source matches, all six scenarios pass, the failures
array is empty and `fixtureValuesRestored` is true. The automated fixture uses
the hosted runner's English menu labels and does not qualify Narrator, NVDA,
translated/RTL navigation, touch input or a physical Explorer session.

## Native acceptance still required

Use the exact evaluator in a disposable Windows environment. Record OS build,
menu style, font, DPI, source SHA and package manifest. Test typing and immediately
pressing Enter, replacing a path query with a program query, rapidly changing
directories, cached results during slow indexed search, and closing/reopening
during search. Verify that the launched item belongs to the current query.

For workspace presets, compare the Current/Proposed table, stage each choice,
inspect its layout, then exercise OK/save/restart and Cancel/No restoration.
Repeat with a required setting locked by policy: the whole preset must be blocked.
Custom menu entries, pinned source/path, current recent-program mode, skins,
global hotkeys, search scope/tracking and autostart must retain their values.

Repeated open/close and process exit should show stable handle counts. A shell
provider that blocks inside COM can still delay shutdown: the implementation
deliberately waits for live workers before freeing shared state.
