"""Read a saved overlay INI. Windows keeps ANSI files ANSI, but the overlay saves its own as UTF-16."""
from pathlib import Path


def ini_text(path):
    raw=Path(path).read_bytes()
    return raw.decode("utf-16" if raw[:2]==b"\xff\xfe" else "utf-8-sig")
