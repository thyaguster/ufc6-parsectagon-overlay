"""Standalone UFC 3 button-prompt switcher invoked by ufc3_actions_restart.exe."""
from __future__ import annotations

import os
import pathlib
import sys

from ufc3_button_prompts import prepare, set_style


def main() -> int:
    if len(sys.argv) != 3 or sys.argv[2] not in ("ps", "xbox", "keyboard"):
        return 2
    assets = pathlib.Path(sys.argv[1])
    style = sys.argv[2]
    try:
        databigs = pathlib.Path((assets / "ufc3_buttonart_databigs.txt").read_text(encoding="utf-8").strip())
    except OSError as error:
        print(f"UFC 3 databigs location unavailable: {error}", file=sys.stderr)
        return 1
    local = os.environ.get("LOCALAPPDATA")
    bindings = pathlib.Path(local) / "UFC3Native" / "bbport.ini" if local else None
    try:
        if style == "keyboard":
            prepare(databigs, assets, bindings)
        set_style(databigs, assets, style)
    except (OSError, ValueError) as error:
        print(f"UFC 3 prompt sync failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
