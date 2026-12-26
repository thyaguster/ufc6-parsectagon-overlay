# Southpaw support

The overlay runs UFC 6 inside Southpaw (`southpaw.exe`, tested on 0.4.12). It is the same overlay as on PORTHEON and KytyPS5-UFC6, not a separate interface. Support is still experimental: some features are verified on Southpaw and others are not (see below).

## Installing

Since v0.9.101, setup installs to Southpaw folders:

1. Close Southpaw (its launcher and game share `southpaw.exe`).
2. Run setup and select the folder that contains `southpaw.exe`.
3. Click **Check**, then **Install / Update**. Setup adds `version.dll` and the Vulkan overlay layer beside `southpaw.exe` and keeps a backup of anything it replaces. It does not change Southpaw itself.
4. Start UFC 6 from Southpaw. Open the overlay with **F10** or by holding **LB + RB + Menu** for about one second.

**Guide** opens Southpaw's own menu, so the overlay leaves Guide alone on Southpaw by default. Use **Repair / Reinstall** in setup if a Southpaw update removes the overlay files, and **Remove** to uninstall.

## What works

Verified in live Southpaw 0.4.12 sessions: opening and closing the overlay, controller and keyboard navigation, the game's menu staying still while the overlay is open, the Parsectagon lobby and Photo Mode. Screenshots were verified on an earlier Southpaw build.

Not available or not verified on Southpaw:

- **Replay controls** (pause, step, scrub): unavailable. They need engine hooks that are only verified on PORTHEON and KytyPS5-UFC6.
- **Post-fight notice suppression:** not active on 0.4.12. The overlay checks the exact game code before hooking it, and on 0.4.12 it logs "Southpaw guest signature differs; no hook installed."
- **Mute when unfocused**, the fight speed shortcut, cheats and camera features: implemented but not confirmed in a live Southpaw 0.4.12 session.

If something does not work, turn on the debug log (see the main README) and attach a support report to an issue.

## Development notes

The notes below record how Southpaw support was built. Dates refer to the state at the time.

The Vulkan layer waits for a visible SDL game window before binding the overlay because Southpaw's launcher and game processes share the executable name. The core accepts Southpaw without installing PORTHEON-specific controller hooks. Existing engine fingerprint and exact-byte checks remain unchanged; unrecognized engine hooks stay disabled. This does not establish that every game feature or controller-input interception works on Southpaw.

Input follow-up: the initial generic installation let controller input reach both menus, and had no keyboard navigation. The d7101de8 input profile intercepts the registered `scePadReadState` and `scePadRead` callbacks using their SysV ABI. It masks buttons, sticks, triggers, motion and touch counts only while the overlay owns input, preserving connection state, timestamps, return values, and untouched packet metadata. The profile checks the executable's PE identity, full entry prefixes and NID registration instructions before patching two complete, position-independent prologues. Unknown Southpaw builds leave the menu disabled rather than accepting input without capture. v0.9.99 added the pad-read layout used by Southpaw 0.4.12, found by its code pattern rather than a fixed address. Other engine hooks remain unsupported.

Keyboard navigation uses the same menu actions as controllers: arrows move, Enter selects, Esc/Backspace goes back, Tab/Shift+Tab changes tabs, and Page Up/Page Down changes subtabs. Backspace still edits the favorites search query. Closing keys are drained before game input resumes. Keyboard navigation lives in the shared UI; the verified guest-pad mask is Southpaw-specific.

Input validation: `tests/southpaw_input_test.c` checks real SysV calls, single/multiple returned packet masking, unchanged error/pass-through paths and metadata, keyboard repeat and held-key suppression, and close-key draining. Exact hook trampoline/concurrency tests and the real Vulkan GPU capture tests passed. The installed Southpaw binary's signatures and overwritten instruction boundaries were independently checked offline. The user confirmed controller capture and keyboard navigation work in a live Southpaw session.

On 2026-11-30, a local installation was staged beside Southpaw build `d7101de8`, using the current shared core, production Vulkan layer, restart/icons/config helpers, and a copy of the user's existing overlay preferences and theme. The executable and native runtime files were not modified. Installation file hashes were verified, and an installation manifest plus any replaced files were preserved under `parsectagon-overlay-backup` in the selected installation folder.

This was a manual development installation. Setup did not recognize `southpaw.exe` until v0.9.101, which added Southpaw folders to install, update, repair and remove.

Validation: the production core and layer compile, and `python tests/run_scrim_capture_gpu.py` passes both the existing capture checks and a Southpaw-named process with a visible SDL game window. The user confirmed the overlay works in an actual Southpaw UFC 6 session. Runtime logs confirm menu opening, Resume, XInput Guide navigation and native screenshot capture, with the menu drawn directly into game frames. A captured game menu retains the correct solid white selection background with the overlay installed. Individual cheats, camera, audio and replay features remain unverified. No Southpaw renderer changes are included; this installation does not fix PORTHEON's separate menu-background rendering defect.

Southpaw defaults Guide opening to Off because Guide opens its native menu. The overlay uses the shared LB+RB+Menu hold shortcut or F10. Saved Guide preferences and custom opening chords remain honored; resetting settings restores the Southpaw default. On 2026-11-30 the copied local Guide preference was switched Off and the updated core installed with a backup.

Controller shortcut follow-up: the closed-menu hold originally considered only native controller devices, so disabling Guide exposed a failure to open on Southpaw, whose navigation uses XInput. The shared opening path now accepts a complete chord from one eligible XInput controller, retains that source through the 800 ms hold, and transfers it to overlay navigation on opening. `tests/xinput_open_chord_test.py` passes with Guide disabled and no native controller events: both controller slots open correctly, and split chords across controllers are rejected. The corrected core was installed with the prior DLL backed up; the user confirmed controller shortcut opening works.

Audio and post-fight notices: Southpaw was incorrectly sent to the PORTHEON PCM mute backend, which rejects its host fingerprint. It now uses the existing per-process Windows audio-session backend for **Mute when unfocused**, including minimization. The post-fight EA progression notice was likewise blocked by the PORTHEON-only host check. Southpaw support now additionally requires an exact 48-byte UFC 6 01.006 guest callback signature and four service vtable entries, read-only verified in the live game before implementation. The hook still copies only the original 15-byte position-independent entry and clears the game's own show-popup preference only for the matching service while suppression is enabled. The focused fixture checks signature/table mismatches, hook boundaries, On/Off behavior and original callback forwarding. Live Southpaw mute/restore and post-fight suppression remain pending user confirmation.
