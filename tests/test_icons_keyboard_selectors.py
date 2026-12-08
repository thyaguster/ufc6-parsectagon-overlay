"""Exercise selector state and the actual rendered preview for both rows."""
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "installer"))
import ufc_icons_webview as ui


class KeyboardSelectors(unittest.TestCase):
    def test_independent_rows_update_artwork(self):
        with patch.object(ui.core_ui, "load_prefs", return_value={}), patch.object(ui.BridgeAPI, "_auto_guess"):
            api = ui.BridgeAPI()
        previews = {}
        for theme in ("kenney", "letters", "mint", "pink"):
            state = api.set_preset("keyboard", "menus", theme)
            self.assertEqual(state["presets"]["keyboard"]["menus"], theme)
            previews[theme] = state["previews"]["keyboard"]["m"]
        self.assertEqual(len(set(previews.values())), 4)
        menu = state["previews"]["keyboard"]["m"]
        before = state["previews"]["keyboard"]["v"]
        state = api.set_preset("keyboard", "moves", "mint")
        self.assertNotEqual(before, state["previews"]["keyboard"]["v"])
        self.assertEqual(menu, state["previews"]["keyboard"]["m"])


if __name__ == "__main__":
    unittest.main()
