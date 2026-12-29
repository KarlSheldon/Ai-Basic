# ABasiC 1.0 Native Amiga IDE Guide

Launching `ABasiC` with no CLI arguments (or double-clicking the Workbench icon) opens the native **RTG or AGA** ABasiC IDE.

## Display Selection

- **AUTO** (default): opens a **CyberGraphX RTG** screen (640×480, 32/24/16-bit) when `cybergraphics.library` v40+ is installed; otherwise opens a native **AGA** screen (640×256, 8-bit 256 colors).
- Override from CLI: `ABasiC --rtg` or `ABasiC --aga`, optionally `--width W --height H --depth D`.
- Override from Workbench: edit `ABasiC.info` tooltypes (`DISPLAY`, `WIDTH`, `HEIGHT`, `DEPTH`).

## Screen Layout

1. **Top Toolbar**: `New`, `Open`, `Save`, `Run F5`, `Step`, `Stop`, `Vars`, `Out`, `Mode` (RTG/AGA pref), `Theme`, `Help`.
2. **Code Editor Pane**: Line-numbered editor with syntax highlighting (keywords, strings, numbers, comments), red breakpoint markers in the left gutter, and yellow error-line highlight.
3. **Immediate / Console Pane**: Direct ABasiC command prompt (`>`) accepting `LIST`, `RUN`, `PRINT`, `TRON`/`TROFF`, `LOAD`/`SAVE`, `DIR`, `CHDIR`, `HELP`, and showing program output.
4. **Status Bar**: Filename (`*` if modified), cursor line/total lines, `68060/FPU`, active screen mode (`RTG 640x480x32` or `AGA 640x256x8`), and state (`READY`/`PAUSED`).

## Keyboard Shortcuts

| Key | Action |
|---|---|
| `F1` | Built-in Quick Reference |
| `F2` / `Tab` | Switch focus between Editor and Console |
| `F5` | Run current program |
| `F6` | Variable Watch dialog |
| `F8` | Single-step execution |
| `F9` | Toggle breakpoint on current line |
| `F10` | Toggle Graphics Output screen |
| `Ctrl-F` | Find text |
| `Ctrl-S` | Save current file |
| `Ctrl-Q` | Quit IDE |
| `Esc` | Close active dialog / return from Graphics Output |

## Themes

Click `Theme` on the toolbar to cycle between:
1. **Classic ABasiC Blue** (1985 Amiga homage)
2. **Workbench 3.1 Grey**
3. **Modern Dark Slate**
