"""Guided overlay test: checks what a script can check, and asks the tester about the rest.

    python scripts/guided_test.py [GAME_FOLDER ...]   test these installs (they are remembered)
    python scripts/guided_test.py                     choose from the remembered installs
    python scripts/guided_test.py --self-test         test this script without a game

Every run writes .build/guided-test/<time>-<port>/ with report.md (results), debug.log (everything
that happened, with times) and the screenshots. Nothing is uploaded. The script never changes game
or overlay files, never closes the game, and only sends F10, Tab, Down and Esc, and only while the
game is the active window.

On Southpaw and KytyPS5-UFC6 it offers to switch the emulator to low settings for the test (720p,
PS5 Pro off, less detail). The original values are saved in .build/guided-test/settings-to-restore.json
first and put back when the game and launcher have closed, or at the next start if the test was cut off.
"""
from __future__ import annotations

import configparser
import ctypes
import ctypes.wintypes as w
from dataclasses import dataclass, field
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import winreg

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / ".build" / "guided-test"
PORTS_FILE = OUTPUT / "ports.json"
PASS, FAIL, SKIP, INFO = "PASS", "FAIL", "SKIPPED", "INFO"
VK_TAB, VK_ESCAPE, VK_DOWN, VK_F10 = 0x09, 0x1B, 0x28, 0x79


# ---------------------------------------------------------------- ports

@dataclass
class Port:
    name: str
    folder: Path
    games: tuple            # process names, lower case
    launcher: Path
    log: str = "ufc6-quit-menu.log"
    ini: str = "ufc6-quit-menu.ini"
    core: str = "version.dll"
    hook_ok: str = r"Controller hooks installed"
    hook_bad: str = r"no hooks installed|Hook installation failed"
    manifest: str = ""      # section of dist/release.json
    before_start: str = ""

    @property
    def slug(self) -> str:
        return re.sub(r"[^a-z0-9]+", "-", self.name.lower()).strip("-")


def identify(folder: Path) -> Port | None:
    """Recognize an install by its files."""
    if (folder / "southpaw.exe").is_file():
        return Port("Southpaw", folder, ("southpaw.exe",), folder / "southpaw.exe",
                    hook_ok=r"Southpaw: verified SysV pad-read input capture installed",
                    hook_bad=r"Southpaw input hook unavailable")
    if (folder / "UFC6-Launcher.exe").is_file() and (folder / "kyty_emulator.exe").is_file():
        return Port("KytyPS5-UFC6", folder, ("kyty_emulator.exe",), folder / "UFC6-Launcher.exe",
                    hook_ok=r"Controller hooks installed for KytyPS5-UFC6", manifest="new_engine",
                    before_start="In the launcher, Settings > Game > Online mode (Parsectagon) must be on.\n")
    for leaf, label, section in (("UFC 6 novo.exe", "PORTHEON UFC 6 (PS5 Pro)", "new_engine"),
                                 ("UFC 6.exe", "PORTHEON UFC 6 (Original)", "")):
        if (folder / leaf).is_file():
            games = (leaf.lower(), "ufc 6 parsec.exe") if section == "" else (leaf.lower(),)
            return Port(label, folder, games, folder.parent / "UFC6.exe", manifest=section,
                        before_start="Choose this engine in the launcher: " + label + ".\n")
    if (folder / "sacredfire-game.exe").is_file():
        return Port("PORTHEON UFC 4", folder, ("sacredfire-game.exe",), folder.parent / "UFC4.exe",
                    log="ufc4-quit-menu.log", ini="ufc4-quit-menu.ini", core="ufc4_actions_core.dll",
                    hook_ok=r"overlay running with SDL3 input hooks", hook_bad=r"Hook installation failed",
                    manifest="ufc4")
    return None


def find_ports(folder: Path) -> list[Port]:
    """Accept an install folder, or a PORTHEON games folder that holds several."""
    places = [folder, *(folder / part for part in
              ("bin", "novo", "UFC6/bin", "UFC6/novo", "UFC4/bin", "games/UFC6/bin", "games/UFC6/novo", "games/UFC4/bin"))]
    return [port for port in map(identify, places) if port]


def load_ports() -> list[Port]:
    try:
        saved = json.loads(PORTS_FILE.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return []
    return [port for port in (identify(Path(item)) for item in saved) if port]


def save_ports(ports: list[Port]) -> None:
    OUTPUT.mkdir(parents=True, exist_ok=True)
    PORTS_FILE.write_text(json.dumps([str(port.folder) for port in ports], indent=1), encoding="utf-8")


# ---------------------------------------------------------------- low settings for the test

PENDING = OUTPUT / "settings-to-restore.json"
SOUTHPAW_SETTINGS = Path(os.environ.get("LOCALAPPDATA", "")) / "brotsKytyPS5" / "settings" / "Kyty.ini"
FORK_KEY = r"Software\UFC6-Kyty-Launcher"
# Southpaw keeps one numbered entry per game in [GameConfigurations].
SOUTHPAW_FAST = {"screen_resolution": "1280x720", "output_lines": "720", "pro_enabled": "false", "frame_gen": "0"}
# The fork launcher's lists start at 0: output 720p, render 360p, shadows Quarter.
FORK_FAST = {"launch.pro": 0, "launch.output2": 0, "launch.res3d": 0, "launch.shadowq": 1, "launch.crowd": 0,
             "launch.dof": 0, "launch.blur": 0, "launch.film_grain": 0}


class FastSettings:
    """Low emulator settings for the test. Saves only the values it changes, and puts back only those."""

    def __init__(self, kind: str, target: str):
        self.kind, self.target = kind, target

    @staticmethod
    def for_port(port: Port) -> "FastSettings | None":
        if port.name == "Southpaw" and SOUTHPAW_SETTINGS.is_file():
            return FastSettings("southpaw", str(SOUTHPAW_SETTINGS))
        if port.name == "KytyPS5-UFC6":
            return FastSettings("fork", FORK_KEY)
        return None

    # Southpaw: Qt ini text, edited line by line so everything else stays byte for byte.
    def _southpaw_lines(self):
        text = Path(self.target).read_bytes().decode("utf-8")
        lines = text.split("\n")
        names = [re.match(r"(\d+)\\name=(.*)", line) for line in lines]
        entry = next((m.group(1) for m in names if m and re.search(r"UFC.*6", m.group(2))), None)
        if entry is None:
            raise ValueError("no UFC 6 entry in Southpaw's settings")
        return lines, entry

    def _southpaw_set(self, values: dict) -> dict:
        lines, entry = self._southpaw_lines()
        old = {}
        for key, value in values.items():
            prefix = f"{entry}\\{key}="
            index = next((i for i, line in enumerate(lines) if line.startswith(prefix)), None)
            old[key] = None if index is None else lines[index][len(prefix):].rstrip("\r")
            if value is None:
                if index is not None:
                    del lines[index]
            elif index is None:
                anchor = max(i for i, line in enumerate(lines) if line.startswith(f"{entry}\\"))
                lines.insert(anchor + 1, prefix + value + ("\r" if lines[anchor].endswith("\r") else ""))
            else:
                lines[index] = prefix + value + ("\r" if lines[index].endswith("\r") else "")
        temp = Path(self.target + ".guided-test")
        temp.write_bytes("\n".join(lines).encode("utf-8"))
        os.replace(temp, self.target)
        return old

    def _fork_set(self, values: dict) -> dict:
        old = {}
        with winreg.CreateKeyEx(winreg.HKEY_CURRENT_USER, self.target, 0, winreg.KEY_READ | winreg.KEY_WRITE) as key:
            for name, value in values.items():
                try:
                    old[name] = winreg.QueryValueEx(key, name)[0]
                except FileNotFoundError:
                    old[name] = None
                if value is None:
                    if old[name] is not None:
                        winreg.DeleteValue(key, name)
                else:
                    winreg.SetValueEx(key, name, 0, winreg.REG_DWORD, int(value))
        return old

    def _set(self, values: dict) -> dict:
        return self._southpaw_set(values) if self.kind == "southpaw" else self._fork_set(values)

    def apply(self, port_name: str) -> str:
        fast = SOUTHPAW_FAST if self.kind == "southpaw" else FORK_FAST
        # Save the originals before changing anything, so a crash in between still leaves a way back.
        original = {key: self.read(key) for key in fast}
        OUTPUT.mkdir(parents=True, exist_ok=True)
        PENDING.write_text(json.dumps({"port": port_name, "kind": self.kind, "target": self.target,
                                       "values": original}, indent=1), encoding="utf-8")
        self._set(fast)
        return ", ".join(f"{key}={value}" for key, value in fast.items())

    def read(self, key):
        if self.kind == "southpaw":
            lines, entry = self._southpaw_lines()
            prefix = f"{entry}\\{key}="
            return next((line[len(prefix):].rstrip("\r") for line in lines if line.startswith(prefix)), None)
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, self.target) as handle:
                return winreg.QueryValueEx(handle, key)[0]
        except FileNotFoundError:
            return None

    @staticmethod
    def restore_pending() -> str:
        """Put back the values saved in PENDING. Returns what was done, or an empty string."""
        try:
            saved = json.loads(PENDING.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return ""
        FastSettings(saved["kind"], saved["target"])._set(saved["values"])
        PENDING.unlink()
        return f"{saved['port']}: your emulator settings were put back."


def running(name: str) -> bool:
    out = subprocess.run(["tasklist", "/FI", f"IMAGENAME eq {name}", "/NH", "/FO", "CSV"],
                         capture_output=True, text=True, creationflags=0x08000000).stdout
    return f'"{name.lower()}"' in out.lower()


# ---------------------------------------------------------------- files

def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build_version(core: Path) -> str:
    found = re.search(rb"Overlay build ([0-9]+\.[0-9]+\.[0-9]+)", core.read_bytes())
    return found.group(1).decode() if found else "unknown"


def compare_files(port: Port, manifest: dict) -> tuple[list[str], list[str]]:
    """Names that match and differ from dist/release.json. The shared runtime DLL differs per engine."""
    section = manifest.get(port.manifest) or manifest if port.manifest else manifest
    expected = dict(section.get("companion_files", {}))
    if port.core == "version.dll":
        expected["version.dll"] = section.get("dll_sha256") or manifest.get("dll_sha256")
    if port.name == "Southpaw":     # installed by hand, without the startup bridge
        expected.pop("libwinpthread-1.dll", None)
        expected.pop("winmm.dll", None)
    good, bad = [], []
    for name, digest in expected.items():
        path = port.folder / name
        (good if path.is_file() and digest and sha256(path) == digest.lower() else bad).append(name)
    return good, bad


KEY_NAMES = {8: "Backspace", 9: "Tab", 13: "Enter", 32: "Space", 33: "Page Up", 34: "Page Down", 35: "End",
             36: "Home", 37: "Left", 38: "Up", 39: "Right", 40: "Down", 45: "Insert", 46: "Delete"}


def key_name(value: int) -> str:
    key = value & 255
    if not key:
        return "no key"
    name = KEY_NAMES.get(key) or (f"F{key - 0x6F}" if 0x70 <= key <= 0x87 else
                                  chr(key) if 0x30 <= key <= 0x5A else f"key {key:#x}")
    mods = [label for bit, label in ((0x100, "Ctrl"), (0x200, "Alt"), (0x400, "Shift")) if value & bit]
    return "+".join([*mods, name])


def modifier_bits() -> dict[str, int]:
    """KEY_CTRL and friends, read from the source so this file cannot fall behind."""
    text = "".join(path.read_text(encoding="utf-8", errors="replace") for path in (ROOT / "src").glob("*.h"))
    return {name: int(value.rstrip("uU"), 0) for name, value in
            re.findall(r"KEY_(CTRL|ALT|SHIFT)\s*=?\s*(0x[0-9a-fA-F]+[uU]?|\d+[uU]?)", text)}


def setting(port: Port, section: str, name: str) -> str | None:
    parser = configparser.ConfigParser(interpolation=None, strict=False)
    raw = (port.folder / port.ini)
    if not raw.is_file():
        return None
    data = raw.read_bytes()
    text = data.decode("utf-16" if data[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig", errors="replace")
    try:
        parser.read_string(text)
        return parser.get(section, name, fallback=None)
    except configparser.Error:
        return None


def fight_speed_key(port: Port) -> str:
    value = setting(port, "Keybinds", "FightSpeedKey")
    if value is None:
        return "F12" if port.name == "KytyPS5-UFC6" else "F2"
    try:
        return key_name(int(value, 0))
    except ValueError:
        return "the key set in Settings > Keybinds"


# ---------------------------------------------------------------- overlay log

class LogTail:
    """Follow the overlay's log, also when it starts a new file at its size limit."""

    def __init__(self, path: Path, on_line=None):
        self.path, self.on_line = path, on_line
        self.offset = path.stat().st_size if path.is_file() else 0
        self.rest = b""
        self.lines: list[tuple[float, str]] = []

    def poll(self) -> None:
        try:
            size = self.path.stat().st_size
            if size < self.offset:
                self.offset, self.rest = 0, b""
            if size == self.offset:
                return
            with self.path.open("rb") as file:
                file.seek(self.offset)
                data = file.read()
        except OSError:
            return
        self.offset += len(data)
        *complete, self.rest = (self.rest + data).split(b"\n")
        for raw in complete:
            line = raw.decode("utf-8", errors="replace").strip()
            if line:
                self.lines.append((time.time(), line))
                if self.on_line:
                    self.on_line(line)

    def mark(self) -> int:
        self.poll()
        return len(self.lines)

    def find(self, pattern: str, since: int = 0) -> str | None:
        self.poll()
        return next((line for _, line in self.lines[since:] if re.search(pattern, line)), None)

    def session(self) -> int:
        """Where the newest game session starts. Southpaw's launcher writes a session of its own first."""
        self.poll()
        for index in range(len(self.lines) - 1, -1, -1):
            if re.search(r"(quit menu|overlay) loaded inside", self.lines[index][1]):
                return index
        return 0


# ---------------------------------------------------------------- Windows

user32 = ctypes.WinDLL("user32", use_last_error=True)
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
psapi = ctypes.WinDLL("psapi", use_last_error=True)
ENUM = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
MONITOR_ENUM = ctypes.WINFUNCTYPE(w.BOOL, w.HMONITOR, w.HDC, ctypes.POINTER(w.RECT), w.LPARAM)
user32.EnumWindows.argtypes = [ENUM, w.LPARAM]
user32.GetWindowThreadProcessId.argtypes = [w.HWND, ctypes.POINTER(w.DWORD)]
user32.GetClassNameW.argtypes = [w.HWND, w.LPWSTR, ctypes.c_int]
user32.IsWindowVisible.argtypes = user32.IsIconic.argtypes = user32.IsHungAppWindow.argtypes = [w.HWND]
user32.GetForegroundWindow.restype = w.HWND
user32.SetForegroundWindow.argtypes = [w.HWND]
user32.GetWindowRect.argtypes = [w.HWND, ctypes.POINTER(w.RECT)]
user32.EnumDisplayMonitors.argtypes = [w.HDC, ctypes.c_void_p, MONITOR_ENUM, w.LPARAM]
kernel32.OpenProcess.restype = w.HANDLE
kernel32.OpenProcess.argtypes = [w.DWORD, w.BOOL, w.DWORD]
kernel32.CloseHandle.argtypes = [w.HANDLE]
kernel32.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, ctypes.POINTER(w.DWORD)]
kernel32.GetProcessTimes.argtypes = [w.HANDLE] + [ctypes.POINTER(w.FILETIME)] * 4


class MemoryCounters(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("faults", w.DWORD), *((name, ctypes.c_size_t) for name in
                ("peak_working", "working", "a", "b", "c", "d", "private", "peak_private"))]


psapi.GetProcessMemoryInfo.argtypes = [w.HANDLE, ctypes.POINTER(MemoryCounters), w.DWORD]


def process_info(pid: int) -> dict | None:
    handle = kernel32.OpenProcess(0x1000, False, pid)   # query limited information
    if not handle:
        return None
    try:
        path, size = ctypes.create_unicode_buffer(1024), w.DWORD(1024)
        if not kernel32.QueryFullProcessImageNameW(handle, 0, path, ctypes.byref(size)):
            return None
        times = [w.FILETIME() for _ in range(4)]
        kernel32.GetProcessTimes(handle, *map(ctypes.byref, times))
        created, ended, kernel, user = ((t.dwHighDateTime << 32 | t.dwLowDateTime) / 1e7 for t in times)
        memory = MemoryCounters(cb=ctypes.sizeof(MemoryCounters))
        psapi.GetProcessMemoryInfo(handle, ctypes.byref(memory), memory.cb)
        return {"path": Path(path.value), "created": created, "ended": ended, "cpu": kernel + user,
                "working_mb": memory.working >> 20, "private_mb": memory.private >> 20}
    finally:
        kernel32.CloseHandle(handle)


def game_window(port: Port) -> tuple[int, int] | None:
    """(window, process) of the newest running game in this folder. Southpaw's launcher has the same name."""
    found = []

    def visit(window, _):
        name = ctypes.create_unicode_buffer(80)
        user32.GetClassNameW(window, name, 80)
        if name.value == "SDL_app" and user32.IsWindowVisible(window):
            pid = w.DWORD()
            user32.GetWindowThreadProcessId(window, ctypes.byref(pid))
            info = process_info(pid.value)
            if info and info["path"].name.lower() in port.games and info["path"].parent == port.folder:
                found.append((info["created"], window, pid.value))
        return True

    user32.EnumWindows(ENUM(visit), 0)
    return max(found)[1:] if found else None


def monitors() -> list[tuple[int, int, int, int]]:
    result = []

    def visit(_monitor, _dc, rect, _):
        box = rect.contents
        result.append((box.left, box.top, box.right, box.bottom))
        return True

    user32.EnumDisplayMonitors(None, None, MONITOR_ENUM(visit), 0)
    return result


def window_box(window: int) -> tuple[int, int, int, int]:
    rect = w.RECT()
    user32.GetWindowRect(window, ctypes.byref(rect))
    return rect.left, rect.top, rect.right, rect.bottom


def tap(key: int) -> None:
    extended = 1 if key == VK_DOWN else 0
    scan = user32.MapVirtualKeyW(key, 0)
    user32.keybd_event(key, scan, extended, 0)
    time.sleep(.09)
    user32.keybd_event(key, scan, extended | 2, 0)


def crashes_since(when: datetime, names: tuple) -> list[str]:
    """Application crashes and hangs that Windows recorded for the game."""
    script = ("Get-WinEvent -ErrorAction SilentlyContinue -FilterHashtable @{LogName='Application';"
              f"Id=1000,1002;StartTime='{when:%Y-%m-%dT%H:%M:%S}'}} | ForEach-Object {{ ($_.Message -split \"`n\")[0] }}")
    try:
        result = subprocess.run(["powershell.exe", "-NoProfile", "-Command", script], capture_output=True, text=True,
                                timeout=40, creationflags=subprocess.CREATE_NO_WINDOW)
    except (OSError, subprocess.TimeoutExpired):
        return []
    return [line.strip() for line in result.stdout.splitlines() if any(name in line.lower() for name in names)]


# ---------------------------------------------------------------- results

@dataclass
class Report:
    folder: Path
    title: str
    results: list = field(default_factory=list)
    started: datetime = field(default_factory=datetime.now)

    def __post_init__(self):
        self.folder.mkdir(parents=True, exist_ok=True)
        self.lock = threading.Lock()
        self.debug(f"{self.title}: test started")

    def debug(self, text: str) -> None:
        with self.lock, (self.folder / "debug.log").open("a", encoding="utf-8") as file:
            file.write(f"{datetime.now():%H:%M:%S.%f}"[:-3] + f"  {text}\n")

    def add(self, state: str, name: str, detail: str = "", by: str = "script") -> None:
        self.results.append((state, name, detail, by))
        self.debug(f"RESULT {state}: {name}" + (f" - {detail}" if detail else ""))
        self.write()

    def write(self, finished: bool = False) -> None:
        counts = {state: sum(row[0] == state for row in self.results) for state in (PASS, FAIL, SKIP)}
        lines = [f"# {self.title}", "",
                 f"{self.started:%Y-%m-%d %H:%M} · {counts[PASS]} passed, {counts[FAIL]} failed, {counts[SKIP]} skipped"
                 + ("" if finished else " · **not finished**"), "",
                 "| Result | Check | By | Details |", "|---|---|---|---|"]
        for state, name, detail, by in self.results:
            cells = (f"**{state}**" if state == FAIL else state, name, by, detail)
            lines.append("| " + " | ".join(str(cell).replace("|", "/").replace("\n", " ") for cell in cells) + " |")
        shots = sorted(self.folder.glob("*.png"))
        if shots:
            lines += ["", "## Screenshots", "", *(f"- [{shot.stem}]({shot.name})" for shot in shots)]
        lines += ["", "The full record, with times, is in [debug.log](debug.log)."]
        (self.folder / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


# ---------------------------------------------------------------- tester window

class Panel:
    """Instructions and answer buttons. It runs on the main thread; the test runs on another."""

    COLORS = {"bg": "#0c0f16", "text": "#f4f4f6", "dim": "#9aa3b2", "yes": "#1f7a4d", "no": "#a3293a", "other": "#2a3140"}

    def __init__(self):
        import tkinter as tk
        self.tk, self.jobs, self.answers = tk, queue.Queue(), queue.Queue()
        self.root = root = tk.Tk()
        root.title("Overlay guided test")
        root.configure(bg=self.COLORS["bg"], padx=22, pady=18)
        root.attributes("-topmost", True)
        self.head = tk.Label(root, bg=self.COLORS["bg"], fg=self.COLORS["dim"], font=("Segoe UI", 11), anchor="w")
        self.body = tk.Label(root, bg=self.COLORS["bg"], fg=self.COLORS["text"], font=("Segoe UI", 15), anchor="nw",
                             justify="left", wraplength=560)
        self.note = tk.Entry(root, bg="#161b26", fg=self.COLORS["text"], insertbackground="white", relief="flat",
                             font=("Segoe UI", 12))
        self.note_label = tk.Label(root, text="Note (optional)", bg=self.COLORS["bg"], fg=self.COLORS["dim"],
                                   font=("Segoe UI", 10), anchor="w")
        self.buttons = tk.Frame(root, bg=self.COLORS["bg"])
        self.head.pack(fill="x")
        self.body.pack(fill="both", expand=True, pady=(8, 12))
        self.buttons.pack(side="bottom", fill="x")
        self.note.pack(side="bottom", fill="x", pady=(0, 12), ipady=5)
        self.note_label.pack(side="bottom", fill="x")
        self.place(None)
        root.protocol("WM_DELETE_WINDOW", lambda: self.answer("stop"))
        root.after(40, self.pump)

    def place(self, avoid):
        """Use a monitor the game is not on. With one monitor, use the top right corner."""
        width, height = 610, 520
        free = [box for box in monitors() if not avoid or not (box[0] <= (avoid[0] + avoid[2]) // 2 < box[2]
                                                             and box[1] <= (avoid[1] + avoid[3]) // 2 < box[3])]
        left, top, right, _bottom = (free if avoid and free else monitors())[0]
        self.root.geometry(f"{width}x{height}+{right - width - 40}+{top + 40}" if not (avoid and free)
                           else f"{width}x{height}+{left + 80}+{top + 80}")

    def pump(self):
        while not self.jobs.empty():
            job = self.jobs.get()
            if job is None:
                self.root.destroy()
                return
            job()
        self.root.after(40, self.pump)

    def answer(self, value):
        self.answers.put((value, self.note.get().strip()))

    def show(self, head, body, buttons=()):
        def job():
            self.head["text"], self.body["text"] = head, body
            self.note.delete(0, "end")
            for child in self.buttons.winfo_children():
                child.destroy()
            width = max(self.root.winfo_width(), 610) - 44
            row, used = None, 0
            for value, label in buttons:
                color = self.COLORS.get(value, self.COLORS["other"])

                def make():
                    return self.tk.Button(row, text=label, command=lambda v=value: self.answer(v), bg=color, fg="white",
                                          activebackground=color, activeforeground="white", relief="flat", padx=16,
                                          pady=9, font=("Segoe UI", 12))

                button = make() if row else None
                if button is None or used + button.winfo_reqwidth() > width:     # start another row
                    if button:
                        button.destroy()
                    row, used = self.tk.Frame(self.buttons, bg=self.COLORS["bg"]), 0
                    row.pack(fill="x", pady=(0, 8))
                    button = make()
                button.pack(side="left", padx=(0, 10))
                used += button.winfo_reqwidth() + 10
            self.root.deiconify()
        self.jobs.put(job)

    def move_away_from(self, box):
        self.jobs.put(lambda: self.place(box))

    def close(self):
        self.jobs.put(None)


class Stopped(Exception):
    pass


# ---------------------------------------------------------------- the test

class Run:
    def __init__(self, port: Port, panel: Panel, expected: str, manifest: dict):
        self.port, self.panel, self.expected, self.manifest = port, panel, expected, manifest
        self.report = Report(OUTPUT / f"{datetime.now():%Y%m%d-%H%M%S}-{port.slug}", f"{port.name}: overlay test")
        self.log = LogTail(port.folder / port.log, lambda line: self.report.debug("overlay | " + line))
        self.window = self.pid = 0
        self.step, self.total = 0, 11
        self.samples: list[tuple[float, dict]] = []
        self.frozen = 0.0
        self.loaded = False
        self.fast: FastSettings | None = None
        self.done = threading.Event()

    # helpers
    def head(self):
        return f"{self.port.name}   ·   step {min(self.step, self.total)} of {self.total}"

    def ask(self, text, buttons, until=None):
        """Show a step and wait for a button, or for until() to see the result in the log."""
        while not self.panel.answers.empty():
            self.panel.answers.get()
        self.panel.show(self.head(), text, (*buttons, ("stop", "Stop")))
        self.report.debug("ASK " + text.replace("\n", " "))
        while True:
            self.log.poll()
            try:
                value, note = self.panel.answers.get(timeout=.25)
            except queue.Empty:
                if until and until():
                    self.report.debug("ANSWER seen in the overlay log")
                    return "seen", ""
                continue
            self.report.debug(f"ANSWER {value}" + (f" - {note}" if note else ""))
            if value == "stop":
                raise Stopped
            return value, note

    def question(self, name, text, yes="Yes, it works", no="No"):
        self.step += 1
        self.focus()
        value, note = self.ask(text, (("yes", yes), ("no", no), ("skip", "Skip")))
        if value == "no":
            self.shot("problem-" + re.sub(r"[^a-z0-9]+", "-", name.lower())[:40])
        self.report.add({"yes": PASS, "no": FAIL}.get(value, SKIP), name, note, "you")

    def focus(self) -> bool:
        """Bring the game to the front. Keys are only sent when this worked."""
        if not self.window or not user32.IsWindowVisible(self.window):
            return False
        for _ in range(8):
            if user32.GetForegroundWindow() == self.window:
                return True
            user32.SetForegroundWindow(self.window)
            time.sleep(.2)
        return False

    def key(self, key, label) -> bool:
        if user32.GetForegroundWindow() != self.window:
            self.report.debug(f"KEY {label} not sent: the game is not the active window")
            return False
        self.report.debug("KEY " + label)
        tap(key)
        return True

    def wait_log(self, pattern, since, seconds=6.0):
        until = time.monotonic() + seconds
        while time.monotonic() < until:
            line = self.log.find(pattern, since)
            if line:
                return line
            time.sleep(.1)
        return None

    def shot(self, name):
        from PIL import ImageGrab
        try:
            image = ImageGrab.grab(window_box(self.window), all_screens=True)
        except (OSError, ValueError) as error:
            self.report.debug(f"SCREENSHOT {name} failed: {error}")
            return False
        image.thumbnail((1600, 1600))
        image.save(self.report.folder / f"{len(list(self.report.folder.glob('*.png'))) + 1:02d}-{name}.png")
        low, high = image.convert("L").getextrema()
        self.report.debug(f"SCREENSHOT {name} brightness {low}-{high}")
        return high - low > 12

    def watch(self):
        """Once per second: memory, CPU and freezes. Runs until the test ends."""
        last = None
        while not self.done.wait(1):
            info = process_info(self.pid) if self.pid else None
            if not info or info["ended"]:
                continue
            now = time.monotonic()
            hung = bool(user32.IsHungAppWindow(self.window))
            if hung:
                # A game that is still loading often does not answer Windows. Count only what comes after that.
                if self.loaded:
                    self.frozen += 1
                self.report.debug("GAME not responding" + ("" if self.loaded else " (still loading, not counted)"))
            if last is None or now - last[0] >= 5:
                cpu = "" if last is None else f" cpu {100 * (info['cpu'] - last[1]) / (now - last[0]):.0f}% of one core"
                self.report.debug(f"GAME memory {info['working_mb']} MB, private {info['private_mb']} MB{cpu}")
                last = (now, info["cpu"])
                self.samples.append((now, info))

    # steps
    def check_files(self):
        version = build_version(self.port.folder / self.port.core)
        self.report.add(PASS if version == self.expected else FAIL, "Overlay version",
                        f"{version}, expected {self.expected}")
        good, bad = compare_files(self.port, self.manifest)
        self.report.add(FAIL if bad else PASS, "Overlay files match the build",
                        "different: " + ", ".join(bad) if bad else f"{len(good)} files")
        ini = self.port.folder / self.port.ini
        if ini.is_file():
            shutil.copy2(ini, self.report.folder / ("settings-before-" + ini.name))

    def start_game(self):
        self.step += 1
        running = game_window(self.port)
        if running:
            self.report.add(INFO, "The game was already running", "Its startup is checked from the existing log.")
            self.log.offset = max(0, self.log.offset - 60000)
        else:
            self.offer_fast_settings()
            value, _ = self.ask("I will open the launcher.\n\n" + self.port.before_start +
                                "Then start UFC yourself and wait. This page continues when the overlay has loaded.",
                                (("other", "Open launcher"), ("self", "I'll open it myself")))
            if value == "other":
                self.report.debug(f"START {self.port.launcher}")
                try:
                    subprocess.Popen([str(self.port.launcher)], cwd=self.port.launcher.parent)
                except OSError as error:
                    self.report.debug(f"START failed: {error}")
        loaded = lambda: bool(game_window(self.port) and self.log.find(r"^Ready\.", self.log.session())
                              and self.log.find(r"Vulkan in-frame rendering active", self.log.session()))
        value, note = self.ask("Waiting for the game and the overlay...\n\n" + self.port.before_start +
                               "\nChoose \"The overlay is not loading\" only if the game already shows a picture.",
                               (("no", "The overlay is not loading"),), loaded)
        self.report.add(PASS if value == "seen" else FAIL, "The overlay loads with the game", note)
        found = game_window(self.port)
        if not found:
            raise Stopped
        self.window, self.pid = found
        self.panel.move_away_from(window_box(self.window))
        threading.Thread(target=self.watch, daemon=True).start()

    def offer_fast_settings(self):
        fast = FastSettings.for_port(self.port)
        if not fast:
            return
        value, _ = self.ask("To make the test faster, I can switch the emulator to low settings until the test ends: "
                            "720p, PS5 Pro off, less detail.\n\nYour own settings come back when the game and the "
                            "launcher have closed.", (("fast", "Use low settings"), ("keep", "Keep my settings")))
        if value != "fast":
            return
        try:
            changed = fast.apply(self.port.name)
        except (OSError, ValueError) as error:
            self.report.add(INFO, "Low settings were not used", str(error))
            return
        self.fast = fast
        self.report.add(INFO, "Low emulator settings during the test", changed)

    def restore_settings(self):
        if not self.fast:
            return
        launcher = self.port.launcher.name
        if running(launcher) or (self.pid and not (process_info(self.pid) or {"ended": 1})["ended"]):
            value, _ = self.ask(f"Close the game and {launcher} so I can put your emulator settings back.\n\n"
                                "This page continues when they have closed.",
                                (("later", "Put them back next time"),),
                                lambda: not running(launcher) and not any(running(name) for name in self.port.games))
            if value != "seen":
                self.report.add(INFO, "Emulator settings not put back yet",
                                "They are put back the next time the tester starts.", "you")
                return
        try:
            self.report.add(PASS, "Emulator settings put back", FastSettings.restore_pending() or "nothing was saved")
        except (OSError, ValueError) as error:
            self.report.add(FAIL, "Emulator settings put back", f"{error}. The originals are in {PENDING.name}.")

    def check_startup(self):
        start = self.log.session()
        logged = self.log.find(r"^Overlay build", start)
        self.report.add(PASS if logged and self.expected in logged else FAIL, "The game runs this version", logged or "not logged")
        until = time.monotonic() + 8
        while time.monotonic() < until and not self.log.find(self.port.hook_ok + "|" + self.port.hook_bad, start):
            time.sleep(.2)
        bad = None if self.port.name == "PORTHEON UFC 4" else self.log.find(self.port.hook_bad, start)
        good = self.log.find(self.port.hook_ok, start)
        self.report.add(PASS if good and not bad else FAIL, "Controller input is hooked", bad or good or "no hook line in the log")

    def keyboard_tour(self):
        self.step += 1
        self.ask("Go to the game's main menu and leave the overlay closed.\n\nThen press Start and keep your hands off "
                 "the keyboard, mouse and controller for about 15 seconds. I will open the overlay, go through its tabs "
                 "and close it.", (("yes", "Start"),))
        self.loaded = True
        self.panel.show(self.head(), "Hands off, testing...")
        if not self.focus():
            self.report.add(SKIP, "Keyboard test", "The game did not come to the front.")
            return
        time.sleep(.6)
        self.shot("game-menu")
        before = self.log.mark()
        self.key(VK_F10, "F10")
        opened = self.wait_log(r"^Menu opened", before)
        self.report.add(PASS if opened else FAIL, "F10 opens the overlay")
        if not opened:
            self.shot("overlay-did-not-open")
            return
        time.sleep(1)
        visible = self.shot("overlay-open")
        for tab in range(1, 5):
            if not self.key(VK_TAB, "Tab"):
                break
            time.sleep(.7)
            self.shot(f"tab-{tab}")
        for _ in range(3):
            self.key(VK_DOWN, "Down")
            time.sleep(.25)
        self.shot("moved-down")
        if not visible:
            self.report.add(INFO, "Screenshots are blank", "Windows did not let the script capture this game.")
        before = self.log.mark()
        for _ in range(3):
            self.key(VK_ESCAPE, "Esc")
            if self.wait_log(r"^Resume selected", before, 1.5):
                break
        self.report.add(PASS if self.log.find(r"^Resume selected", before) else FAIL, "Esc closes the overlay")
        time.sleep(.8)
        self.shot("after-closing")

    def controller(self):
        self.step += 1
        self.focus()
        before = self.log.mark()
        value, note = self.ask("Stay on the game's main menu.\n\nOn the controller, hold LB + RB + Menu for about one "
                               "second to open the overlay. If you changed that shortcut, use yours.\n\nIf the Parsectagon "
                               "lobby opens instead, close it, go back to the Play tab and try again.",
                               (("no", "It doesn't open"), ("skip", "Skip")),
                               # Page 37 is the lobby, which the game's own Online tab opens without the shortcut.
                               lambda: bool(self.log.find(r"event=tools_opened(?!.* page=37 )", before)))
        if self.log.find(r"^Online tab selected", before):
            self.report.add(INFO, "The lobby opened during the shortcut step",
                            "The game moved to its Online tab, so LB or RB may have reached the game.")
        self.report.add({"seen": PASS, "no": FAIL}.get(value, SKIP), "The controller opens the overlay", note,
                        "script" if value == "seen" else "you")
        if value == "skip":
            return
        self.question("The game's menu stays still behind the overlay",
                      "With the controller, move around the overlay: D-pad, left stick, LB and RB, A to open a page.\n\n"
                      "Watch the game's menu behind it. Does it stay completely still?", "Yes, it stays still", "No, it moves")
        if self.port.name == "Southpaw":
            line = self.log.find(r"guest pad packets neutralized", self.log.session())
            self.report.add(PASS if line else FAIL, "Southpaw input was blocked while the overlay was open", line or "not logged")
        self.question("The controller works in the game after closing",
                      "Press B until the overlay closes, then move around the game's own menu.\n\nDoes the controller "
                      "work normally there, with no stuck button?")

    def menus(self):
        self.question("The lobby loads",
                      "Open the overlay and go to the Parsectagon lobby. Only look: don't create or join a room.\n\n"
                      "Does it load and show rooms, or say that there are none?")
        self.question("Back on the account page",
                      "1. In the lobby, open Account and go back. You should return to the lobby.\n"
                      "2. In Settings, open Parsectagon account and go back. You should return to Settings.\n\n"
                      "Try both the B button and the Back row. Is it right every time?")

    def fight(self):
        key = fight_speed_key(self.port)
        before = self.log.mark()
        self.question("Overlay in a fight",
                      "Start any offline fight.\n\nOpen the overlay during the fight, move around, and close it.\n\n"
                      "Is the fight unaffected by those presses, with no stutter or flicker?")
        self.question("Fight speed shortcut",
                      f"During the fight, press {key} a few times to change the fight speed, then set it back to normal.\n\n"
                      "Does the speed change?" if key != "no key" else "Fight speed has no key. Choose Skip.")
        self.question("Photo Mode", "During the fight, open Photo Mode, move the camera, and leave it again.\n\n"
                                    "Does the fight continue normally afterwards?")
        if self.log.find(r"event=photo_entered", before):
            left = self.log.find(r"event=photo_restored", before)
            self.report.add(PASS if left else FAIL, "Photo Mode was entered and restored", "" if left else "no restore in the log")

    def quit_game(self):
        self.step += 1
        self.focus()

        def closed():
            info = process_info(self.pid)
            return not info or bool(info["ended"])

        value, note = self.ask("Last step: close the game the way you normally do.\n\nThis page continues when it has closed.",
                               (("no", "It won't close"), ("skip", "Leave it running")), closed)
        self.report.add({"seen": PASS, "no": FAIL}.get(value, SKIP), "The game closes", note, "script" if value == "seen" else "you")

    def summary(self):
        self.done.set()
        crashes = crashes_since(self.report.started, self.port.games)
        self.report.add(FAIL if crashes else PASS, "No crash recorded by Windows", "; ".join(crashes))
        if self.pid:
            self.report.add(FAIL if self.frozen >= 5 else PASS, "The game kept responding",
                            f"{self.frozen:.0f} s without a response" if self.frozen else "")
        if len(self.samples) > 1:
            first, last = self.samples[0], self.samples[-1]
            self.report.add(INFO, "Game memory", f"{first[1]['private_mb']} MB at the start, {last[1]['private_mb']} MB at the end, "
                                                 f"after {(last[0] - first[0]) / 60:.0f} min")
        start = self.log.session()
        for pattern in (r"(?i)\b(failed|error|exception)\b", r"startup verification timed out"):
            line = self.log.find(pattern, start)
            if line:
                self.report.add(INFO, "Overlay log message worth a look", line)
        before = self.report.folder / ("settings-before-" + self.port.ini)
        now = self.port.folder / self.port.ini
        if before.is_file() and now.is_file() and before.read_bytes() != now.read_bytes():
            self.report.add(INFO, "Overlay settings changed during the test", "The earlier ones are saved beside this report.")
        self.report.write(finished=True)

    def run(self) -> Report:
        try:
            self.check_files()
            self.start_game()
            self.check_startup()
            self.keyboard_tour()
            self.controller()
            self.menus()
            self.fight()
            self.quit_game()
        except Stopped:
            self.report.add(INFO, "The test was stopped early")
        except Exception as error:  # keep the evidence of a broken run
            import traceback
            self.report.debug(traceback.format_exc())
            self.report.add(INFO, "The test script itself failed", f"{type(error).__name__}: {error}")
        try:
            self.restore_settings()
        except Stopped:
            self.report.add(INFO, "Emulator settings not put back yet", "They are put back the next time the tester starts.")
        self.summary()
        return self.report


def choose_and_run(panel: Panel, ports: list[Port]) -> None:
    try:
        expected = re.search(r'UFC6_OVERLAY_VERSION "([0-9.]+)"', (ROOT / "src/overlay_version.h").read_text()).group(1)
        manifest = json.loads((ROOT / "dist/release.json").read_text(encoding="utf-8-sig"))
        message = ""
        try:
            # An emulator that is still open could save its own copy over the restored values later.
            busy = PENDING.is_file() and any(running(name) for name in ("southpaw.exe", "UFC6-Launcher.exe", "kyty_emulator.exe"))
            done = ("Close the emulator and start the tester again to put your emulator settings back." if busy
                    else FastSettings.restore_pending())
        except (OSError, ValueError) as error:
            done = f"Could not put back the emulator settings from the last test: {error}"
        if done:
            message = done + "\n\n"
        while True:
            panel.show(f"Overlay {expected}", message + "Which install do you want to test?\nOne takes about 10 minutes.",
                       (*((str(i), port.name) for i, port in enumerate(ports)), ("stop", "Close")))
            value, _ = panel.answers.get()
            if value == "stop":
                return
            if not value.isdigit():
                continue
            report = Run(ports[int(value)], panel, expected, manifest).run()
            failed = [name for state, name, _, _ in report.results if state == FAIL]
            message = (f"{report.title} finished.\n" + ("Failed: " + ", ".join(failed) if failed else "Nothing failed.") +
                       f"\nReport: {report.folder.name}\n\n")
            print(report.folder / "report.md", flush=True)
    finally:
        panel.close()


# ---------------------------------------------------------------- self-test

def self_test() -> int:
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        for part, files in {"sp": ["southpaw.exe"], "fork": ["UFC6-Launcher.exe", "kyty_emulator.exe"],
                            "games/UFC6/bin": ["UFC 6.exe"], "games/UFC6/novo": ["UFC 6 novo.exe"],
                            "games/UFC4/bin": ["sacredfire-game.exe"], "other": ["kyty_emulator.exe"]}.items():
            (root / part).mkdir(parents=True)
            for name in files:
                (root / part / name).write_bytes(b"x")
        assert [p.name for p in find_ports(root / "sp")] == ["Southpaw"]
        assert [p.name for p in find_ports(root / "fork")] == ["KytyPS5-UFC6"]
        assert [p.name for p in find_ports(root / "games")] == \
            ["PORTHEON UFC 6 (Original)", "PORTHEON UFC 6 (PS5 Pro)", "PORTHEON UFC 4"]
        assert not find_ports(root / "other")
        port = identify(root / "sp")

        core = root / "sp/version.dll"
        core.write_bytes(b"..Overlay build 1.2.3.\0..")
        assert build_version(core) == "1.2.3"
        manifest = {"dll_sha256": sha256(core), "companion_files": {"libwinpthread-1.dll": "0" * 64, "gone.dll": "0" * 64}}
        assert compare_files(port, manifest) == (["version.dll"], ["gone.dll"])

        log_path = root / "sp" / port.log
        log_path.write_text("old line\n")
        log = LogTail(log_path)
        with log_path.open("a") as file:
            file.write("UFC6 quit menu loaded inside engine process.\nSouthpaw input hook unavailable for this build\n"
                       "UFC6 quit menu loaded inside engine process.\nOverlay build 1.2.3.\nhalf")
        start = log.session()
        assert not log.find(port.hook_bad, start) and log.find(port.hook_bad) and not log.find("old line|half")
        log_path.write_text("new file\n")       # the overlay starts a new log at its size limit
        assert log.find("^new file")

        assert modifier_bits() == {"CTRL": 0x100, "ALT": 0x200, "SHIFT": 0x400}
        assert fight_speed_key(port) == "F2" and fight_speed_key(identify(root / "fork")) == "F12"
        (root / "sp" / port.ini).write_text("[Menu]\nA=%x\n[Keybinds]\nFightSpeedKey=0x0000047b\n")
        assert fight_speed_key(port) == "Shift+F12"
        assert game_window(port) is None and monitors()
        assert process_info(kernel32.GetCurrentProcessId())["private_mb"] > 0

        report = Report(root / "report", "Example")
        report.add(PASS, "One")
        report.add(FAIL, "Two", "a|b", "you")
        report.write(finished=True)
        text = (root / "report/report.md").read_text(encoding="utf-8")
        assert "1 passed, 1 failed, 0 skipped" in text and "| **FAIL** | Two | you | a/b |" in text
        assert "RESULT FAIL: Two" in (root / "report/debug.log").read_text(encoding="utf-8")
    global PENDING
    saved_pending = PENDING
    with tempfile.TemporaryDirectory() as temp:
        PENDING = Path(temp) / "pending.json"
        ini = Path(temp) / "Kyty.ini"
        original = ("[Launcher]\r\ngame_dirs=E:/x\r\n\r\n[GameConfigurations]\r\n1\\name=Other\r\n1\\pro_enabled=true\r\n"
                    "2\\screen_resolution=2560x1440\r\n2\\pro_enabled=true\r\n2\\name=EA SPORTS™ UFC® 6\r\nsize=2\r\n")
        ini.write_bytes(original.encode("utf-8"))
        fast = FastSettings("southpaw", str(ini))
        fast.apply("Southpaw")
        text = ini.read_bytes().decode("utf-8")
        assert "2\\screen_resolution=1280x720\r\n" in text and "2\\pro_enabled=false" in text and "1\\pro_enabled=true" in text
        assert "2\\output_lines=720" in text and PENDING.is_file()
        assert FastSettings.restore_pending() and ini.read_bytes() == original.encode("utf-8") and not PENDING.exists()
        key = r"Software\UFC6-guided-test-selftest"
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER, key) as handle:
            winreg.SetValueEx(handle, "launch.pro", 0, winreg.REG_DWORD, 1)
            winreg.SetValueEx(handle, "launch.path_game", 0, winreg.REG_SZ, "E:/game")
        try:
            fork = FastSettings("fork", key)
            fork.apply("KytyPS5-UFC6")
            assert fork.read("launch.pro") == 0 and fork.read("launch.output2") == 0
            FastSettings.restore_pending()
            assert fork.read("launch.pro") == 1 and fork.read("launch.output2") is None
            assert fork.read("launch.path_game") == "E:/game"
        finally:
            winreg.DeleteKey(winreg.HKEY_CURRENT_USER, key)
    PENDING = saved_pending
    print("PASS: guided test recognizes each install, follows the overlay log and writes its report.")
    return 0


def main(args: list[str]) -> int:
    if args == ["--self-test"]:
        return self_test()
    user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))     # real pixels on every monitor
    ports = [port for item in args for port in find_ports(Path(item).resolve())]
    unknown = [item for item in args if not find_ports(Path(item).resolve())]
    if unknown:
        print("No supported install in: " + ", ".join(unknown))
        return 1
    known = {str(port.folder).lower(): port for port in [*load_ports(), *ports]}
    if not known:
        print(__doc__)
        return 1
    save_ports(list(known.values()))
    panel = Panel()
    threading.Thread(target=choose_and_run, args=(panel, list(known.values())), daemon=True).start()
    panel.root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
