# Extreme native appearance

This experimental collection adds three Open-Shell skin families and nine colourways. Each family builds as both a resource-only **.skin** for Classic, Classic with two columns and All Programs, and a **.skin7** for Windows 7 style. It uses the existing upstream skin parser, drawing code and Skin settings panel. No upstream skin is replaced and no default production skin is changed.

The evaluator package and its evidence determine whether a particular source revision compiled and loaded on Windows. Generated assets and numerical checks do not establish owner acceptance. Daily-shell installation remains behind the mission's Windows recovery qualification gate.

## The collection

| Family | Colourways | Composition and defaults |
|---|---|---|
| **Extreme Workshop** | Cobalt, Olive, Oxblood | Warm light panels, a small raised frame, compact 9 pt Tahoma and restrained dark selections. |
| **Extreme Foundry** | Copper, Patina, Graphite | Dark machined panels, a narrow signal rail, bounded brushed texture, compact 10 pt Segoe UI and pale selections with dark text. |
| **Extreme Slate** | Blue, Stone, Dusk | Quiet neutral panels, a flat outline, comfortable spacing and 10 pt Segoe UI. Texture and gradient start disabled. |

All artwork is generated from original formulas in [the authoring core](../tools/extreme_skins_core.mjs), with palettes in [the catalog](../Src/Skins/Extreme/catalog.json). No downloaded images or redistributed font files are required. Tahoma and Segoe UI are requested as installed GDI font families; Windows may substitute a missing family. That substitution must be checked on the evaluation machine.

The authoring contract requires at least 4.5:1 nominal contrast for ordinary text on both columns, new-program highlights and selected text on the selected background. The catalog records sRGB hex colours. This is a numerical palette check, not a guarantee about arbitrary user colour overrides, ClearType, every texture pixel, unusual display calibration or accessibility conformance. The custom colour controls remain available.

## Native controls

Choose a family and its **Variation** in the existing Skin tab. **Show all settings** exposes the upstream settings groups; the collection does not hide menu, search or Explorer controls.

| Control | Effect | Boundary |
|---|---|---|
| Menu density | Compact, Comfortable or Roomy text/icon padding. | Row height still accounts for the actual font and icon; spacing uses native DPI scaling. |
| Text size | 9, 10 or 12 pt. | Separate from density and Windows DPI. |
| Installed font family | Optional family-name override. | Does not install, download or privately load a font. |
| Large program icons | Uses the upstream large-icon main-menu path. | Other menu-layout controls retain their upstream meaning. |
| Heavier frame | Selects a wider authored frame. | Per-DPI integer assets prevent fractional slice-size mismatches. |
| Subtle surface texture | Enables one low-amplitude tiled pattern. | At most one pattern is used; its alpha is bounded at 12/255. |
| Soft surface gradients | Adds a mild surface/selection transition. | No blur, glass, animated background or external wallpaper dependency. |
| Main surface / Second column | Independent panel colours. | Unchecked controls inherit the selected colourway. |
| Menu text / Disabled text / Selected text | Independent semantic text colours. | Native colour masks compose simultaneous overrides. Disabled text controls unselected unavailable rows; selected unavailable rows use Selected text for contrast. |
| Selection and rail | Selection, hover and Foundry rail colour. | Selected foreground remains independently editable. |
| Frame and separators / New program highlight | Border and new-item treatment. | Existing menu functionality and state ownership remain upstream. |
| Use Windows system colours | System menu, text, selection and search colours; disables texture and gradients. | Explicit fallback, not a new automatic OS contrast-theme detector. |

An option value is saved by the existing per-layout skin settings. There is no new settings database. Existing Settings XML backup/restore remains the complete upstream configuration mechanism; the proposed appearance contract below is not a full backup.

The three main layouts can keep separate skins and options. Switching the layout therefore need not preserve the appearance choices of another layout, which is existing Open-Shell behavior.

## Native asset and DPI contract

Generated bitmap sets cover **96, 120, 144, 168, 192, 216 and 240 DPI**. Each set is authored directly at its integer target dimensions. Main-panel slices, split selections, menu chevrons, separators, pager buttons and scrollbar states use the upstream native resource formats. Panel textures are tiled rather than stretched into long streaks.

A subtle source-level hazard is rounding a whole bitmap independently of its slices. At 125% and 175%, rounding three slices separately can produce a different total. The generator derives bitmap extents from the **sum of the rounded slices**, and the authoring tests check every family, colourway, menu layout, DPI, border and gradient combination. The actual Windows probe separately exercises the native parser/resource loader.

Split-selection atlases contain two independently painted halves and three vertical states: normal, hot and pressed. The upstream renderer uses the first two states for ordinary split menu items and all three for the shutdown button. The ordinary normal state is transparent, preserving the underlying panel and its normal foreground; the shutdown normal state stays opaque because its foreground uses the selected-text colour. Separate flat and gradient atlases make the gradient control effective for these items too. Windows system-colour mode selects the flat resource and uses the exact system highlight colour in the hot-state body. This changes authored resources, not the upstream painting or shutdown behavior.

The search-icon atlas deliberately retains the upstream fixed layout: five 16 px cells on its first row and four 20 px cells on its second row. This is required by [MenuPaint.cpp](../Src/StartMenu/StartMenuDLL/MenuPaint.cpp); blindly multiplying the atlas by DPI would select the wrong image region. These resource rules do not claim that every upstream control has full per-monitor DPI behavior.

Mixed-DPI monitor moves, RTL, text scaling independent of display scaling, screen-reader use and high-contrast theme transitions still require explicit Windows observations. Upstream menu-shadow behavior is not expanded by these skins; the collection's rectangular opaque panels have shadow disabled.

## Native loader corrections and regression evidence

The native evaluator calls the real **MenuSkin::LoadMenuSkin** path with resource loading. For the three Extreme families, its positive matrix contains 480 resource, palette, variation, option and DPI assertions. A separate 1,344-call load/reset exercise warms the complete family/style/variation/DPI matrix, then repeats it three times; it samples GDI objects only after each skin has been reset and destroyed. This separates initial item-manager icon caching from sustained growth.

A separate 252-load split-state matrix covers all three families, four native skin types, seven authored DPIs, and flat, gradient and forced system-colour options. It checks 1,197 loaded item bitmaps and 3,591 state regions for extents, slice geometry, premultiplied transparency, opaque selected states, vertical flatness or gradient, and the system highlight colour. A failure contributes to the native probe's nonzero exit status. Static menu captures alone do not cover all these states; the loader checks do not invoke a shutdown action.

Two upstream loader defects were first reproduced in a native Windows witness and then corrected:

- The cache identity omitted the requested menu style and resource-loading flags. Reusing one object could return Classic-one-column data for Classic-two-column or All Programs, or return metadata without resources for a resource-loading request. The identity now includes both inputs; matching requests retain the existing cache behavior.
- If a mask bitmap failed to load after its base bitmap had loaded, the unowned base bitmap was lost on the error return. That failure path now releases it before returning.

The negative-resource regression copies a compiled skin to a fresh GUID-named fixture inside the disposable evaluator, patches only the copied SKIN text to request an existing base bitmap and an absent mask, and makes 64 measured native failure attempts after one warmup. It checks the actual missing-mask error, GDI change and deletion of the fresh fixture. The original six compiled skins are never modified, and no broken skin is shipped.

| Native witness | Before correction | After correction |
|---|---:|---:|
| Reused-object style/metadata/resource cases | 24 failures in 54 | 0 failures in 54 |
| Missing-mask failure cases | 64 expected failures | 64 expected failures |
| GDI change during those 64 failure attempts | +64 objects | 0 objects |
| Successful-load matrix after warmup | 260 / 260 / 260 / 260 | 260 / 260 / 260 / 260 |
| GDI objects after closing managers | 108 | 43 |
| Fresh negative fixture deleted | Yes | Yes |

The before-correction source is [d1e0ca00](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/d1e0ca00ab4052326491591645edf252b2dba0fb), [native run 48191547082](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48191547082), artifact **16232291431**. The corrected source is [2e42c693](https://github.com/techrote/Open-Shell-Menu-Extreme/commit/2e42c6938500cf23f0024e8844de156a03285e0b), [native run 48192524816](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48192524816), artifact **16230774130**. The second run also passed the original 19 native capture scenarios. These historical diagnostic branches contain a temporary branch-only workflow; that workflow is excluded from the integrated feature.

These are observations from a Windows Server 2022 hosted runner, not normative handle counts for every Windows installation. The runtime gate allows four objects per measured round for background activity and fails growth beyond that allowance in every repeated round. It is a bounded regression check; physical shell startup, long-running operation, graphics-driver behavior and owner acceptance remain separate qualifications. Each final evaluator must supply evidence whose source ID matches its own build.

### Retained upstream resource coverage

The original 16 resource files remain available with their native layout scopes. The named loader accepts an extensionless skin name and selects **.skin7** only for Windows 7 style; Classic one column, Classic two columns and All Programs use **.skin**.

| Retained resources | Supported contexts |
|---|---|
| Classic Skin.skin; Full Glass.skin; Immersive.skin; Metro.skin; Smoked Glass.skin; Windows Aero.skin; Windows Basic.skin; Windows 8.skin; Windows XP Luna.skin | Classic one column, Classic two columns, All Programs |
| Classic Skin.skin7; Immersive.skin7; Metallic.skin7; Metro.skin7; Midnight.skin7; Windows Aero.skin7; Windows 8.skin7 | Windows 7 style |
| Built-in default, separate from those 16 files and from Classic Skin | SKIN resource 1 for Classic one column, Classic two columns and All Programs; resource 2 for Windows 7 style |

The 480 positive contracts and 1,344 repeated loads above exercise the Extreme families. An additional [native upstream compatibility witness](ENGINEERING-EVIDENCE.md#retained-upstream-resource-compatibility) passed 758 calls over the 34 supported disk-file/layout pairs and four built-in contexts at 96, 144 and 192 DPI. It covers defaults, all three native Luna variations (**Blue**, **Olive green**, **Silver**), recorded fresh/reused resource equivalence and bounded GDI lifetime. The other 30 file/layout combinations are inapplicable to that file, not failed loads.

The witness uses a diagnostic DLL built from the unchanged loader/parser at source **2304b86b**, plus an observer, with the exact delivered original skin bytes and matching built-in SKIN text. It is not execution of the delivered DLL binary. Its passing [corrected run 48219781236](https://github.com/techrote/Open-Shell-Menu-Extreme/actions/runs/48219781236) establishes this bounded resource coverage; it does not qualify every upstream option, full visual appearance, physical DPI changes, installed shell behavior or arbitrary third-party skins. The existing Extreme checks remain separate.

## Reproducible developer build

The owner receives the source-matched Windows evaluator artifact. These commands document the developer and CI build route, not a request that the owner compile the project.

Requirements: Node.js 20 or later; Visual Studio 2022 with the C++ resource compiler/linker and Windows SDK; the mission's ordinary native solution build prerequisites. The safe evaluator build script invokes the same generation and aggregate project.

From the repository root in an x86-capable Visual Studio developer shell:

~~~powershell
node --test tests/extreme_skins.test.mjs
node tools/generate_extreme_skins.mjs
node tools/generate_extreme_skins.mjs --check
msbuild Src\Skins\Extreme\generated\ExtremeSkins.proj /m:1 /p:Configuration=Resource /p:Platform=Win32
~~~

The generator writes only **Src/Skins/Extreme/generated/** unless an explicit output directory is provided. It performs no registry writes, shell registration, downloads, installers or font installation. Generated files are deliberately ignored by Git: the committed catalog and generator are their complete source. **generated-hashes.json** binds every generated resource to SHA-256; **generated-inventory.json** records names, colourways, palette values and nominal contrast ratios.

The aggregate project reuses upstream **Skin.props** and writes the six compiled skin files to **build/bin/Skins/**. Resource-only Win32 skin DLLs are loaded as data resources by the x64 application, following the upstream skin convention. Their filenames are:

- Extreme Workshop.skin and Extreme Workshop.skin7
- Extreme Foundry.skin and Extreme Foundry.skin7
- Extreme Slate.skin and Extreme Slate.skin7

Ordinary upstream skin projects and the main solution are unchanged by this collection. The mission's build pipeline explicitly includes the new aggregate.

## Appearance exchange proposal

[appearance-v1.schema.json](contracts/appearance-v1.schema.json) and [the example document](contracts/appearance-v1.example.json) define a **data-only v1 proposal** for future appearance exchange. This mission does not add a RetroBar importer, a filesystem watcher, a synchronization service or any write to RetroBar. It does not turn an appearance file into executable instructions.

The proposed exchange document records semantic sRGB colours, a named family/colourway, requested font family and point size, density, border weight, texture intent and gradient preference. It defines no fields for commands, registry paths, executables, installation targets, network URLs, font binaries or ambient machine-specific paths. Names and extension strings remain inert metadata. Future consumers must impose a 64 KiB input limit and use the bundled schema without fetching remote references. They must reject unknown versions and unsupported family/texture choices, retain the previous configuration on failure, preview the resolved mapping and require an explicit apply action. Extensions are bounded metadata, never instructions.

**Native colour order is different:** the exchange uses **#RRGGBB**. Open-Shell's serialized **OPTION_COLOR** value is a **BBGGRR COLORREF**, without '#'. For example, exchange '#123456' corresponds to native '563412'. The generator and tests enforce this conversion. An exchange consumer must not paste sRGB hex into SkinOptions without converting it.

### Font units and resolved appearance

**typography.menuSizePt is a point size.** A future WPF consumer must convert it to device-independent units with **FontSize = menuSizePt × 96 / 72**. The supported sizes map as follows:

| Contract point size | WPF FontSize in device-independent units |
|---|---|
| 9 pt | 12 |
| 10 pt | 13.333... |
| 12 pt | 16 |

Microsoft documents an unqualified WPF [Control.FontSize](https://learn.microsoft.com/en-us/dotnet/api/system.windows.controls.control.fontsize) in units of 1/96 inch and a point as 96/72 of those units. Copying the integer 10 into WPF FontSize would therefore change the intended size.

For a new Win32 font adapter using MM_TEXT, Microsoft's [CreateFontW reference](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-createfontw) gives the reference character-height conversion **-MulDiv(menuSizePt, dpi, 72)**. Negative height requests the character height rather than the complete cell height. This is a unit contract, not a claim that the existing Open-Shell loader calls that formula: [MenuSkin::LoadSkinFont](../Src/StartMenu/StartMenuDLL/SkinManager.cpp) retains upstream scaling followed by integer truncation. With this collection's negative point-size declarations, 10 pt at 120 DPI currently requests -16 logical pixels, while the rounded reference formula yields -17. The mission preserves that behavior. Actual font substitution, metrics, text scaling and rasterization require native preview; matching nominal points does not guarantee identical glyph bounds in GDI and WPF.

Schema validity is separate from an adapter's ability to apply a font. The schema bounds a family label at 64 Unicode characters, but the same CreateFontW reference limits a face name to 32 characters including its terminator. A future consumer targeting this native path must validate a nonempty installed face of at most 31 UTF-16 code units and report the resolved face; it must reject an unrepresentable request or obtain an explicit choice of a supported installed alias. It must not silently truncate a schema-valid label. The schema is not a promise that every accepted family label is available or representable on every consumer.

At the inspected RetroBar revision, FontOverrideSize and ClockFontSize are separate settings measured at 100% scale. [TaskbarTextStyler.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/TaskbarTextStyler.cs) applies its taskbar scale, pixel-text mode, rounding and clock overrides afterward. The point-to-DIP conversion is therefore only the nominal input; a future adapter must preserve or explicitly review those independent settings and preview the resulting text. [BundledFonts.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/BundledFonts.cs) can resolve names to fonts embedded in RetroBar. Such a name is not evidence of an installed GDI face and cannot be exported as an available Open-Shell font without checking it.

The v1 document describes a static appearance. It does not encode the live **Use Windows system colours** preference. A future exporter must identify any explicitly chosen resolved snapshot, or reject that unsupported intent; it must not silently replace system-colour following with fixed values. The density token **touch** maps to the native **Roomy** choice; it does not claim a qualified physical touch-target size.

### Native option mapping for a future adapter

The existing SkinOptions serialization is newline-separated **NAME=value**. Optional colour/font values are enabled by their presence; omit a colour key to inherit the colourway, rather than writing zero as an unchecked value. Zero is a real black colour. Radio groups must enable one member and clear the other members explicitly.

| Contract field | Existing native keys |
|---|---|
| density: compact / comfortable / touch | DENSITY_COMPACT / DENSITY_COMFORTABLE / DENSITY_TOUCH |
| typography.menuSizePt: 9 / 10 / 12 | TYPE_SMALL / TYPE_MEDIUM / TYPE_LARGE |
| typography.menuFamily | FONT_FACE |
| borderWeight: heavy / thin | HEAVY_BORDER=1 / HEAVY_BORDER=0 |
| texture: none / supported family texture | TEXTURE=0 / TEXTURE=1 |
| gradients | GRADIENTS=0 or GRADIENTS=1 |
| colors.surface / secondary | COLOR_SURFACE / COLOR_SECONDARY |
| colors.text / muted | COLOR_TEXT / COLOR_MUTED |
| colors.accent / accentText | COLOR_ACCENT / COLOR_ACCENTTEXT |
| colors.border / newSurface | COLOR_BORDER / COLOR_NEWSURFACE |

The colour keys require the BBGGRR conversion above. Family texture choices remain bounded by the schema; this mapping grants no external image or font-loading capability.

A future Open-Shell adapter must resolve family and colourway through this fixed catalog, not derive a filename from arbitrary input:

| Contract family | Native skin value, without extension | Contract colourway to native Variation label |
|---|---|---|
| workshop | Extreme Workshop | cobalt → Cobalt; olive → Olive; oxblood → Oxblood |
| foundry | Extreme Foundry | copper → Copper; patina → Patina; graphite → Graphite |
| slate | Extreme Slate | blue → Blue; stone → Stone; dusk → Dusk |

The document contains no layout field. The consumer must show the target layout scope separately and preserve MenuStyle unless the user separately changes it. The current [SettingsUI.cpp](../Src/StartMenu/StartMenuDLL/SettingsUI.cpp) settings are:

| Explicit target | Skin value | Variation label | Native option string |
|---|---|---|---|
| Classic, one column | SkinC1 | SkinVariationC1 | SkinOptionsC1 |
| Classic, two columns | SkinC2 | SkinVariationC2 | SkinOptionsC2 |
| Windows 7 style | SkinW7 | SkinVariationW7 | SkinOptionsW7 |
| Separate All Programs menu | SkinA | SkinVariationA | SkinOptionsA |

The loader selects .skin7 for Windows 7 style and .skin for the other three targets. A proposal for one target must not rewrite the other targets implicitly. The legacy Skin1/Skin2 keys are migration inputs, not the current application targets.

All eight colors fields are required in v1. They are the explicit base colours to apply, even when they differ from the named colourway; family/colourway select the authored resource composition and inherited details. The consumer must not discard those colour values merely because a colourway name exists. They are not sampled final pixels after texture, gradients or text rasterization.

For a static v1 import, include **SYSTEM_COLORS=0** in the proposed native option state and its visible change list. Otherwise an existing SYSTEM_COLORS=1 disables the colour, texture and gradient options in [ComputeOptionStates](../Src/StartMenu/StartMenuDLL/SkinManager.cpp), so the imported values could have no visible effect. If replacing live system-colour following with the static document is not accepted, reject that application rather than report success. Preserve unrelated options, including LARGE_ICONS, and the existing search, program and layout settings; v1 does not represent them. These remain requirements for a future adapter, with no new settings writer in this mission.

### Proposed consumer transaction

A future consumer should validate a size-bounded document against its bundled schema, resolve supported values and installed fonts, then show a preview and a property-by-property proposed change list. Preview and cancellation must leave active settings unchanged. Applying requires a separate explicit user action and a saved copy of the affected settings. A partial write or validation failure must restore that saved state and retain the prior working appearance. These are requirements for a future adapter, not implemented cross-module behavior in this fork.

The provided example was independently checked with a Draft 2020-12 validator. Negative cases cover unknown version, incompatible family/colourway/texture, an invalid colour representation, font paths, unsupported font size, executable-command fields, nested extensions and excessive extension keys. Runtime input limits and rollback behavior still belong to the future consumer.

Unknown fields outside the schema's bounded extensions object are validation errors. A known semantic field that the selected consumer or base theme cannot represent is a capability mismatch: retain its value in the proposed mapping report, show the unsupported effect, and reject the application unless an explicitly reviewed partial mapping is accepted. Retaining metadata does not mean the appearance was applied.

The following mapping is an investigated proposal, not a shipped cross-module feature:

| Semantic data | Open-Shell application | Possible RetroBar mapping |
|---|---|---|
| surface / secondary | Main panel / second panel | bar.background / tray.background |
| text | Menu text | button.foreground and clock.foreground |
| accent / accentText | Selection / selected text | buttonActive.background / buttonActive.foreground |
| border | Frame and separators | bar.border and button.border where supported by the base theme |
| typography | Installed GDI family, point size | Separate WPF application font settings; not a Style.json palette entry |
| density / border weight | Native padding and frame assets | Explicitly reviewed taskbar layout and border factors; no one-to-one pixel conversion |
| texture intent | One authored bounded menu pattern | Future adapter-selected texture; no transfer of an arbitrary external image path |

The inspected RetroBar **Classic** map shares ButtonFace for the bar, tray and Start-button background, and it has no independent tray.background or buttonActive.foreground target. Watercolor and Modern expose more separate targets, and the actual theme can still omit a resource key. Consequently, the table does not promise independent secondary-panel or selected-text colours on every RetroBar theme. A future adapter must report these conflicts in its preview rather than invent a missing brush or silently claim full equivalence. The three Open-Shell family IDs do not select a RetroBar base theme.

Read-only RetroBar reference inspected at [938b4eed9b3622ab1436a36f6268e5fd77552185](https://github.com/techrote/RetroBar-Extreme/tree/938b4eed9b3622ab1436a36f6268e5fd77552185): [StyleMap.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/StyleMap.cs), [StyleDocument.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/StyleDocument.cs), and [StyleDocument.Borders.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/StyleDocument.Borders.cs). The current RetroBar style layer stores per-part brushes, 12 colour palette slots, 20 texture palette slots and border factors; its layout/font settings are separate. Its actual native/WPF dimensions and the chosen base theme must remain authoritative. No RetroBar source was modified.

## Evaluation and recovery

For each exact evaluator build, capture the actual native menu for all three families and all three main layouts, ordinary and search modes, a long submenu, and a selected/disabled item. Record the colourway, density, font and DPI with each capture. Repeat representative captures at 125%, 150% and 200%; inspect actual glyph rendering, clipping, borders and icon alignment. A resource-load PASS alone is not a visual PASS.

In the disposable evaluator, changing a skin affects only that evaluation session's settings. Returning to an upstream skin or restoring the session's Settings XML is the appearance rollback. Discarding the Windows Sandbox discards its settings. Installation, Explorer injection, login, crash, uninstall and stock-shell restoration remain separate physical shell gates in the mission's evaluation guide.

Do not copy the evaluator's generated settings into the owner's daily Open-Shell instance or start its shell components on the host as part of theme testing.

