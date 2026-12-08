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
| Menu text / Disabled text / Selected text | Independent semantic text colours. | Native colour masks compose simultaneous overrides. |
| Selection and rail | Selection, hover and Foundry rail colour. | Selected foreground remains independently editable. |
| Frame and separators / New program highlight | Border and new-item treatment. | Existing menu functionality and state ownership remain upstream. |
| Use Windows system colours | System menu, text, selection and search colours; disables texture and gradients. | Explicit fallback, not a new automatic OS contrast-theme detector. |

An option value is saved by the existing per-layout skin settings. There is no new settings database. Existing Settings XML backup/restore remains the complete upstream configuration mechanism; the proposed appearance contract below is not a full backup.

The three main layouts can keep separate skins and options. Switching the layout therefore need not preserve the appearance choices of another layout, which is existing Open-Shell behavior.

## Native asset and DPI contract

Generated bitmap sets cover **96, 120, 144, 168, 192, 216 and 240 DPI**. Each set is authored directly at its integer target dimensions. Main-panel slices, split selections, menu chevrons, separators, pager buttons and scrollbar states use the upstream native resource formats. Panel textures are tiled rather than stretched into long streaks.

A subtle source-level hazard is rounding a whole bitmap independently of its slices. At 125% and 175%, rounding three slices separately can produce a different total. The generator derives bitmap extents from the **sum of the rounded slices**, and the authoring tests check every family, colourway, menu layout, DPI, border and gradient combination. The actual Windows probe separately exercises the native parser/resource loader.

The search-icon atlas deliberately retains the upstream fixed layout: five 16 px cells on its first row and four 20 px cells on its second row. This is required by [MenuPaint.cpp](../Src/StartMenu/StartMenuDLL/MenuPaint.cpp); blindly multiplying the atlas by DPI would select the wrong image region. These resource rules do not claim that every upstream control has full per-monitor DPI behavior.

Mixed-DPI monitor moves, RTL, text scaling independent of display scaling, screen-reader use and high-contrast theme transitions still require explicit Windows observations. Upstream menu-shadow behavior is not expanded by these skins; the collection's rectangular opaque panels have shadow disabled.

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

The proposed exchange document records semantic sRGB colours, a named family/colourway, requested font family and point size, density, border weight, texture intent and gradient preference. It carries no commands, registry paths, executables, installation targets, network URLs, font binaries or ambient machine-specific paths. Future consumers must impose a 64 KiB input limit and use the bundled schema without fetching remote references. They must reject unknown versions and unsupported family/texture choices, retain the previous configuration on failure, preview the resolved mapping and require an explicit apply action. Extensions are bounded metadata, never instructions.

**Native colour order is different:** the exchange uses **#RRGGBB**. Open-Shell's serialized **OPTION_COLOR** value is a **BBGGRR COLORREF**, without '#'. For example, exchange '#123456' corresponds to native '563412'. The generator and tests enforce this conversion. An exchange consumer must not paste sRGB hex into SkinOptions without converting it.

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

Read-only RetroBar reference inspected at [938b4eed9b3622ab1436a36f6268e5fd77552185](https://github.com/techrote/RetroBar-Extreme/tree/938b4eed9b3622ab1436a36f6268e5fd77552185): [StyleMap.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/StyleMap.cs), [StyleDocument.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/StyleDocument.cs), and [StyleDocument.Borders.cs](https://github.com/techrote/RetroBar-Extreme/blob/938b4eed9b3622ab1436a36f6268e5fd77552185/RetroBar/Utilities/StyleDocument.Borders.cs). The current RetroBar style layer stores per-part brushes, 12 colour palette slots, 20 texture palette slots and border factors; its layout/font settings are separate. Its actual native/WPF dimensions and the chosen base theme must remain authoritative. No RetroBar source was modified.

## Evaluation and recovery

For each exact evaluator build, capture the actual native menu for all three families and all three main layouts, ordinary and search modes, a long submenu, and a selected/disabled item. Record the colourway, density, font and DPI with each capture. Repeat representative captures at 125%, 150% and 200%; inspect actual glyph rendering, clipping, borders and icon alignment. A resource-load PASS alone is not a visual PASS.

In the disposable evaluator, changing a skin affects only that evaluation session's settings. Returning to an upstream skin or restoring the session's Settings XML is the appearance rollback. Discarding the Windows Sandbox discards its settings. Installation, Explorer injection, login, crash, uninstall and stock-shell restoration remain separate physical shell gates in the mission's evaluation guide.

Do not copy the evaluator's generated settings into the owner's daily Open-Shell instance or start its shell components on the host as part of theme testing.
