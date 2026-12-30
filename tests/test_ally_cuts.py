import importlib.util, unittest
from pathlib import Path
spec = importlib.util.spec_from_file_location("ally_cuts", Path(__file__).parents[1] / "tools/ally_cuts.py")
cuts = importlib.util.module_from_spec(spec); spec.loader.exec_module(cuts)


class Cuts(unittest.TestCase):
    def test_order_is_balanced(self):
        self.assertEqual(cuts.order(["a", "b"], 2), ["a", "b", "b", "a"])

    def test_row(self):
        text = cuts.row("x", {"frames_without_profiler": {"fps": 80.5}, "gpu": {"passes": {"gpu_ms": 11, "labels": [
            {"ms": .9, "what": "(between submissions: GPU idle)"}, {"ms": 2, "what": "pass"}]}}, "errors": {"VUID": 1}})
        self.assertEqual(text, "| x | 80.5 | - | - | - | - | 11 | 0.9 | - | 1 |")

    def test_empty_report(self):
        self.assertIn("| x | -", cuts.row("x", {}))


unittest.main()
