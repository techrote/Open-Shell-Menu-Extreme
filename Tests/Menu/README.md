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
