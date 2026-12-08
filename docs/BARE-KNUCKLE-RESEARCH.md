# UFC 6 glove assembly research

## 2026-12-08: live Southpaw investigation

Target: UFC 6 01.006, guest base `0x900000000`. Initial research is in the user-provided `handoff.md`; that file has been left unchanged. This session initially used read-only access to the actual game process, PID 4040. Heap addresses and Lua prototypes below are session-specific and must never become hardcoded production pointers.

### Kit values are distinct from fighter init data

The previously unidentified apparel structure is `UfcFighterKitValues`, TypeInfo at `0x90b3d3470`, TypeInfoData at `0x90b3d3520`, size `0x54`. It contains GloveType at `+0x04`, GloveStyle at `+0x08`, and GloveBrand at `+0x18`.

`UfcFighterKitMetadata` TypeInfo is `0x90b3d3720`, TypeInfoData `0x90b3d37a8`, vtable `0x909b97e48`, constructor `0x905166700`, size `0xe8`. Its inline MaleValues start at `+0x38`, FemaleValues at `+0x8c`; therefore glove types are at `+0x3c` / `+0x90`.

The read-only heap scan found 474 kit objects: 469 with `(1000,1000)` and five White House kits with `(0,0)`. Consequently the existence of `NoneGloves = 1000` does **not** by itself prove a bare-hand render mode. It may mean no kit override; that interpretation is still an inference.

`LegacyGloveOverride` was found as a named enum entry (value `0x44`) at `0x909c598d8`, not established as a directly writable boolean field.

### Actual body-builder outputs

`UfcLuaOutPlayerData` TypeInfoData is `0x90b4aada8`, vtable `0x909ca4d88`, constructor `0x906c5d9d0`, size `0x160`. GloveCullMask is a texture pointer at `+0x60`; BodyBuilderAsset is at `+0x148`.

Two non-default live objects shared the actual texture asset:

`content/character/cullmask/gloves/FightGloves/glove_FightGloves_Male_body_cull`

The observed BodyBuilderAsset identified the loaded licensed fighter's body builder. Merely clearing these output pointers after assembly has not been tested and would not establish that the already-built hand geometry changes.

### Lua is the useful assembly boundary

Loaded assets included `content/common/configs/lua/fighter` and `.../fighter_glove`. `UfcLuaAsset` has its resource pointer at `+0x20`; its vtable is `0x909ca4cb0`. Resource metadata identifies `lua/fighter.lua` and `lua/fighter_glove.lua`.

Live Lua function prototypes were recovered by finding the source-name string objects and references to them, then validating the prototype headers, counts, code and constants. Six copies of the relevant fighter.lua functions were present. The observed instruction layout matches [Lua 5.3 opcodes](https://www.lua.org/source/5.3/lopcodes.h.html), but the guest GC/prototype layout must be independently validated rather than assuming a stock ABI.

Observed prototype layout: GC type at `+0x0c` (9 for these prototypes), constant count at `+0x18`, instruction count `+0x1c`, source line range `+0x2c/+0x30`, constants pointer `+0x38`, instruction pointer `+0x40`, source string pointer `+0x70`. TValue constants are 16 bytes here; string contents begin at string-object `+0x20`. Use these as research observations, not a generic VM contract.

Relevant fighter.lua routines:

- Lines 1265–1302, 99 instructions: right/main glove loader. Builds glove geometry/material/texture names, calls `common.loadItemAsync`, and returns its success boolean; it also contains a combined-mesh fallback.
- Lines 1304–1324, 51 instructions: left/secondary glove loader. Same assembly path, tail-calling `common.loadItemAsync`.
- Lines 1615–1692, 410 instructions: body cullmask setup. It obtains the game's native `common_brt` / `nocull` texture in register 30 (instruction 329), then uses it as fallback for missing masks. Instruction 384 stores GloveCullMask from register 31.

fighter_glove.lua is a separate path (using `Fighter_GloveType`), while fighter.lua creates the currently observed FightGloves assets. Patching the former alone would miss this path.

### Temporary visual test: glove removal confirmed

Only interpreted Lua instruction data was changed in the running process, after validating all target prototypes and original instruction words. No executable patches, disk asset changes, saved settings or fighter-init dictionary changes were made.

Across all six existing Lua states:

1. Replace the first two instructions of each left/right glove loader with `LOADBOOL R3,true` and `RETURN R3` (one true result). This bypasses glove item creation while preserving the success-result contract.
2. Change only the final GloveCullMask store (instruction 384) to take register 30, the native nocull texture, instead of register 31.

18 instruction blocks were validated and applied. Originals, replacement bytes, prototype addresses and PID were saved before writes in `.build/gloves-research/lua-bareknuckle-patches.json`. The temporary script `.build/gloves-research/bareknuckle_lua_test.py` defaults to validation, supports explicit `--apply`, and has `--restore` that checks replacement bytes before restoring originals. It is tied to this captured process, not a portable mod.

User test requested: leave the current fight, return to the main menu, and load a fresh Fight Now match. Restart Fight previously reused assembled meshes, so it is insufficient. Verify both glove removal and complete hands/wrists. Also check stability. If fresh loading creates new Lua states, existing patched prototypes may be discarded; check memory rather than interpreting unchanged gloves as proof the assembly edit is ineffective.

The user subsequently confirmed: **“no gloves now!”** The same report noted that the exposed hands show no cuts or blood. Glove removal is therefore a successful visual test; hand damage/blood rendering is an unresolved limitation, not a completed feature. No additional damage or blood parameters were changed during this follow-up.

Read-only follow-up found named `Fighter_Clothing_Blood_LeftFist` / `RightFist` channels, while the discovered body injury blood channels include `Fighter_Injury_Blood_LeftArm` / `RightArm`. The Lua body loader (lines 914–975) loads the body skin and damage-style presets; head assembly (772–912) additionally supplies an explicit HeadDamagePreset. This suggests fist blood may have been attached to the now-removed glove items. It does not prove that the body hand material cannot render blood, or establish a native knuckle-cut system. Do not equate glove removal with completed bare-knuckle wound rendering or increase global gore parameters as a substitute for checking material bindings.

A read-only scan of the existing float-field objects confirmed nonzero fist blood in this same no-gloves fight: RightFist values were `(0, 0.80, 0.72)`, LeftFist `(0, 0, 0)`, LeftArm `(0, 0.72, 0.36)` and RightArm `(0, 0.72, 0.72)`. The first element is not assumed to be a fighter. The user still saw no hand blood. Thus blood transfer is accumulating in the fist channel; its visible mapping to exposed hand skin remains unresolved. Snapshot and read-only probe: `.build/gloves-research/hand-blood-fields.json` and `hand_blood_fields.py`. Next investigation should trace the fist blood channel's render/material binding and compare it with body skin, separately from any genuine knuckle-cut textures or damage regions.

## Hand-blood follow-up tests

The user explicitly requested trying to fix hand blood. A temporary diagnostic set only the existing LeftArm/RightArm blood values for both fighters to 1.0; the user reported **blood stops at the wrists**. The four floats were then restored from their exact backups. This rules out simply increasing the arm blood amount as a sufficient fix. Backup: `.build/gloves-research/arm-blood-material-test.json` (`restored: true`). No damage/health values were edited.

The loaded `content/common/VertexColorSets/blend_regions/blend_region_body_player_blood` is a `VertexColorRegionAsset`: vtable `0x909af8a18`, TypeInfo `0x90b295120`, TypeInfoData `0x90b2951a8`. Its Channels string array is at `+0x20`, ShaderMappedName at `+0x28` (value `blood`). The observed array stores its 32-bit count four bytes before the data pointer. Its eight channel names reference LeftArm, RightArm, LeftUpperLeg, LeftShin, RightUpperLeg, RightShin, Chest and Back injury-blood sources. It has no fist source. Native `data_noa_Fighter_Clothing_Blood_LeftFist` / `RightFist` bindings also exist among the loaded appearance assets.

**Experimental region-map test applied; reload invalidated the test:** a fresh remote allocation holds a copy of the original eight channel pointers followed by two additional channel names for LeftFist/RightFist. Only the verified asset's Channels pointer was switched to this ten-entry array. The original pointer and remote allocation are recorded in `.build/gloves-research/body-fist-blood-channel-test.json`; setup script: `body_fist_blood_test.py`. Glove-removal Lua edits remain in place. Existing blood amounts and all disk assets are unchanged.

This tests whether the body has unused hand region indices that can consume the existing fist-blood sources. It does **not** establish support for ten regions or add a new hand mask. User was asked to load a fresh Fight Now match and test punches on a bleeding opponent. If hands remain clean, restore the original Channels pointer before proceeding; investigate the mesh/mask's coverage rather than asserting that appended channel names alone form a solution. Do not free the remote allocation immediately upon restoration, since a native consumer could have cached it; process exit reclaims it. Check actor/prototype/asset identity again before using any recorded heap addresses.

The user reported no visible hand blood after loading another fight. Follow-up found the old asset object zeroed, including its vtable and Channels pointer. The guarded restore aborted before writing: the old pointer was not written into freed memory. A new scan found replacement body blood assets with the original eight channels, so the visual result is inconclusive rather than proof that a ten-channel map was consumed. The process owns the unused experimental allocation until exit. Do not retry by writing all matching assets or assuming the asset edit survives character assembly.

Read-only reflection also identifies `GpuDeformVertexColorSetting` (constructor `0x906c5c400`, vtable `0x909ca4c40`, SubsetIdentifiers at `+0x28`). Its subset identifiers contain VertexColorRegions at `+0x08`, SubSetId at `+0x10`, GeoIndex at `+0x14`, and VertexRegionGroups at `+0x00`. `GpuDeformVertexColorRegionGroup` and `VertexColorRegionGroup` both describe VertexColors (`Float32[]`, `+0x00`), ShaderMappedName (`CString`, `+0x08`), HashedChannelNames (`Uint32[]`, `+0x10`), and OutputChannelDebugNames (`CString[]`, `+0x18`). These are reflected layouts, not yet verified live hand weights. This provides a route to inspect the actual mesh mapping instead of guessing that two appended channel names create hand coverage.

The subsequent read-only live scan found two body `GpuDeformVertexColorSetting` assets, at `0x1077cfbe60` and `0x1295800080`, each with one subset and five groups (bruising, flex, vascularity, redness, blood). Their blood groups are `0x1077ff4280` and `0x1295af6658`, with 122,080 and 121,776 floats, eight matching channel hashes/debug names, and 15,260 and 15,222 vertices inferred from the scalar groups. Interpreting blood weights as channel-major gives a per-vertex sum of 1 for the middle quartiles and only 14 zero-weight vertices in each mesh. This strongly suggests broad existing body coverage; it does not identify which indices belong to hands. Adding channels without corresponding weights would also mismatch the observed map dimensions. No further writes were made. Next inspect body blood texture/mask coverage and the runtime material binding; neither exact hand coverage nor a new cut system is established. Snapshots: `blood-region-live-refs.json`, `body-vertex-blood-groups.json`; read-only probe `body_vertex_groups.py`.

The user noted that the stock gloves leave substantial finger skin exposed, suggesting an existing path worth comparing. Whether blood was actually observed on exposed fingers is awaiting clarification; glove shape alone does not establish blood-mask coverage. Preserve any confirmed finger coverage when extending the newly exposed hands.

Read-only follow-up traced actual loaded body texture bindings: `content/character/fighter/body/common/body_DamageStyle1_Male_preset` at `0x129487d7f0` has a four-entry texture-parameter array at `+0x30` (`0x129487d878`), with 16-byte name/texture-pointer pairs. `bloodMaskTextureArray` points to TextureAsset `0x106fa89550`, named `content/character/fighter/body/common/body_CommonMale_blood_set01_array`. The corresponding DamageStyle3 preset at `0x129c4b1e40` points to TextureAsset `0x106fa00550`, named `.../body_CommonMale_blood_set03_array`. TextureAsset vtable is `0x909a8b4c0`, name at `+0x18`, resource at `+0x20`; these resources are `0x1065788df0` and `0x1065788060`. Texture pixels/UV coverage have not been decoded or changed. Nearby head presets use the same parameter name with different assets; do not swap a head or clothing mask onto body UVs. Existing loaded shorts instead expose `bloodMaskTexture`. Current pointer/string snapshots are ignored as `finger-blood-current-strings.json` and `body-blood-current-parameters.json`. Revalidate all addresses before use. No new live writes or production changes were made.

### Decoded blood masks and a controlled live texture test

Read-only follow-up recovered the body masks from their live GPU backing buffers. The reflected RenderFormat enum identifies `0x37` as BC1A_UNORM (BC3 is `0x3b`); the asset metadata dimensions are 4096 x 2048, not 2048 x 2048. Both blood resources have five layers. Their live AGC descriptor confirms base addresses `0x12ea8b2000` / `0x12eeed2000`, width 4096, height 2048, five layers, base mip 0, last mip 12, Standard4KB tiling (5), and GPU format 170 (BC1 sRGB). Asset-format and GPU-format labels differ; preserve the observed descriptor rather than assuming a format from the name.

Descriptor location in this capture: read the native texture pointer from resource `+0x178`, then descriptor at native texture `+0x60`. [Upstream shaderBindings.h](https://github.com/KytyPS5/KytyPS5/blob/main/src/graphics/shader/shaderBindings.h) defines the descriptor bitfields; [tile.cpp](https://github.com/KytyPS5/KytyPS5/blob/main/src/graphics/guest_gpu/tile.cpp) documents/computes the reversed mip-chain layout. The 4KB BC1 layout uses 32 x 16 compressed blocks per tile. The mip tail comes first: top mip offset `0x156000`, layer stride `0x556000`, full five-layer allocation `0x1aae000`. Do not mistake the smaller resource `+0x138` value for the entire tiled allocation; `+0x148` matches its full size here. Earlier linear, BC3 and offset-zero previews were invalid and must not be used to identify hand pixels.

Native masks were decoded into ignored PNGs `blood-set01-layer0.png` through layer4 (and set03 equivalents), plus inverted contact sheets. The licensed body color texture was separately decoded with its validated metadata as a UV reference (`islam-body-native.png`). Precise hand UV coverage has not been established. A mask preview alone does not establish a native cut system.

**Temporary full-coverage mask diagnostic applied; user result pending.** Script `body_blood_full_coverage_test.py` defaults to validation and requires `--apply` or `--restore` for writes. It validates both TextureAssets, names, resource pointers, backing addresses/sizes and GPU descriptors, then compares every original byte against `blood-set01-native.bin` / `blood-set03-native.bin`. All original tiled pixels were backed up before writes. The first write attempt failed on read-only mapped pages; follow-up compared both buffers and confirmed zero changed bytes. The successful attempt temporarily made each verified allocation writable, filled it with valid uniform black BC1 blocks across its five layers and mips, verified the resulting bytes, and restored the original page protection. No saved assets, Noa blood amounts, health, damage or global gore settings changed. Progress/backup hashes are in `body-blood-full-coverage-test.json`.

This is a body-wide render diagnostic, not a finished hand-specific texture replacement. Existing arm blood amounts were nonzero for both fighters immediately before applying. User was asked to resume the same fight without reloading and distinguish: body changes plus hand blood; body changes but hands clean; or neither changes. A body change is the positive control for renderer consumption. If neither changes, the write may not have invalidated the emulator's cached GPU image; do not conclude anything about hand coverage. Restore using `--restore` after collecting the observation, with all identity and exact replacement-byte guards intact. If the asset unloaded, do not write backups into stale addresses. The user has not yet verified a visual result.

### Streaming invalidated the live test; persistent archive diagnostic prepared

The user saw a different blood patch briefly, then the original appearance returned before hands could be checked. Both TextureAssets and resource objects remained, but their native textures/backing buffers changed to 2048 x 1024, five layers, last mip 11, allocation `0x6ae000`. The old 4096 buffers were no longer readable. Current CPU mappings were PAGE_NOACCESS; a temporary guarded read, with original protection restored, found zero-filled CPU backing data. This does not establish GPU image contents. Do not repeatedly zero CPU buffers or treat the transient patch as confirmation of hand coverage.

Cleanup validated the currently referenced assets, resources and full GPU descriptors, then restored their 2048 native mip chains from the exact pre-test full-resolution backups. Each lower-resolution layer is the first `0x156000` bytes of the corresponding original `0x556000` layer. Writes required the observed zero contents and revalidated current descriptor identity; the original PAGE_NOACCESS protection was restored. No old unmapped address was written. `body-blood-full-coverage-test.json` now records the streamed-buffer restoration and `restored: true`; script `restore_streamed_blood.py`. GPU restoration itself has not been visually confirmed.

A read-only archive investigation matched the original mask buffers byte-for-byte to two raw CAS chunks in UFC6 01.006. The `contentlaunchsb.toc` header starts at `0x22c`; chunk GUIDs are stored with all 16 bytes reversed. The chunk-data entries use the two-word file identifier. [Frosty's Manifest2019AssetLoader](https://github.com/FrostyToolsuite/FrostyToolsuite/blob/master/FrostySdk/Managers/Loaders/Manifest2019AssetLoader.cs) and [CasFileIdentifier](https://github.com/FrostyToolsuite/FrostyToolsuite/blob/master/FrostySdk/Managers/Infos/CasFileIdentifier.cs) describe those structures. Install-chunk identifier `0xe96973ec` resolves here to `Data/Ps5/superbundlelayout/ufc_installpackage_02`.

- Set01 chunk: CAS 06, offset `0`, packed length `0x1aae358`.
- Set03 chunk: CAS 05, offset `0x33d9b8cf`, same packed length.
- Each contains 107 uncompressed CAS blocks. Removing only their eight-byte block headers produces exactly `0x1aae000` bytes, with SHA-256 matching the pre-test native backup: set01 `fbe5ab375a52bf60efd847dd95cc5eefe37a4f8c7769174ebcce6fa3e5da17e6`; set03 `244d20d37556423db4026c5fc53b42cf4c089c9f17a1dd3041903d325e241507`.

`archive_blood_mask_test.py prepare` created exact original packed-chunk backups and valid black-mask replacements under ignored `archive-mask-test/`. The replacements preserve all 107 headers and both chunk lengths. Preparation checked each original against the independent live backup, decoded the replacement to all-zero BC1 blocks, and verified headers unchanged. Game files were reread afterward and still match their original range hashes. No file patch is installed yet.

The script's explicit `apply` / `restore` operations require game-process enumeration to pass, obtain exclusive handles to both exact archive files, preflight both range hashes and file lengths, verify backup/native hashes, write only the two ranges, flush and reread the result, and roll back completed/in-progress writes on error. This remains a full-body diagnostic, not a finished hand-specific replacement. User was asked to close UFC6 before installation. Use the same script's `restore` after collecting the stable visual result. Do not ship the black-mask test or claim cuts/blood are fixed.

The user subsequently closed UFC6. The archive diagnostic was installed with `archive_blood_mask_test.py apply`: both exclusive-file and process guards passed, both original ranges matched their verified backups, and both modified ranges were flushed and reread successfully. Independent follow-up checked each replacement SHA-256, all 107 valid block headers, all-zero decoded payloads of `0x1aae000` bytes, and unchanged archive file lengths. `archive-mask-test/manifest.json` records `installed: true` and `verified_after_install: true`. This modifies the shared game assets at the recorded E: game root, not just the Southpaw overlay directory. Visual result is pending. Closing the game discarded the temporary Lua glove-removal changes: rediscover and reapply those to the new process before asking the user to test bare hands in a fresh fight. Do not reuse PID4040 or old prototype addresses.

The user relaunched Southpaw and reached the main menu. New game PID is 17956 (launcher 33400). `rediscover_bareknuckle_lua.py --pid 17956` scanned for the three exact source-line ranges, then validated Lua prototype type, `@lua/fighter.lua` source, instruction counts and original opcode words. Six copies of each function were found. `apply_rediscovered_bareknuckle.py --pid 17956 --apply` revalidated all 18 live targets and applied/reread the same previously confirmed glove-removal changes. Exact originals are saved in `lua-bareknuckle-patches-pid17956.json`; fresh discovery/validation details in `lua-bareknuckle-validation-pid17956.json`. Neither old PID4040 nor old prototype addresses were reused. Both archive diagnostic range hashes were also rechecked and remain installed. User was asked to load a fresh Fight Now match and distinguish hand blood, changed body blood with clean hands, or no visible mask change. Visual result is pending.

Research scripts and small JSON/disassembly outputs are preserved under ignored `.build/gloves-research/`. The large guest/heap reads were processed without retaining full memory dumps. A production overlay toggle has not been implemented.
