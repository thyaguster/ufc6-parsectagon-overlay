"""The drawing thread must show exactly what direct drawing shows, without slowing the caller."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import statistics
import sys
import time
import worker_sync

folder=Path(sys.argv[1]).resolve()
(folder/"ufc6-quit-menu.test.ini").write_text("[Menu]\nButtonIcons=Xbox\nUIScale=100\n")
u=c.WinDLL("user32",use_last_error=True);k=c.WinDLL("kernel32",use_last_error=True)
u.CreateWindowExW.argtypes=[w.DWORD,w.LPCWSTR,w.LPCWSTR,w.DWORD]+[c.c_int]*4+[w.HWND,w.HMENU,w.HINSTANCE,c.c_void_p];u.CreateWindowExW.restype=w.HWND
u.DestroyWindow.argtypes=[w.HWND];u.PeekMessageW.argtypes=[c.POINTER(w.MSG),w.HWND,w.UINT,w.UINT,w.UINT];u.DispatchMessageW.argtypes=[c.POINTER(w.MSG)]
k.GetModuleHandleW.argtypes=[w.LPCWSTR];k.GetModuleHandleW.restype=w.HMODULE
window=u.CreateWindowExW(0,"STATIC","Hidden raster host",0,0,0,570,372,None,None,k.GetModuleHandleW(None),None)
dll=c.CDLL(str(folder/"quit_menu_test.dll"))
dll.MenuTestStart.argtypes=[w.HWND];dll.MenuTestButton.argtypes=[w.DWORD,c.c_int]
dll.Ufc6RenderMenu.argtypes=[c.c_void_p,w.DWORD];dll.Ufc6RenderMenu.restype=w.BOOL
dll.Ufc6MenuFrameId.restype=c.c_uint64
VIEW=(2560,1440)


_dispatch=worker_sync.message_pump(u,w,c)


def pump(seconds):
    """Wait, then let the menu's worker thread catch up (see worker_sync.py)."""
    worker_sync.pump(dll,seconds,_dispatch)


def present(view=VIEW):
    """One frame, calling the exports in the order the Vulkan layer does."""
    width,height,x,y=w.DWORD(),w.DWORD(),w.DWORD(),w.DWORD()
    started=time.perf_counter()
    dll.Ufc6MenuExtent(*view,c.byref(width),c.byref(height));dll.Ufc6OverlayPosition(*view,c.byref(x),c.byref(y))
    if not width.value or not dll.Ufc6RenderMenu(None,0):return None,(time.perf_counter()-started)*1000
    blend=dll.Ufc6OverlayBlend();buffer=c.create_string_buffer(width.value*height.value*4)
    assert dll.Ufc6RenderMenu(buffer,len(buffer)),"A frame was announced but could not be copied"
    elapsed=(time.perf_counter()-started)*1000
    return (width.value,height.value,x.value,y.value,blend,buffer.raw),elapsed


def settle(view=VIEW):
    """Keep presenting until the thread has nothing newer to show."""
    last=0;steady=0;frame=None
    # A time limit, not a count: on a busy PC the drawing thread can take seconds.
    until=time.monotonic()+20
    while time.monotonic()<until:
        frame,_cost=present(view);identity=dll.Ufc6MenuFrameId()
        # Idle: the thread drew the state this frame was asked for and nothing newer is waiting.
        steady=steady+1 if frame and identity==last and dll.MenuTestRasterIdle() else 0;last=identity
        if steady>=3:return frame
        time.sleep(.004)
    raise AssertionError("The drawing thread did not settle")


def compare(label,view=VIEW):
    drawn=settle(view)
    dll.MenuTestAsyncRaster(0);direct,_=present(view);dll.MenuTestAsyncRaster(1)
    assert drawn[:5]==direct[:5],(label,"geometry",drawn[:5],direct[:5])
    assert drawn[5]==direct[5],(label,"pixels differ")


try:
    dll.MenuTestStart(window);pump(.4);dll.Ufc6VulkanActive();dll.MenuTestAsyncRaster(1)
    assert present()[0] is None,"Nothing may be drawn while the menu is closed"
    pages=set()
    for layout in range(12):
        dll.MenuTestLayoutStyle(layout)
        if not (dll.MenuTestSnapshot()>>8)&1:dll.MenuTestToggle();pump(.2)
        for button in (0x40,0x40,0x4000,0x40,0x2000):
            dll.MenuTestButton(button,1);dll.MenuTestButton(button,0);pump(.06)
            if not (dll.MenuTestSnapshot()>>8)&1:dll.MenuTestToggle();pump(.2)
            compare(f"layout {layout} button {button:#x}");pages.add(dll.MenuTestPage())
    assert len(pages)>1,"The test must change pages"
    compare("720p",(1280,720));compare("4K",(3840,2160));settle()
    identity=dll.Ufc6MenuFrameId()
    for _ in range(20):present()
    assert identity and dll.Ufc6MenuFrameId()==identity,"An unchanged menu must keep its frame id"

    # Closing hides at once. Reopening must not flash the previous contents.
    dll.MenuTestToggle();pump(.2);assert present()[0] is None or not (dll.MenuTestSnapshot()>>8)&1,("Toggle did not close the menu",hex(dll.MenuTestSnapshot()),dll.MenuTestWorkerTicks())
    until=time.monotonic()+6
    while present()[0] is not None and time.monotonic()<until:pump(.05)
    assert present()[0] is None,"A closed menu is still shown"
    dll.MenuTestToggle();pump(.2)
    assert present()[0] is None,"Reopening showed a frame from the previous session"
    compare("reopened")

    direct=[];threaded=[]
    for mode,costs in ((0,direct),(1,threaded)):
        dll.MenuTestLayoutStyle(1);dll.MenuTestAsyncRaster(mode);present();pump(.1)
        for _ in range(15):
            dll.MenuTestButton(0x40,1);dll.MenuTestButton(0x40,0)
            costs.append(max(present()[1] for _ in range(3)));pump(.03)
    print(f"Worst frame after a change: direct {statistics.median(direct):.2f} ms, threaded {statistics.median(threaded):.2f} ms")
    assert statistics.median(threaded)<statistics.median(direct)/2,"The game thread is still doing the drawing"
    dll.MenuTestAsyncRaster(1)
    print("PASS: drawing thread matches direct drawing across layouts, pages and resolutions.")
finally:
    u.DestroyWindow(window)
