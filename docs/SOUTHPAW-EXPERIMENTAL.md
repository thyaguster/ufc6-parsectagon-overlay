# Southpaw local overlay installation

The shared UFC 6 overlay has an experimental host path for `southpaw.exe`. This is the existing overlay UI and Vulkan renderer, not a separate interface.

The Vulkan layer waits for a visible SDL game window before binding the overlay because Southpaw's launcher and game processes share the executable name. The core accepts Southpaw without installing PORTHEON-specific controller hooks. Existing engine fingerprint and exact-byte checks remain unchanged; unrecognized engine hooks stay disabled. This does not establish that every game feature or controller-input interception works on Southpaw.

On 2026-11-30, a local installation was staged beside Southpaw build `d7101de8`, using the current shared core, production Vulkan layer, restart/icons/config helpers, and a copy of the user's existing overlay preferences and theme. The executable and native runtime files were not modified. Installation file hashes were verified, and an installation manifest plus any replaced files were preserved under `parsectagon-overlay-backup` in the selected installation folder.

This is a manual development installation. The released installer does not yet recognize `southpaw.exe` as a supported install target. Do not direct the PORTHEON installer at Southpaw or assume its updater/restart helper supports this host.

Validation: the production core and layer compile, and `python tests/run_scrim_capture_gpu.py` passes both the existing capture checks and a Southpaw-named process with a visible SDL game window. Actual Southpaw F10 rendering and individual game features require in-game checks. No Southpaw renderer changes are included; this installation does not fix PORTHEON's separate menu-background rendering defect.
