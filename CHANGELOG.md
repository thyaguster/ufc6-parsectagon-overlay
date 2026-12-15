# Changelog

## Unreleased — Live tuning reliability & release checksums

### Fixed
- Blood & Gore, ruleset, AI style, doctor/referee stoppage and Hide Referee now rescan when only some game fields are recreated. Rescans are bounded when a field never appears.
- The tuning scanner no longer reads or writes game memory directly, so memory freed during a scan cannot crash the game.
- `package.ps1` writes `release/SHA256SUMS.txt`, which the in-app updater requires. Upload it with every release.

### Added
- Help text for these settings shows how many values were applied at the last check.

## Unreleased — 16-Color Uniform Keyboard + Mouse Icon Packs

### Added
- **16 Uniform Keycap Colors** across both `Text` and `Icons` modes in `keyboard_art.py` (`vendor/xbox-icons/keyboard_art.py` and `ufc4/src/ufc4_keyboard/keyboard_art.py`):
  - `white`, `pink`, `mint`, `coral`, `gold`, `cyan`, `orange`, `lavender`, `indigo`, `lime`, `peach`, `cream`, `crimson`, `teal`, `slate`, and `dark`.
  - Pack ID support for `keyboard-pc`, `keyboard-icons`, `keyboard-pc-<color>`, `keyboard-icons-<color>`, and legacy aliases (`keyboard-pink`, `keyboard-mint`, `kenney`, `letters`, `mint`, `pink`).
- **On-Demand Keyboard Preview API**: Added `BridgeAPI.preview_keyboard(mode, color)` and `BridgeAPI.set_keyboard_preset(mode, color)` in `installer/ufc_icons_webview.py` with JS-side `kbPreviewCache` caching so switching modes or colors updates card strips live without pre-generating all 32 combinations on startup.
- **Custom 16-Color Keycap Dropdown UI** in `installer/ufc_icons_webview.py`:
  - Replaced the 4-button keyboard preset row with `Text | Icons` mode buttons and a custom keycap color selector (`flex: 1.95; min-width: 88px`).
  - Added a right-aligned 2-column popover (`width: 232px`) with `15×15` SVG mini keycaps showing each color's exact cap/symbol palette and first letter.

### Changed
- **`recolor_sprite` Flood-Fill & Mouse Highlight Handling**: Uses BFS flood-fill from exterior transparent pixels (`alpha < 40`) so interior symbol cutouts receive `sym_color` cleanly while preserving anti-aliased outer edges; mouse red highlights are preserved except on `coral` and `crimson`, where they override to `#181620` (`(24, 22, 32)`) for contrast.
- **Standalone Tkinter Installer (`installer/ufc_icons_installer.py`)**: Updated keyboard preset normalization (`_normalize_kb_preset`), `Text | Icons` mode toggles, and color selection parity across UFC 2/3/4/5/6.
- **Tests (`tests/test_icons_keyboard_selectors.py`)**: Expanded coverage for all 16 colors in `text` and `icons` modes, legacy theme aliases, cutout/mouse highlight recoloring, and WebView2 HTML/API integration.
