import argparse
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import hms_knowledge_library_compose as runner


class KnowledgeLibraryComposeRunnerTests(unittest.TestCase):
    def _args(self, root: Path) -> argparse.Namespace:
        index = root / "index.json"
        rights = root / "rights.json"
        index.write_text("{}", encoding="utf-8")
        rights.write_text("{}", encoding="utf-8")
        return runner.build_parser().parse_args([
            "--index", str(index), "--rights-registry", str(rights),
            "--composer", str(root / "hms-midi-compose"),
            "--output", str(root / "arranged.mid"),
            "--role", "melody", "--maqam", "bayati", "--tonic", "D",
        ])

    @patch.object(runner.subprocess, "run")
    @patch.object(runner, "search_index")
    def test_approved_match_is_forwarded_to_composer(self, search, subprocess_run):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            args = self._args(root)
            source = root / "licensed-pattern.mid"
            source.write_bytes(b"MThd")
            search.return_value = {"matches": [{
                "source_path": str(source), "track_number": 2,
                "track_name": "Lead phrase", "role_candidate": "melody",
                "license_ref": "CC-BY-4.0",
            }], "errors": []}
            subprocess_run.return_value.returncode = 0
            result = runner.run(args)
            self.assertEqual(result, 0)
            search.assert_called_once()
            self.assertFalse(search.call_args.kwargs["include_research"])
            self.assertTrue(search.call_args.kwargs["verify_sources"])
            command = subprocess_run.call_args.args[0]
            self.assertIn(str(source), command)
            self.assertEqual(command[command.index("--track") + 1], "2")
            self.assertEqual(command[command.index("--maqam") + 1], "bayati")

    @patch.object(runner, "search_index")
    def test_no_approved_match_does_not_launch_composer(self, search):
        with tempfile.TemporaryDirectory() as temp:
            args = self._args(Path(temp))
            search.return_value = {"matches": [], "errors": []}
            with patch.object(runner.subprocess, "run") as subprocess_run:
                result = runner.run(args)
            self.assertEqual(result, 3)
            subprocess_run.assert_not_called()

    @patch.object(runner.subprocess, "run")
    @patch.object(runner, "search_index")
    def test_composer_failure_is_propagated(self, search, subprocess_run):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            args = self._args(root)
            source = root / "licensed-pattern.mid"
            source.write_bytes(b"MThd")
            search.return_value = {"matches": [{
                "source_path": str(source), "track_number": 0,
                "track_name": "Theme", "role_candidate": "melody",
                "license_ref": "MIT",
            }], "errors": []}
            subprocess_run.return_value.returncode = 4
            self.assertEqual(runner.run(args), 4)


if __name__ == "__main__":
    unittest.main()
