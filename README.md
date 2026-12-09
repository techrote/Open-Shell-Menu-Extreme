# Open-Shell Menu Extreme

A focused Open-Shell fork for configurable classic Windows menus and Explorer settings. The current **DESKTOP-INTERFACE-RENAISSANCE-001** candidate is an unsigned, experimental native evaluator. Its promotion status is **Draft / HOLD** until the documented Windows 11 shell and owner acceptance checks pass.

## Evaluate the fork

Use the source-matched **Open-Shell-Extreme-Evaluator-x64** artifact linked from [the mission pull request](https://github.com/techrote/Open-Shell-Menu-Extreme/pull/2). On Windows 11 x64 with Windows Sandbox already enabled, extract the package and run **Evaluate.cmd**. The native workbench runs in the disposable sandbox; closing the sandbox rolls back its settings and processes. The package contains no installer or updater.

- [Evaluator, reproducible build and rollback](docs/WINDOWS-EVALUATOR.md)
- [Required physical shell qualification](docs/PHYSICAL-SHELL-QUALIFICATION.md)
- [Fork architecture and upstream boundaries](docs/FORK-ARCHITECTURE.md)
- [Engineering evidence and controlled defect witnesses](docs/ENGINEERING-EVIDENCE.md)
- [Appearance controls and future RetroBar contract](docs/extreme-appearance.md)
- [Menu workspaces and search behavior](Docs/Extreme/Menu-workspaces.md)

## Native appearance families

| Family | Character | Colourways | Authored default |
|---|---|---|---|
| Workshop | Warm classic surfaces, crisp borders and restrained gradients | Cobalt, Olive, Oxblood | Tahoma 9 pt, compact |
| Foundry | Industrial dark surfaces, subtle brushed texture and metal accents | Copper, Patina, Graphite | Segoe UI 10 pt, compact |
| Slate | Quiet modern composition with flat surfaces and generous spacing | Blue, Stone, Dusk | Segoe UI 10 pt, comfortable |

Each family uses the upstream native skin engine and supports classic single-column, classic two-column and Windows 7 menu styles. Colour, typography, spacing, texture, gradients, borders and system-colour fallback remain independently configurable. Seven authored DPI sets cover 96–240 DPI.

The opt-in **Workspace presets** tab previews Current and Proposed values before staging Classic Compact, Workshop Two-column, Programs Desk or Keyboard Launcher. Existing menu customization, pins, skin choices and search scope stay under the user's control. Search retains upstream matching and ranking while preparing each query once and invalidating stale results.

The native workbench resizes, reflows its controls and scrolls to keep keyboard focus visible on smaller viewports. The native Explorer settings editor is available inside that same isolated workbench. Explorer extension installation, toolbar injection and Windows 11 shell lifecycle behavior require the separate snapshot-VM protocol.

## Evidence discipline

Build receipts bind binaries, skins, scripts and documents to a full source commit and tree. CI retains native loader results, actual window captures and interaction reports, including failures. Compilation, automated native execution, physical shell qualification and owner acceptance are recorded separately. The workflow never publishes a release or modifies the owner's installed shell.

The future RetroBar appearance interface is a versioned data contract. This repository does not write to or modify RetroBar Extreme.

---

## Upstream project and attribution

The upstream project documentation follows. Its release/download links describe upstream Open-Shell; the fork candidate uses the evaluator route above.

<a href="#"><img src=/Src/Setup/OpenShell.ico width="80" align="left"/></a>


# Open-Shell

A collection of utilities bringing back classic features to Windows.

*Originally* **[Classic Shell](http://www.classicshell.net)** *by [Ivo Beltchev](https://sourceforge.net/u/ibeltchev/profile/)*

[![GitHub Release](https://img.shields.io/github/release/Open-Shell/Open-Shell-Menu.svg?style=flat-square)](https://github.com/Open-Shell/Open-Shell-Menu/releases/latest)&nbsp;&nbsp;[![GitHub Pre-Release](https://img.shields.io/github/release/Open-Shell/Open-Shell-Menu/all.svg?style=flat-square)](https://github.com/Open-Shell/Open-Shell-Menu/releases)&nbsp;&nbsp;[![Build](https://github.com/Open-Shell/Open-Shell-Menu/actions/workflows/build.yml/badge.svg)](https://github.com/Open-Shell/Open-Shell-Menu/actions/workflows/build.yml)&nbsp;&nbsp;[![Build status](https://img.shields.io/appveyor/build/passionate-coder/Open-Shell-Menu?logo=appveyor&style=flat-square)](https://ci.appveyor.com/project/passionate-coder/open-shell-menu/branch/master)&nbsp;&nbsp;[![GitQ](https://img.shields.io/badge/gitq-discussions-1577fa?style=flat-square)](https://gitq.com/passionate-coder/Classic-Start)&nbsp;&nbsp;[![Gitter chat](https://img.shields.io/gitter/room/badges/shields.svg?color=lightseagreen&logo=gitter&style=flat-square)](https://gitter.im/open-shell/Lobby)&nbsp;&nbsp;[![Discord](https://img.shields.io/discord/757701054782636082?color=mediumslateblue&label=Discord&logo=discord&logoColor=white&style=flat-square)](https://discord.gg/7H6arr5)

[Open-Shell Homepage](https://open-shell.github.io/Open-Shell-Menu)  

### Features
- Classic style Start menu for Windows 7, 8, 8.1, 10, and 11
- Toolbar for Windows Explorer
- Explorer status bar with file size and disk space
- Classic copy UI (Windows 7 only)
- Title bar and status bar for Internet Explorer

### Download
You can find the latest stable version here:

[![GitHub All Releases](https://img.shields.io/github/downloads/Open-Shell/Open-Shell-Menu/total?style=for-the-badge&color=4bc2ee&logo=github)](https://github.com/Open-Shell/Open-Shell-Menu/releases/latest)

> [!IMPORTANT]
> #### Windows for ARM compatibility
> Open-Shell is compatible with Windows for ARM since version [4.4.196](https://github.com/Open-Shell/Open-Shell-Menu/releases/tag/v4.4.196).
>
> If you install older one on a Windows for ARM installation (ex. using Parallels Desktop on an Apple Silicon Mac), you will no longer be able to log into your account the next time you reboot. Please refrain from installing Open-Shell on Windows for ARM.

### Code signing
Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/)

### Temporary Translation/Language Solution
1. Download [language DLL](https://coddec.github.io/Classic-Shell/www.classicshell.net/translations/index.html)  
2. Place it either in the Open-Shell's __install folder__ or in the `%ALLUSERSPROFILE%\OpenShell\Languages` folder

----

*For archival reasons, we have a mirror of `www.classicshell.net` [here](https://coddec.github.io/Classic-Shell/www.classicshell.net/).*

[How To Skin a Start Menu](https://coddec.github.io/Classic-Shell/www.classicshell.net/tutorials/skintutorial.html)  
[Classic Shell: Custom Start Buttons](https://coddec.github.io/Classic-Shell/www.classicshell.net/tutorials/buttontutorial.html)  
[Questions? Ask on the Discussions section](https://github.com/Open-Shell/Open-Shell-Menu/discussions) or on [Discord](https://discord.gg/7H6arr5)  
[Submit a bug report/feature request](https://github.com/Open-Shell/Open-Shell-Menu/issues)
