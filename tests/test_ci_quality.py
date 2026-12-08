import sys
from pathlib import Path
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import ci_quality

class PolicyTests(unittest.TestCase):
    def test_filename(self):
        self.assertTrue(ci_quality.private_filename(Path(".env")))
        self.assertTrue(ci_quality.private_filename(Path("credentials.json")))
        self.assertFalse(ci_quality.private_filename(Path(".env.example")))

    def test_detects_secrets_without_real_secrets(self):
        token = b"gh" + b"p_" + b"A" * 34
        self.assertIn("github_token", ci_quality.secret_rules(token))
        key = b"-----BEGIN " + b"RSA PRIVATE KEY-----"
        self.assertIn("private_key", ci_quality.secret_rules(key))
        self.assertEqual([], ci_quality.secret_rules(b"password = configuration_variable"))

    def test_per_commit_requires_all_markers(self):
        lines = "\n".join(("+### Revisao incremental -- test",
                           "+AUD-PERF: size measured",
                           "+AUD-PRIV: no log added",
                           "+AUD-GATE: negative tests"))
        self.assertTrue(ci_quality.reviewed(lines))
        self.assertFalse(ci_quality.reviewed(lines.replace("AUD-PRIV:", "PRIV:")))
        self.assertFalse(ci_quality.reviewed(lines.replace("+###", " ###")))

    def test_historical_heading_only_for_exact_commit(self):
        commit = "37d662355a1d3140c3d4e5c36fc4afbf4052c34c"
        lines = "\n".join(("+## V2.6c.1 — LCD GBC e quarta variante DMG",
                           "+AUD-PERF: review",
                           "+AUD-PRIV: review",
                           "+AUD-GATE: review"))
        self.assertTrue(ci_quality.reviewed(lines, commit))
        self.assertFalse(ci_quality.reviewed(lines, "0" * 40))
        self.assertFalse(ci_quality.reviewed(lines, commit[:12]))
        self.assertFalse(ci_quality.reviewed(lines.replace("AUD-PRIV:", "PRIV:"), commit))
        self.assertFalse(ci_quality.reviewed(lines.replace("+##", " ##"), commit))
        self.assertFalse(ci_quality.reviewed(lines.replace("V2.6c.1", "V2.6c.2"), commit))

    def test_code_changes_and_other_files(self):
        self.assertTrue(ci_quality.review_required(["main.c"]))
        self.assertTrue(ci_quality.review_required(["tools/x.py"]))
        self.assertTrue(ci_quality.review_required([".github/workflows/x.yml"]))
        self.assertFalse(ci_quality.review_required(["README.md"]))

    def test_no_unapproved_performance_budget(self):
        self.assertEqual("baseline_pending", ci_quality.runtime_budget(60, None))
        self.assertEqual("passed", ci_quality.runtime_budget(60, 70))
        self.assertEqual("exceeded", ci_quality.runtime_budget(80, 70))
        self.assertEqual("measurement_missing", ci_quality.runtime_budget(None, 70))
