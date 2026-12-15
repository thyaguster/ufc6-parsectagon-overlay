$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$zig = Join-Path $projectRoot '.tools/ziglang/zig.exe'
$vulkan = Join-Path $projectRoot 'vendor/vulkan-headers/include'
if (!(Test-Path -LiteralPath $zig)) { throw 'Zig compiler missing' }
Push-Location -LiteralPath $PSScriptRoot
try {
    New-Item -ItemType Directory -Path dist -Force | Out-Null
    $u3LayerSrc = (Get-Content -LiteralPath '../ufc4/src/vulkan_menu_layer.c' -Raw).Replace('ufc4_actions_core.dll', 'ufc3_actions_core.dll').Replace('ufc4-actions-vulkan.log', 'ufc3-actions-vulkan.log')
    Set-Content -LiteralPath 'src/vulkan_menu_layer.c' -Value $u3LayerSrc -Encoding Ascii
    $u3Sources = @('../src/quit_menu.c', '../src/input_icons.c', '../src/exact_hooks.c', '../src/lobby_bridge.c', '../src/overlay_preferences.c', '../src/save_backups.c', '../src/audio_session_mute.c', '../ufc4/src/screenshot_folder.c', '../src/gamebar_shortcut.c', '../src/gamebar_monitor.c', '../src/launch_config.c', '../src/launcher_dialog.c', 'src/ufc3_compat_stubs.c')
    & $zig cc -target x86_64-windows-gnu -O2 -Wall -Wextra -shared -DUFC4_OVERLAY -Isrc -I../ufc4/src -I../src @u3Sources -lhid -lgdi32 -luser32 -lkernel32 -lshell32 -lole32 -luuid -ladvapi32 -lcomdlg32 -lwinhttp -o dist/ufc3_actions_core.dll
    if ($LASTEXITCODE) { throw 'UFC 3 core build failed' }
    & $zig cc -target x86_64-windows-gnu -O2 -Wall -Wextra -shared "-I$vulkan" -Isrc -I../ufc4/src src/vulkan_menu_layer.c ../ufc4/src/screenshot_png.c ../ufc4/src/screenshot_folder.c ../ufc4/src/vulkan_layer.def -lkernel32 -lole32 -lwindowscodecs -luuid -lshell32 -o dist/ufc3_actions_layer.dll
    if ($LASTEXITCODE) { throw 'UFC 3 layer build failed' }
    & $zig cc -target x86_64-windows-gnu -O2 -Wall -Wextra -shared src/ufc3_winmm.c src/ufc3_winmm.def -lkernel32 -o dist/winmm.dll
    if ($LASTEXITCODE) { throw 'UFC 3 bridge build failed' }
    & $zig cc -target x86_64-windows-gnu -O2 -Wall -Wextra -municode src/ufc3_restart.c -lkernel32 -lshell32 '-Wl,--subsystem,windows' -o dist/ufc3_actions_restart.exe
    if ($LASTEXITCODE) { throw 'UFC 3 restart helper build failed' }
    Copy-Item -LiteralPath src/ufc3_actions_layer.json -Destination dist/ufc3_actions_layer.json -Force
    $font = Join-Path $projectRoot 'ufc4/src/ufc4_keyboard/keyboard-art/font/BarlowCondensed-Bold.ttf'
    $kenneyZip = Join-Path $projectRoot 'ufc4/src/ufc4_keyboard/keyboard-art/kenney_kb_prompts.zip'
    $klpsZip = Join-Path $PSScriptRoot 'src/ufc23_xbox_gnf.zip'
    & python -m PyInstaller --onefile --noconfirm --clean --exclude-module numpy --name ufc3_keycap_sync --paths src --paths ../ufc4/src --paths ../ufc4/src/ufc4_keyboard "--add-data=$font;ufc4_keyboard/keyboard-art/font" "--add-data=$kenneyZip;ufc4_keyboard/keyboard-art" "--add-data=$klpsZip;." --distpath dist --workpath (Join-Path $PSScriptRoot '.build/ufc3-keycap') --specpath (Join-Path $PSScriptRoot '.build') src/ufc3_keycap_sync.py
    if ($LASTEXITCODE) { throw 'UFC 3 keyboard sync helper build failed' }
    Write-Host 'Built UFC 3 overlay in dist.'
}
finally {
    Pop-Location
}
