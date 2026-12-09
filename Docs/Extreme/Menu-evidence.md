# Native menu evidence and causal checks

These observations use source-matched Windows executables, the native
Open-Shell renderer and controls, and real MSAA interfaces. The hosted runner is
Windows Server 2022 Datacenter, build 20348. They establish bounded automated
behaviour in a disposable profile. Narrator/NVDA, translated and RTL menus,
physical input, mixed-monitor DPI and an owner-controlled Explorer session
remain separate qualification requirements.

## Positive native behaviour

Cumulative source
[25acec00588fc0c097c833becb7f141b2188006a](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/25acec00588fc0c097c833becb7f141b2188006a)
passed [Windows run 48197061105](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48197061105).
Its search harness includes the bounded native-edit readiness refinement.

| Check | Observation | What it establishes |
| --- | --- | --- |
| Native search | Six passed; current Beta launched and prior Alpha did not | Enter uses current text across three layouts and program/path replacement |
| Native workspace sessions | Nine passed | Preview, Stage, Cancel/No, OK/reopen, retained settings and actual policy refusal |
| Native capture matrix | 28 views passed | Real menus, native settings, typography and empty-folder cascades rendered |
| Fixture recovery | Search, presets and capture reported restored values | Named disposable registry values survived evaluation |

The workspace cases exercise actual controls and upstream persistence. The
actual policy case locks one setting; the portable model rejects each required
field in turn. Neither substitutes for a full organisation policy matrix.

The actual empty placeholder reports MSAA state 1048581: unavailable, focused
and focusable. Preserving focusability matches upstream selection and folder
background context behaviour; its unavailable flag matches disabled rendering.

## Causal Enter witness

The passing source's search header blob is
47a631665f6eca61cbfc022632b174ad3b4333e6. Isolated negative source
[8bc49d5668f47eecd7f1bc03052b3bd15c2a2522](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/8bc49d5668f47eecd7f1bc03052b3bd15c2a2522)
uses that exact header, is rooted at the earlier passing 916ff95c checkpoint,
and removes only the product's pending-query Enter flush. Its dedicated workflow
does not form part of product qualification.

[Negative run 48196496277](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48196496277)
preserved the native nonzero exit and
[adverse report](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48196496277/artifacts/16234812136).
All six prior Alpha results were visibly focused. All six Enter actions launched
stale Alpha; none launched Beta. Replacement-to-Enter intervals were
62, 31, 31, 15, 31 and 32 ms, within the configured 1000 ms typing delay.
Fixture values restored successfully. These intervals describe test input,
not search latency on a physical machine.

The first witness,
[9541c83f](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/9541c83f3e6f0559d163feaafe8fc40df8a8a97d),
had four conclusive stale activations and two inconclusive Classic two-column
cases because the visible top-level window preceded search-edit readiness.
[Run 48195417344](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48195417344)
remains unchanged. The refined harness waits at most ten seconds for the exact
process-owned visible edit, fails if the process exits or ownership is lost,
and starts the measured replacement/Enter interval only after the original
Alpha focus assertion. Focus, deadline and sentinel assertions were not weakened.

## Accessibility context diagnosis and repair

Direct MSAA default actions originally opened visible submenus whose child
interfaces could not be retrieved. Isolated diagnostic
[aab58227](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/aab582276097b37680aefa34a1118068bd9f4afa)
recorded COM initialization and subsequent native window-object retrieval.
It retained numeric context comparisons without publishing pointer addresses.

In [run 48195880101](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48195880101),
all three direct-default cases created, marshaled and unmarshaled their
accessibility objects with S_OK. Their stored proxies belonged to the parent's
custom COM context. Later normal-UI WM_GETOBJECT called LresultFromObject from
the root UI context and returned 0x8001010E (RPC_E_WRONG_THREAD). All three
fresh-process posted-forward controls created proxies in the UI context and
exposed 15 real children. This ruled out missing fixtures and failed creation.

The first candidate captured the root UI IContextCallback, gave each submenu a
strong reference, and initialized accessibility in that context. Default actions
remained immediate; the requested native item and original popup-start timing
remained intact. No row index, hash or synthetic key was queued into the product
action path. The reference did not retain a parent window.

Microsoft documents [ContextCallback](https://learn.microsoft.com/en-us/windows/win32/api/ctxtcall/nf-ctxtcall-icontextcallback-contextcallback)
as a way to enter a captured context. Its
[C++/WinRT explanation](https://devblogs.microsoft.com/oldnewthing/20230124-00/?p=107746)
illustrates retaining IContextCallback and invoking it after leaving that
context. The
[CoDisconnectContext contract](https://learn.microsoft.com/en-us/windows/win32/api/combaseapi/nf-combaseapi-codisconnectcontext)
explains why interfaces from disconnectable contexts must be used in the
correct context.

The first paired test used the same six-case harness and observed normal
window teardown as well as creation:

| Source / run | Direct MSAA | Posted-forward control | Teardown observations |
| --- | --- | --- | --- |
| [5efdabe1 / 48197042027](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48197042027) | Three failed child-interface retrievals | Three passed | Three mismatched proxies returned wrong-context errors when observed before normal teardown |
| [02746e62 / 48197048963](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48197048963) | Three passed | Three passed | All 12 proxy-access/disconnect observations succeeded in the UI context |

Source review then found another real path: opening a sibling destroys the
prior popup synchronously inside its parent's MSAA call. The second paired test
held Typography's interface, replaced it with Empty category, reopened Typography,
and checked retired clients while both parents stayed live.

| Source / run | External client checks | Context observations |
| --- | --- | --- |
| [7e7782aa / 48198150148](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198150148) | All six passed; old clients disconnected and native children retired | Six of 30 diagnostic proxy-access calls returned RPC_E_WRONG_THREAD during synchronous destruction; all context-disconnect calls themselves returned S_OK |
| [66f676dd / 48198155384](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48198155384) | All six passed; held clients returned RPC_E_DISCONNECTED before and after reopening | All 30 proxy-access/disconnect observations succeeded in their owning UI context |

The second candidate returned to the retained UI context to disconnect and
release the proxy. The observed gap was context ownership; the initialization-only
candidate did not visibly fail to close the menus. Passing and adverse reports
preserve that distinction.

### Selected correction: resolve a local proxy through the GIT

Review identified a further ownership cost in the second candidate: an extra
outer context callback could fail before the stored proxy was released. The
selected implementation avoids retaining that context-bound proxy. It uses the
standard COM Global Interface Table (GIT), registers the successfully unmarshaled
interface, and stores a DWORD cookie. Each WM_GETOBJECT obtains a local
IAccessible valid for the current context and releases it in that context.

Destruction clears the owned cookie before popup-end notification, so reentrant
WM_GETOBJECT cannot resolve a dying menu. It then performs the existing private
context disconnect and revokes the registration. Get and Revoke are serialized
by the menu's UI message thread. No additional root-UI callback, queued item
action, parent-window ownership or concurrency framework is needed.

The same six held-sibling scenarios ran against isolated source
[e1677392](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/e1677392edc8932369a29ff0bfe81739a58586b6).
[Run 48201351615](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48201351615)
passed, and retained its
[native report and API observations](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48201351615/artifacts/16236496578).
The only harness cleanup change added the missing shared-root registry snapshot;
all six interaction and held-interface assertions remained the same.

| GIT observation | Result |
| --- | --- |
| Registration | 30 calls succeeded |
| WM_GETOBJECT lookup and local interface call | 30 succeeded |
| Pre-destruction lookup and local interface call | 30 succeeded |
| Private-context disconnect | 30 succeeded |
| Registration revocation | 30 succeeded |
| Lookup after revocation | All 30 returned E_INVALIDARG |
| Synchronous teardown in a different COM context on the same UI thread | Six succeeded |
| External held-client suite | All six passed; live parents retained, old proxies disconnected and children retired cleanly |
| Fixture recovery | All four named menu/shared registry key values restored |

Microsoft's [IGlobalInterfaceTable remarks](https://learn.microsoft.com/en-us/windows/win32/api/objidl/nn-objidl-iglobalinterfacetable)
explicitly cover context-specific interfaces, as well as apartment-specific
ones. The standard table is a
[thread-safe process-wide implementation](https://learn.microsoft.com/en-us/windows/win32/com/creating-the-global-interface-table).
[Registration](https://learn.microsoft.com/en-us/windows/win32/api/objidl/nf-objidl-iglobalinterfacetable-registerinterfaceinglobal)
accepts a proxy, uses zero as an invalid cookie and requires the registering
apartment to remain alive until revocation; the menu's UI STA satisfies that
lifetime. [Lookup](https://learn.microsoft.com/en-us/windows/win32/api/objidl/nf-objidl-iglobalinterfacetable-getinterfacefromglobal)
returns a caller-owned reference and requires Get/Revoke coordination.
[Revocation](https://learn.microsoft.com/en-us/windows/win32/api/objidl/nf-objidl-iglobalinterfacetable-revokeinterfacefromglobal)
may occur from any apartment. Raymond Chen's
[context-callback failure analysis](https://devblogs.microsoft.com/oldnewthing/20260731-00/?p=112578)
and [GIT follow-up](https://devblogs.microsoft.com/oldnewthing/20260803-00/?p=112582)
explain the additional lifetime failure that this selection avoids.

The GIT methods have a Windows 2000 API floor, so this change does not introduce
the Windows 8.1 minimum of RoGetAgileReference. This is an API compatibility
observation, not a claim that this evaluator was run on older Windows releases.

Diagnostic window properties, trace-file writers and witness workflows remain
on isolated branches. The clean product delta contains the GIT ownership
change and additive native regression. A clean cumulative build must pass the
full source/package/UI gates before its evaluator is distributed.

## Reproduction and remaining qualification

Native commands and assertions are documented in
[Tests/Menu/README.md](../../Tests/Menu/README.md). The accessibility regression
requires the actual popup role, real children, sibling replacement, live-parent
access, permanently disconnected retired proxies and clean process retirement.
It restores exact disposable fixture values.

The portable search contract separately compares upstream tokenizer and Windows
NLS matching behaviour. Its Linux fallback is ASCII-only. Catalogue checks count
tokenization work and do not establish user-visible latency.

The correction preserves the existing private-context callback failure policy
and infinite context-disconnect wait. Setup publishes no usable cookie when
table creation, unmarshaling or registration fails; a partial nonzero cookie is
revoked and the private context is disconnected. Lookup failure returns no
custom provider for that request. Normal retirement clears ownership before
notification and revokes once. These are reviewed error paths; the native
witness does not inject COM infrastructure failures or qualify recovery from a
hung accessibility client. The extra outer callback and permanently retained
context-bound proxy have been removed.

Physical qualification includes keyboard, mouse and touch navigation; Narrator
and NVDA; translated/RTL menus; mixed-DPI monitors; real indexed and slow
third-party search providers; policy/migration combinations; and Explorer
restart/logoff/recovery. Full manager unload/reinitialization inside one DLL
instance remains outside the evaluator's fresh-child model. See
[Menu-workspaces.md](Menu-workspaces.md) for that boundary and preset rules.
