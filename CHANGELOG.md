# Changelog

## v0.9.104 — 2026-12-26

### Added
- **Unrecognized engine reports:** when the overlay or setup finds a UFC 6 engine it does not recognize (for example after a PORTHEON or KytyPS5-UFC6 update), it tells parsectagon.cc once, so the developer hears about it right away instead of waiting for people to report that the overlay broke. Only the program's file name, size, file version and SHA-256, the overlay version and which controller functions were found are sent: no folders, names or accounts. Each engine is sent once per PC. Add `EngineReports=0` under `[Menu]` in `ufc6-quit-menu.ini` to turn it off.
- **Report engine... button in setup:** appears when setup finds an unrecognized engine and opens a GitHub issue with the engine's details filled in, so you can add which version you have.

## v0.9.103 — 2026-12-26

### Added
- **Setup log in support reports:** setup now remembers what it checked, installed, repaired or removed, and any error it showed. Support reports include this log, with folder paths removed, so "setup won't install" reports show what happened.

### Fixed
- The **Support report...** button in setup stays available after a failed install, so you can still export a report.

## v0.9.102 — 2026-12-26

### Fixed
- **Discord link:** the old invite had expired. Setup, the overlay's Discord button and the controller icon installers open the new one.

### Changed
- From this version on, the Discord buttons read the current invite from [`links.json`](links.json) on GitHub, so a new invite reaches installed copies without an update. If GitHub cannot be reached, the invite built into the program is used. Only Discord invite links are accepted.

## v0.9.101 — 2026-12-23

### Fixed
- **PORTHEON 7.5:** the overlay works again with the updated PS5 Pro / DLSS engine (`novo`). Controller callbacks and player slots are now found by pattern, so small engine updates no longer break them.

### Added
- **Southpaw in setup:** select a Southpaw folder (with `southpaw.exe`) to install, update, repair or remove the overlay. The Configurator and support reports accept that folder too.

### Changed
- The overlay's frame checks no longer pause the game while they wait for the graphics card.
- The Vulkan overlay layer only loads inside the game, not in other Vulkan programs.
- Updates keep only the 2 newest backups of each overlay file and remove backups of retired files, which frees disk space after many updates.

## Controller Icons v1.1.3 — 2026-12-26

- Controller icons installer: the Discord button opens the new invite; the old one had expired. It now reads the current invite from `links.json` on GitHub, so a later change needs no update, and falls back to the built-in invite.

## Controller Icons v1.1.2 — 2026-12-22

- Controller icons installer: optional **Replace existing modifications** for UFC 5/6. Saves the existing icon state before replacing compatible third-party icons; Restore returns to that state. Stock backups remain supported.

## v0.9.100 — 2026-12-17

### Added
- **Debug log**, off by default, for finding out why the overlay does not work on an emulator it does not know. Turn it on in the Configurator under **Support report...**, or with `DebugLog=1` under `[Menu]` in `ufc6-quit-menu.ini`, and start the game. It writes `ufc6-overlay-debug.log` beside the game.
- When the overlay does not recognize an emulator, the normal log names the program, its version and file hash, and says which controller functions were found.
- Support reports work for KytyPS5-UFC6, Southpaw and other emulator folders that contain the overlay, and include the debug log.

## v0.9.99 — 2026-12-17

### Fixed
- **Southpaw 0.4.12:** the controller no longer moves the game's menus while the overlay is open. Southpaw is still a manual installation; setup does not support it yet.
- The Parsectagon account page goes back to where you opened it, the lobby or Settings.

### Changed
- GitHub builds and tests the overlay with the online lobby, like the public releases.
- The version number is set only in `src/overlay_version.h`.

## v0.9.98 — 2026-12-17

- **KytyPS5-UFC6 support:** setup replaces the older overlay bundled with [KytyPS5-UFC6 (Womack's fork)](https://github.com/Womack1127/KytyPS5-UFC6) and keeps a backup. Run setup again if a launcher update brings the old copy back. Close the game and launcher, select the fork's folder in setup, then enable **Settings > Game > Online mode (Parsectagon)** in its launcher. Credit to the KytyPS5-UFC6 project for the launcher-switch integration and its Fight speed shortcut changes.
- **Custom quick keys:** change quick-action keys, including controller combos, from the overlay; the Configurator also includes the quick keys.
- **Menu drawing on its own thread:** using the menu no longer holds up the game's frames.
- **16-color keyboard and mouse icon packs**, available in Text and Icons modes.
- **Reliability fixes** for live tuning, settings and fight reports.
- **Gameplay options in fight reports:** reports list the overlay options active during the fight, and Parsectagon marks uploaded fights with those options as modified.

### Reliability, controls and setup

#### Fixed
- "Open Favorites first" works again: the menu opens on your favorites.
- Camera panel, first-person view and keycap text is no longer cut off.
- "Reset settings" also resets the live tuning options. Favorites and the lobby server are kept.
- Settings are written to a copy and swapped in, so a crash while saving cannot leave a half-written file.
- Automatic fight reports wait longer after each failure and stop after eight retries, instead of retrying forever.
- The lobby upload key is only sent over HTTPS (or to this computer) and never follows a redirect to another server.
- Overlay logs are limited to 2 MB, with one older copy kept as `.old`.
- The UFC 3 overlay builds again. It was missing functions added to the shared code.
- A fresh copy of the repository builds and packages. UFC 3 needed a local icon pack, and the tests needed files from an earlier build.
- `build.ps1` also builds UFC 3, and `package.ps1` runs all tests before packaging (`-SkipTests` skips them).
- `build.ps1` rebuilds `ufc6_menu_icons.exe` when its sources change, so an old helper cannot ship with a new overlay.

- In Photo Mode one key press no longer does two things. F9 only leaves Photo Mode, and F4 only changes the glass level. The panel style moved from F9 to Shift+F4.
- The Photo Mode panel shows your real screenshot key instead of always showing F12.
- Modern settings pages no longer show part of a second title behind the top bar.
- The Configurator can save when a key you chose earlier is also a default for another action.

#### Added
- **KytyPS5-UFC6 support:** setup recognizes the copy of the overlay that this Kyty version includes, replaces it with the current one and keeps a backup. It never replaces a newer copy or another mod's files. Run setup again if a launcher update brings the older copy back.
- In KytyPS5-UFC6 the overlay follows the launcher's Online mode switch, and Fight speed is F12 because F2 is the launcher's performance overlay. These changes come from the KytyPS5-UFC6 project.
- Controller navigation now finds the engine's controller functions in KytyPS5-UFC6 v1.3 and later, including who is player 1 and player 2.
- **Change the quick keys:** Settings > Keybinds and the Configurator now include Fight speed (F2), Live camera (F3), Hide game HUD (F8), Photo: next page (F8), HUD panel style (Shift+F4), HUD glass level (F4), FPV head feel (F5), FPV hide head (F6) and FPV switch fighter (F7). In the overlay they also accept controller combos. On-screen hints show the keys you choose.
- Keys you already assigned are kept. If one was also a quick key, that quick action starts unassigned.
- Fight reports saved on this PC list the overlay options that were active during the fight, such as infinite stamina or a changed speed. With a linked account the list is uploaded too, and Parsectagon marks the fight as modified.

#### Changed
- The build tests no longer leave a Vulkan layer registered in Windows.
- The menu is drawn on its own thread. Moving through it no longer holds up the game's frames.
- An open menu that has not changed is no longer converted and uploaded again on every frame.
- UFC 6, UFC 4 and UFC 3 share one Vulkan layer source. UFC 4 and UFC 3 can now show the menu on displays that use 10-bit color.
- `quit_menu.c` is split into smaller files by subject. The compiled code did not change.
- The release ZIP no longer contains the screenshots, and the icon helpers no longer bundle unused libraries.
- GitHub builds all three games and runs the tests on every push (`.github/workflows/build.yml`).
- Icon packs credit KLPS as their creator.
- Test fixtures read page numbers from `menu_state.h` and match the current menus.

### Live tuning reliability and release checksums

#### Fixed
- Blood & Gore, ruleset, AI style, doctor/referee stoppage and Hide Referee now rescan when only some game fields are recreated. Rescans are bounded when a field never appears.
- The tuning scanner no longer reads or writes game memory directly, so memory freed during a scan cannot crash the game.
- `package.ps1` writes `release/SHA256SUMS.txt`, which the in-app updater requires. Upload it with every release.

#### Added
- Help text for these settings shows how many values were applied at the last check.

### 16-color keyboard and mouse icon packs

#### Added
- **16 Uniform Keycap Colors** across both `Text` and `Icons` modes in `keyboard_art.py` (`vendor/xbox-icons/keyboard_art.py` and `ufc4/src/ufc4_keyboard/keyboard_art.py`):
  - `white`, `pink`, `mint`, `coral`, `gold`, `cyan`, `orange`, `lavender`, `indigo`, `lime`, `peach`, `cream`, `crimson`, `teal`, `slate`, and `dark`.
  - Pack ID support for `keyboard-pc`, `keyboard-icons`, `keyboard-pc-<color>`, `keyboard-icons-<color>`, and legacy aliases (`keyboard-pink`, `keyboard-mint`, `kenney`, `letters`, `mint`, `pink`).
- **On-Demand Keyboard Preview API**: Added `BridgeAPI.preview_keyboard(mode, color)` and `BridgeAPI.set_keyboard_preset(mode, color)` in `installer/ufc_icons_webview.py` with JS-side `kbPreviewCache` caching so switching modes or colors updates card strips live without pre-generating all 32 combinations on startup.
- **Custom 16-Color Keycap Dropdown UI** in `installer/ufc_icons_webview.py`:
  - Replaced the 4-button keyboard preset row with `Text | Icons` mode buttons and a custom keycap color selector (`flex: 1.95; min-width: 88px`).
  - Added a right-aligned 2-column popover (`width: 232px`) with `15×15` SVG mini keycaps showing each color's exact cap/symbol palette and first letter.

#### Changed
- **`recolor_sprite` Flood-Fill & Mouse Highlight Handling**: Uses BFS flood-fill from exterior transparent pixels (`alpha < 40`) so interior symbol cutouts receive `sym_color` cleanly while preserving anti-aliased outer edges; mouse red highlights are preserved except on `coral` and `crimson`, where they override to `#181620` (`(24, 22, 32)`) for contrast.
- **Standalone Tkinter Installer (`installer/ufc_icons_installer.py`)**: Updated keyboard preset normalization (`_normalize_kb_preset`), `Text | Icons` mode toggles, and color selection parity across UFC 2/3/4/5/6.
- **Tests (`tests/test_icons_keyboard_selectors.py`)**: Expanded coverage for all 16 colors in `text` and `icons` modes, legacy theme aliases, cutout/mouse highlight recoloring, and WebView2 HTML/API integration.
