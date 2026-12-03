import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import quality_runtime


class RuntimeProbeTests(unittest.TestCase):
    def test_canary_and_full_profile_path(self):
        profile = Path("/tmp/fofita-private-marker")
        self.assertTrue(quality_runtime.leaked(b"FOFITA_SYNTHETIC_fake",
            "FOFITA_SYNTHETIC_fake", profile))
        self.assertTrue(quality_runtime.leaked(
            str(profile).encode(), "FOFITA_SYNTHETIC_fake", profile))
        self.assertFalse(quality_runtime.leaked(b"safe stdout",
            "FOFITA_SYNTHETIC_fake", profile))

    def test_clean_child_process(self):
        report = quality_runtime.run_probe(
            [sys.executable, "-c", "print('ok')"], repeat=2)
        self.assertEqual("passed", report["status"])
        self.assertEqual(2, report["executions"])
        self.assertIsNotNone(report["wall_ms_median"])

    def test_canary_exposure_blocks_process(self):
        report = quality_runtime.run_probe(
            [sys.executable, "-c",
             "import os; print(os.environ['FOFITA_PRIVACY_PROBE'])"])
        self.assertEqual("failed", report["status"])
        self.assertEqual("synthetic_profile_exposed_in_stdout_or_stderr",
                         report["failure_rule"])

    def test_nonzero_and_invalid_configuration_block(self):
        report = quality_runtime.run_probe([sys.executable, "-c",
            "raise SystemExit(3)"])
        self.assertEqual("failed", report["status"])
        with self.assertRaises(ValueError):
            quality_runtime.run_probe([], repeat=1)
        with self.assertRaises(ValueError):
            quality_runtime.run_probe([sys.executable], repeat=0)


if __name__ == "__main__":
    unittest.main()
