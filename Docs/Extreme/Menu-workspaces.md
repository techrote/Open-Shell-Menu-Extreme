# Workspace presets and responsive search

## Native workspace composition

**Workspace presets** is an additional tab in the existing Start menu settings
window. The original Menu Style tab remains first. Opening or selecting a preset
only previews its proposed values; **Stage preset** edits the current settings
session. **OK** saves. **Cancel**, followed by **No** in the upstream save prompt,
discards that session's changes.

| Preset | Layout | Navigation |
| --- | --- | --- |
| Classic Compact | Single classic column | Cascading programs, search on Tab, numeric recent shortcuts |
| Workshop Two-column | Classic two columns | Visible search, cascading programs, recent entries sorted by name |
| Programs Desk | Wider Windows 7 layout | Folders-first inline program tree, programs open immediately |
| Keyboard Launcher | Windows 7 layout | Search takes focus, shorter typing delay, slower submenu hover |

The Current/Proposed table shows all eighteen values before staging. It includes
menu style, program presentation, folder ordering, search visibility and focus,
typing delay, width/height, hover delay, scrolling and keyboard navigation.
Several Windows 7-specific settings are dormant in classic styles.

A preset does not replace custom menu entries, skin selections, pinned paths,
global hotkeys, search scopes, search tracking or autostart. The existing
recent-program mode and pinned-program source are captured and retained when
the menu style's upstream dynamic defaults change. Those two retained values
become explicit settings when necessary, so they also survive save/restart.

Every required field is checked before any preset value is written.
Registry/group-policy locks or forced defaults block the entire preset. Invalid
or missing upstream settings fail closed. This preserves the existing settings
storage and XML backup format; no parallel profile engine is introduced.

## Search behaviour

**Search typing delay (milliseconds)** appears under the native Search Box
settings. Its default remains **100 ms**, matching upstream behaviour.
Runtime values are constrained to **10–1000 ms**. Pressing Enter flushes pending
text and rebuilds results before activating a selection.

A new query now retires old indexed results immediately under the search data
lock. A completed autocomplete cache is reused only for the same directory.
Slow providers must verify the current request generation before publishing
even an empty result category. Request generations use atomic integers.

Program/settings matching still uses the upstream tokenizer and Windows NLS,
including case/diacritic handling, quoted phrases and the existing token length
limit. Tokens are compiled once per result retrieval. Settings are matched once
and retain the upstream full-cache ordering. The comparison fixture counts work;
it does not predict physical search latency or provider responsiveness.

The search manager also closes both event handles, joins only successfully
created worker threads and gives the exit event priority. Cancellation generations
are invalidated before joining. It does not free shared state beneath a live
worker; an unresponsive third-party COM provider can still delay shutdown.

## Native accessibility lifecycle

Each menu registers its accessibility interface in the standard COM Global
Interface Table and keeps only the registration cookie. Every native
WM_GETOBJECT request resolves and releases a local proxy in the calling COM
context. This matters when a screen-reader default action creates a popup, or
replaces an open sibling, synchronously inside an accessibility object. A proxy
retained from the creation context would be invalid during later UI dispatch.

Teardown invalidates the cookie before notifying observers, disconnects the
menu's existing private COM context and revokes the global registration.
Reentrant requests cannot resolve a menu being destroyed. Item activation
remains immediate; no deferred row index or synthetic key is introduced into
the product action path. The new code uses the existing UI thread and does not
retain a parent window or a separate root-context callback.

The real empty-folder placeholder now reports MSAA's unavailable state. It keeps
its upstream focusability because native selection and folder-background context
operations already allow that row to receive focus.

The evaluator's native accessibility regression checks direct default actions,
a keyboard-opening control, sibling replacement, retained-parent access and
retired-proxy disconnection across all three cascading layouts. Those checks
are separate from physical screen-reader qualification.

## Qualification boundary

The isolated evaluator and exact CI source/artifact identity belong to the
cumulative mission. These source changes and contract fixtures do not prove
physical shell behaviour, accessibility, DPI rendering, policy integration or
owner acceptance. See [the contract fixture guide](../../Tests/Menu/README.md)
for reproducible commands and the required native interaction checks.

Evaluator menu/settings cycles use fresh child processes. The skin probe initializes
the managers once, exercises skin load/reset lifetimes, then closes them once.
These checks do not qualify unloading/reinitializing the full managers inside the
same DLL instance. Upstream `CItemManager::Close` retires icon bitmaps while keeping
its maps, and `Init` reuses those structures; hot reinitialization needs separate
repair and qualification. The mission leaves that broader lifecycle unchanged.
