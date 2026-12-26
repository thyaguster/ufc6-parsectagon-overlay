"""Wait for the test DLL's worker thread instead of trusting a fixed delay.

On a busy PC the worker can miss its 16 ms timer for a long time. The menu only accepts a
button after a worker tick has seen every button released, and MenuTestToggle and controller
shortcuts are handled by the worker too. A test that waits a fixed time can then press too
early and the press is ignored. wait_worker returns once a whole worker tick has run after
the call, so everything posted or pressed before it has been handled.
"""
import time


def wait_worker(dll, dispatch=None, ticks=2, timeout=15.0):
    """Wait until `ticks` more worker ticks have started. Returns False if the worker is not
    running (before MenuTestStart, after the host window is destroyed, or an older DLL); fails
    if it stops ticking while it should be running."""
    try:
        read = dll.MenuTestWorkerTicks
    except AttributeError:
        return False
    start = read()
    if start < 0:
        return False
    until = time.monotonic() + timeout
    while read() - start < ticks:
        if read() < 0:
            return False
        if time.monotonic() >= until:
            raise AssertionError(f"The menu's worker thread did not tick for {timeout:g} s")
        if dispatch:
            dispatch()
        time.sleep(.002)
    return True


def message_pump(user32, wintypes, ctypes):
    """A function that dispatches this thread's pending window messages."""
    msg = wintypes.MSG()

    def dispatch():
        while user32.PeekMessageW(ctypes.byref(msg), None, 0, 0, 1):
            user32.TranslateMessage(ctypes.byref(msg))
            user32.DispatchMessageW(ctypes.byref(msg))
    return dispatch


def pump(dll, seconds, dispatch):
    """Return after a worker tick that ran later than the call, so anything the worker had
    to handle is done.

    Waits under 0.3 s only settle a press or a toggle, and that tick is all they need, so
    they skip the delay (it is used only while the worker is not running).
    Waits of 0.3 s or more time button holds or timeouts (shortcuts and recordings need 300
    to 800 ms), so they also wait that long, counted from a worker tick that saw the buttons:
    a button pressed before pump(dll, .7, ...) counts as held for at least 0.7 s however late
    the worker runs."""
    if seconds < .3:
        if wait_worker(dll, dispatch):
            return
    else:
        wait_worker(dll, dispatch)
    until = time.monotonic() + seconds
    while time.monotonic() < until:
        dispatch()
        time.sleep(.002)
    wait_worker(dll, dispatch)
