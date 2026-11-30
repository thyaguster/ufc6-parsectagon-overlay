# Career avatar repair

**Fix career avatar…** is under **Settings → Game & Replay** (Game & launcher in older layouts), outside Experimental. The separate **Image readback always on** option remains experimental because it can affect gameplay performance.

Save your career, select **Start repair and restart**, open **Edit Appearance**, and save without changing anything. Check the portrait in Saved Careers, then return to the repair page and select **Finish repair** to restore the prior readback settings.

PORTHEON retains its existing repair workflow for both `bin` and `novo`.

Southpaw uses its native `%LOCALAPPDATA%\brotsKytyPS5\settings\Kyty.ini`, with a verified single UFC 6 (`PPSA23566`) entry. It no longer looks for a PORTHEON launcher. The helper waits for the game to close normally, closes its verified parent Southpaw launcher normally, waits for Qt to flush its settings, then updates only that game's linear-image-readback and custom-settings flags. The launcher reopens; launch UFC 6 again to continue. Finish uses the same ordered restart to restore those two original values, including removing overrides that were originally absent. Unrelated settings and UTF-8 text are preserved. A full native-configuration backup is kept beside `Kyty.ini`; the owned repair marker lives beside `southpaw.exe`.

Unknown repair markers, ambiguous UFC 6 entries and readback settings changed externally during repair are rejected. No game saves or executable bytes are edited. Custom Southpaw data-directory layouts have not been validated.

The helper requests a detached process outside the game's Windows job where permitted, with a detached fallback if job breakaway is denied. `ufc6-avatar-repair.log` records helper launch, process waits, configuration application and launcher creation. The in-game failure was subsequently captured: the game exited successfully, but the launcher-close wait timed out. The launcher can still be hidden when the game process exits, so a single scan misses its window. The helper now repeats the normal window-close request during its bounded launcher wait. The fixture reproduces a launcher hidden until 500 ms after game exit, and verifies successful settings restoration after it becomes visible.

Normal **Restart game** has a dedicated Southpaw path: it bypasses PORTHEON launcher validation, waits for the current game to exit normally, then relaunches `southpaw.exe` using the same game arguments. It leaves the existing frontend and native settings alone. Fixtures verify argument preservation, including spaces, quotes, trailing backslashes and Unicode. Actual in-game normal Restart and Finish handoffs still need confirmation.

Validation: the existing PORTHEON repair tests still pass. Southpaw fixtures cover temporary repair, always/off transitions, absent overrides, UTF-8 preservation, unrelated settings, ambiguous entries and foreign markers. An isolated fake-game/launcher test verifies that writes occur after the launcher's final settings flush and that it then relaunches. Repair navigation and classic/modern rendering pass focused checks. The legacy full menu-state suite still fails to compile because it refers to removed `TOPBAR_FAVORITES` and `TOPBAR_ACTIONS` constants; it is not a passing validation claim. The user confirmed actual avatar regeneration in Southpaw worked.
