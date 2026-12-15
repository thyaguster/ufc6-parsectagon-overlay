"""Menu page numbers read from menu_state.h, so inserting a page cannot stale the UI tests."""
from pathlib import Path
import re
from types import SimpleNamespace

_header=(Path(__file__).resolve().parents[1]/"src"/"menu_state.h").read_text(encoding="utf-8")


def _enum(prefix,first):
    body=re.search(r"enum\s*\{\s*("+prefix+first+r"\b.*?)\}",_header,re.S).group(1)
    names=[name.strip() for name in body.split(",") if name.strip()]
    assert all(re.fullmatch(prefix+r"\w+",name) for name in names),"Page enum must stay implicitly numbered"
    return SimpleNamespace(**{name[len(prefix):]:index for index,name in enumerate(names)})


P=_enum("PAGE_","MAIN")
S=_enum("SETTING_","ICONS")
