# Automatic Parsectagon fight reports

The overlay records a finished fight locally in two stages:

1. `fight-result-<id>.json` contains the winner, method, round and clock. In the measured PS5 Pro test it was written 31 ms after the overlay observed the finish.
2. `fight-complete-<id>.json` adds names, Overall and per-round statistics, and judges' data. It uses the same fight ID. In that test it was written 31.641 seconds later, after Fight Statistics became available.

Both files are saved in `Documents\UFC Parsectagon Overlay\UFC6\Fight Reports`. The `reportStage`, `fightStatisticsComplete`, and `id` fields tell the lobby which stage it received. The complete record upgrades the earlier result; it must not create a second match result.

For automatic upload, generate a scoped overlay upload key in Parsectagon's **My profile** page. On this PC, run `ufc6_menu_icons.exe --link-lobby`, then paste the key into the local dialog. The helper stores it in `%USERPROFILE%\.parsectagon-overlay-token`. Alternatively set `PARSECTAGON_OVERLAY_TOKEN` in the launch environment. Never share the key or place it in the report JSON.

The overlay uses `[Menu] LobbyServerURL` in `ufc6-quit-menu.ini` (default `https://parsectagon.cc`). The address must use `https://`; plain `http://` is accepted only for this PC (`localhost` or `127.x.x.x`), because the upload key is sent with every request. Each stage is uploaded by a child helper to `POST /api/bridge/game-capture` with `Authorization: Bearer <key>`. HTTP work never runs on the Vulkan render thread. A successful upload creates `<report>.upload.json`; a failed attempt creates `<report>.upload-error.txt`. The local JSON remains available even when the lobby is offline or no key is configured.

Saved reports also contain `overlayChanges`: the cheats, fight speed, ruleset, AI style and referee settings that were active at any point of that fight. It is omitted when the overlay did not see the fight start. It is uploaded with the report, and Parsectagon shows those fights as **Modified fight**. Servers that do not know the field ignore it. Without a linked account nothing is uploaded.

Automatic statistics capture retries after 15, 30, 60 and 120 seconds, then every five minutes, and stops after about 25 minutes or when the next fight begins. Use Retry on the Fight report page after that.

The lobby may associate a capture with the signed-in fighter's active match. Captures are evidence only: the game cannot prove which lobby account controlled either corner. Uploading a report does not submit the result or change rank; both players' usual result agreement remains required.

The complete-statistics capture currently relies on a locally tested, version-specific game archive patch. It is not yet part of the public installer. The immediate result capture and network uploader are separate from that archive patch. The uploader build was installed locally in the PS5 Pro engine on 2026-11-16 and the game relaunched through PORTHEON; account linking and a running lobby server are still required for network sending.
