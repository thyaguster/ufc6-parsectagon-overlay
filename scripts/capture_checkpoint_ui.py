"""Render current UI previews with fixture data; never attach to a running game."""
import ctypes as c
from ctypes import wintypes as w
import json
from pathlib import Path
import re
import time
from PIL import Image

root = Path(__file__).resolve().parents[1]
folder = root / '.build' / 'publish-preview'
folder.mkdir(parents=True, exist_ok=True)
import shutil
shutil.copy2(root / 'dist/quit_menu_test.dll', folder / 'quit_menu_test.dll')
(folder / 'ufc6-quit-menu.test.ini').write_text('[Menu]\nUIScale=125\nFontSize=18\nLayoutStyle=11\nMasterPreset=14\nThemeChoice=6\nBoxStyle=3\nWindowSize=2\nWelcomeSeen=1\n')
dll = c.CDLL(str(folder / 'quit_menu_test.dll'))
u = c.WinDLL('user32', use_last_error=True)
k = c.WinDLL('kernel32', use_last_error=True)
u.CreateWindowExW.argtypes = [w.DWORD,w.LPCWSTR,w.LPCWSTR,w.DWORD,c.c_int,c.c_int,c.c_int,c.c_int,w.HWND,w.HMENU,w.HINSTANCE,c.c_void_p]
u.CreateWindowExW.restype = w.HWND
k.GetModuleHandleW.argtypes = [w.LPCWSTR]
k.GetModuleHandleW.restype = w.HMODULE
hwnd = u.CreateWindowExW(0,'STATIC','UI capture fixture',0,0,0,1920,1080,None,None,k.GetModuleHandleW(None),None)
if not hwnd:
    raise c.WinError(c.get_last_error())
dll.MenuTestStart.argtypes = [w.HWND]
dll.MenuTestStart(hwnd)
time.sleep(.5)
dll.Ufc6VulkanActive()
header = (root / 'src/menu_state.h').read_text(encoding='utf-8')
pages = re.search(r'enum \{ (PAGE_MAIN.*?) \};', header).group(1).split(', ')
tabs = re.search(r'enum \{ (TOPBAR_QUICK.*?) \};', header).group(1).split(', ')
out = root / 'docs/screenshots/checkpoint-20261129'
out.mkdir(parents=True, exist_ok=True)
manifest = []
def capture(name, page='PAGE_MAIN', tab='TOPBAR_QUICK', layout=11, fpv=0):
    dll.MenuTestLayoutStyle(layout)
    dll.MenuTestCapturePage(pages.index(page),tabs.index(tab),0,fpv)
    width,height = c.c_uint(),c.c_uint()
    dll.Ufc6MenuExtent(1920,1080,c.byref(width),c.byref(height))
    pixels = (c.c_ubyte * (width.value*height.value*4))()
    assert dll.Ufc6RenderMenu(pixels,len(pixels)), name
    Image.frombytes('RGBA',(width.value,height.value),bytes(pixels),'raw','BGRA').save(out / (name+'.png'))
    manifest.append(dict(file=name+'.png',page=page,tab=tab,layout=layout,width=width.value,height=height.value,fixture=True))
for tab,name in [('TOPBAR_QUICK','actions'),('TOPBAR_CHEATS','cheats'),('TOPBAR_PHOTO','photo'),('TOPBAR_SETTINGS','settings')]:
    capture(name,tab=tab)
capture('fpv-experimental',tab='TOPBAR_PHOTO',fpv=1)
for style,name in [(0,'classic'),(1,'topbar'),(2,'island'),(3,'sideblade'),(4,'bottomdock'),(5,'bento'),(6,'broadcast'),(7,'octagon'),(8,'top-drop-ribbon'),(9,'top-bar-flyout'),(10,'top-bento'),(11,'dynamic-octagon')]:
    capture(name,layout=style)
for page,name in [('PAGE_APPEARANCE','appearance'),('PAGE_THEME','theme'),('PAGE_FIGHTER_STATS','career-stats'),('PAGE_GAME_ICONS','game-icons'),('PAGE_CONTROLS','controls'),('PAGE_GAME_SETTINGS','game-launcher'),('PAGE_TOOLS','files-support'),('PAGE_PERFORMANCE','performance'),('PAGE_PHOTO_EFFECTS','photo-effects')]:
    capture(name,page=page,tab='TOPBAR_SETTINGS')
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(f'Captured {len(manifest)} current-renderer previews in {out}')
