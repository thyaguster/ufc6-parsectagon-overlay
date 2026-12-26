# Agent Instructions (`ufc6-parsectagon-overlay`)

## Single Source of Truth
- **Always work in this Git repository** (`thyaguster/ufc6-parsectagon-overlay`, `main` branch).
- Do **not** edit legacy copies such as `.build/new-engine-port`; this repo is self-contained (`.tools/`, `.deps/`, `dist/`, `release/` are gitignored).
- The UFC 4 expansion lives in this repository's `ufc4/` directory. The old project-root `ufc4/` copy is read-only history.

## Git & Sync Workflow (Codex & Antigravity)
1. Before starting any task, pull the latest `main`:
   ```powershell
   git pull --ff-only origin main
   ```
   If Windows Schannel returns `SEC_E_NO_CREDENTIALS`, retry with `git -c http.sslBackend=openssl pull --ff-only origin main`.
2. Make edits, build, and run tests here.
3. Commit and push to `origin main` when finished so both agents stay in sync:
   ```powershell
   git status
   git add <files>
   git commit -m "<message>"
   git push origin main
   ```
   *(Never force-push or commit `.tools/`, `.deps/`, `.build/`, `release/`, or compiled `dist/*.dll` / `dist/*.exe` binaries.)*

## Build & Verification

Public releases must include the in-game online lobby. Build and package without `-NoLobby`; use that switch only for an explicitly requested offline/test build. Run the package tests; do not use `-SkipTests` for a public release. Preserve local changes in `dist/release.json` and `dist/diagnostics-components.json`: they retain hashes needed to recognize older installed versions.

- **Overlay + manifests (public releases include the online lobby):**
  ```powershell
  pwsh -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
  ```
- **Installer + unit/integration self-tests:**
  ```powershell
  pwsh -NoProfile -ExecutionPolicy Bypass -File .\build-setup.ps1 -Test
  ```
- **Full release package (`.zip` + setup `.exe`):**
  ```powershell
  pwsh -NoProfile -ExecutionPolicy Bypass -File .\package.ps1
  ```
- **UFC 4 local prototype:** run `pwsh -NoProfile -ExecutionPolicy Bypass -File .\ufc4\build.ps1`, then `python -m unittest discover -s ufc4\tests -p 'test_*.py'`. Its build outputs and game-derived research files remain ignored under `ufc4/dist/` and `ufc4/.build/`.

## Key Invariants
- **Version number:** change it only in `src/overlay_version.h`. The builds copy it into the manifest, setup, Configurator and upload helpers (`overlay-version.ps1`). The README and changelog still name each release by hand.
- **Overlay drawing (`src/overlay_raster.h`):** one thread draws, and the present thread only copies the newest finished frame. Never draw or wait on the present thread. Anything that changes how the menu looks must be part of `menu_raster_signature`, or the screen keeps the old picture. Fixtures draw directly unless they call `MenuTestAsyncRaster(1)`.
- **Shared Vulkan layer:** `src/vulkan_menu_layer.c` serves every game through `OVERLAY_GAME` (6, 4 or 3). Run `python tests/run_scrim_capture_gpu.py` after changing it; it needs a real GPU, so GitHub cannot run it.
- **`src/quit_menu.c` parts:** `menu_lobby_draw.h`, `menu_layouts_draw.h`, `menu_pages_draw.h`, `overlay_presentation.h`, `menu_shortcuts.h` and `menu_test_exports.h` are included once by `quit_menu.c` and share its state.
- **Dual-engine installer (`installer/Setup.cs`):** Combined Install / Update / Repair / Remove checks both `bin` (`Original / Parsec`) and `novo` (`PS5 Pro / DLSS`) before modifying either.
- **Foreign-mod safety (`installer/SelfTests.cs`):** `Manager.Apply(folder, false)` without `repair: true` must continue to reject unrecognized files (`Conflicts.Count != 0`).
- **KytyPS5-UFC6 (`src/kyty_fork.h`):** this Kyty fork bundles its own build of the overlay. It is recognized by `UFC6-Launcher.exe` beside `kyty_emulator.exe`, or by `KYTY_PARSECTAGON`. The overlay stays off there unless that variable is `1`, never registers a machine-wide layer, and uses engine profile 4. To check a new fork release, compile `tests/kyty_fork_test.c` and pass it the path of the new `kyty_emulator.exe`. Setup accepts unknown file hashes only in that folder, and only for files that identify themselves as this overlay (`IsOverlayFile`).
- **Debug log (`src/debug_log.h`, `debug_details.h`, `engine_report.h`):** off unless `DebugLog=1` or `UFC6_OVERLAY_DEBUG=1`. The core and the Vulkan layer write to one file. Never log account keys, launch arguments, window titles or full paths. `engine_report.h` uses the function starts in `engine_compat.h`; add new engines in both places.
- **Engine reports (`src/engine_ping.h`, `EngineReports` in `installer/Setup.cs`, lobby `engine-reports.js`):** an unrecognized engine is POSTed once per fingerprint to `https://parsectagon.cc/api/engine-reports`; the lobby posts the first report of each fingerprint to a private Discord webhook (`engine-alerts.webhook` beside `server.js` on the server, or `LOBBY_ENGINE_WEBHOOK_URL`; never commit it). Send only file name, size, file version, SHA-256, overlay version and controller-function counts, never paths. Plain Kyty (`kyty_emulator.exe` that is not a fork) and Southpaw are not reported. Sent fingerprints are listed in `%LOCALAPPDATA%\UFC 6 Parsectagon Overlay\engine-reports.txt`; `EngineReports=0` under `[Menu]` turns it off.
- **Setup log (`SetupLog` in `installer/Diagnostics.cs`):** setup writes what it checked, installed, repaired or removed, and any error, to `%LOCALAPPDATA%\UFC 6 Parsectagon Overlay\setup.log` (256 KiB, then one `.old` copy). Support reports add it as `logs/setup/setup.log`. Write folders through `SetupLog.Folder` (last two parts only); every line also goes through `Diagnostics.Redact`. Tests point `SetupLog.PathOverride` at a temporary file. Self-tests that check bundled file hashes need a full `build.ps1` first, because `-Test` does not update `dist/release.json`.
- **Discord invite (`links.json`):** setup, the overlay (`src/community_links.h`) and the icon installers read `discord` from `links.json` on `main` when the button is pressed. To change the invite, edit that file and push; also update the built-in fallback in those three places in the next release. `tests/community_links_test.c` checks that `links.json` and the C fallback match.
- **Guided test (`scripts/guided_test.py`, double-click `scripts/guided_test.bat`):** checks an installed overlay in a real game and asks the tester about what a script cannot see. Reports, debug logs, screenshots and the remembered installs go to the ignored `.build/guided-test/`. It only sends F10, Tab, Down and Esc to the active game window. On Southpaw and KytyPS5-UFC6 it can switch the emulator to low settings for the test, saving the originals in `.build/guided-test/settings-to-restore.json` and restoring them afterwards. Run `python scripts/guided_test.py --self-test` after changing it.
- **Output folders:** Support reports and save backups still use `Documents\UFC 6 Parsectagon Overlay`. Fight reports use the neutral per-game layout under `Documents\UFC Parsectagon Overlay\UFC6\Fight Reports` and `...\UFC4\Fight Reports`, with migration/fallback support for older folders. The update cache uses `%LOCALAPPDATA%\UFC 6 Parsectagon Overlay\Updates`.
- **UFC 4 cheats:** the 15-byte runtime jump overwrote a valid entry point at byte 8 of the stamina site and crashed at fight start. The bridge in `ufc4/port_bridge/cheats.py` uses launch-time hooks and writable masks for immediate control. Left, right, and combined stamina passed in-game tests. PORTHEON's experimental damage pack failed (`r8 == 4` had zero hits), so the new player-1 no-damage path uses separate v28 health and impact hooks. The production menu toggle was verified live in a fight: On prevented strike damage, stun, and KO; Off restored damage immediately and the fight remained stable. Submissions still worked. Keep hook boundaries and RIP-relative relocations exact: an unrelocated `vandps` constant caused a fight-start fault even with protection Off. `scripts/cheats_portheon.py` is the original port script backup, and diagnostic materials remain ignored under `ufc4/.build`. Do not use runtime executable patching or PORTHEON's next-launch cheat config as the menu behavior.
