# Assist timing test build

Alexander reports that stock grapple denials work, but denials are inconsistent with the assist speed override at both 75% and 100% Real-Time. These controls allow comparisons; they do not establish or fix the cause.

## Install the test patch

Requires an existing UFC 6 Parsectagon Overlay installation. Close the game, back up its existing `version.dll`, then replace that DLL with the one in the test ZIP. Use the emulator folder that already contains the overlay DLL: PORTHEON `bin` or `novo`, or the Southpaw emulator root. Update each engine you actually test.

Keep the other installed overlay files and settings. This patch contains no game archives or bare-knuckle asset modifications. To undo it, choose **Stock**, close the game and restore the backed-up DLL. The test build is separate from the public release; avoid accepting an updater replacement during testing.

## Controls

Open **Settings > Game & Replay**:

| Control | Values |
| --- | --- |
| Assist timing test preset | Stock; 50% / 100%; 75% / 100%; 100% / 100%; 100% / 125%; 100% / 150%; 100% / 200%; Custom |
| Assist prompt speed | Default (native), 50%, 75%, 100% Real-Time, Custom |
| Custom assist speed | 25–100%, in 5% steps; adjusting it selects Custom speed |
| Assist event duration cap | 50–200% of the native cap, in 5% steps |

Preset numbers mean **simulation speed / event duration cap**. Stock passes both native arguments through unchanged, restoring native slowdown and native duration. Values persist across launches. Selecting Default speed alone leaves the separately selected duration cap in effect; use Stock to reset both.

Changes apply to newly started assist events. Finish the current transition before testing the next setting. A longer cap is an experimental maximum event duration, **not a direct denial acceptance-window adjustment**. Native cancellation and transition completion still apply. The test does not change direction matching or identify feints.

## Suggested comparison

Keep Fight speed at 1.0x, use the same grappling position, similar stamina and the same transition. If possible, use a second player to repeat a real transition without feints.

1. Stock: confirm the known working baseline with this DLL installed.
2. 100% / 100%: reproduce the failure without extending the cap.
3. 100% / 125%, then 100% / 150%, then 100% / 200%: change only the cap.
4. 75% / 100%, then Custom speed 85% with cap 100%: compare speed independently.

Try at least 20 comparable attempts per setting. Record the displayed preset, custom speed when applicable, duration cap, successes and failures. Describe whether failures show a wrong direction, appear late, or produce no denial. Include whether the attempt was a feint, the grappling position, stamina and emulator/game version. A short video showing the cue and input is useful.

Every manual timing change also writes an `Assist timing test:` line with exact values to the overlay log. Send that log with results. If a setting causes odd behavior, return to Stock.

## Validation and limits

Hook fixtures check native argument passthrough, legacy speeds, custom speed, duration scaling, invalid/sentinel floats, atomic configuration and preset resets. Menu fixtures check controller navigation and bounds. The settings page was rendered at 720p and 1080p.

The broader test suite currently stops at an existing `menu_state_test.c` compile failure referencing removed `TOPBAR_FAVORITES` and `TOPBAR_ACTIONS` tabs; the same failure was reproduced from unchanged HEAD. Successful fixtures and builds do not prove denial accuracy in a live fight. That is what this test is intended to measure.
