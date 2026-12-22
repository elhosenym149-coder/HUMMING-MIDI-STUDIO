import ast
import json
import math
import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
BRIDGE = ROOT / "integrations" / "fl_studio" / "midi_controller" / "device_HMS_Bridge.py"
IMPORTER = ROOT / "integrations" / "fl_studio" / "piano_roll_scripts" / "HMS_Import_Continuation.pyscript"


class FlStudioIntegrationScriptTests(unittest.TestCase):
    def test_scripts_are_valid_python_syntax(self):
        bridge_source = BRIDGE.read_text(encoding="utf-8")
        importer_source = IMPORTER.read_text(encoding="utf-8")
        compile(bridge_source, str(BRIDGE), "exec")
        compile(importer_source, str(IMPORTER), "exec")

    def test_all_repository_python_sources_are_syntax_valid(self):
        suffixes = {".py", ".pyscript"}
        excluded = {".git", "build", "dist", "__pycache__"}
        for source_path in ROOT.rglob("*"):
            if not source_path.is_file() or source_path.suffix not in suffixes:
                continue
            if any(part in excluded for part in source_path.parts):
                continue
            source = source_path.read_text(encoding="utf-8")
            with self.subTest(path=str(source_path.relative_to(ROOT))):
                compile(source, str(source_path), "exec")

    def test_destination_key_is_deterministic_and_distinguishes_channel_identity(self):
        tree = ast.parse(BRIDGE.read_text(encoding="utf-8"))
        function = next(
            node for node in tree.body
            if isinstance(node, ast.FunctionDef) and node.name == "_destination_key"
        )
        namespace = {"hashlib": __import__("hashlib"), "json": json}
        exec(compile(ast.Module(body=[function], type_ignores=[]), str(BRIDGE), "exec"), namespace)
        key = namespace["_destination_key"]
        first = key("Lead", "Kontakt", 2, 0)
        self.assertEqual(first, key("Lead", "Kontakt", 2, 0))
        self.assertNotEqual(first, key("Lead", "Kontakt", 2, 1))
        self.assertNotEqual(first, key("Lead", "Piano", 2, 0))
        self.assertTrue(first.startswith("hms-fl-channel-v1-"))

    def test_bridge_instrument_hints_prioritize_specific_names(self):
        tree = ast.parse(BRIDGE.read_text(encoding="utf-8"))
        function = next(node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "_instrument_hint")
        isolated = ast.Module(body=[function], type_ignores=[])
        namespace = {"re": re}
        exec(compile(isolated, str(BRIDGE), "exec"), namespace)
        hint = namespace["_instrument_hint"]
        self.assertEqual(hint("Bassoon")["family_hint"], "woodwinds")
        self.assertEqual(hint("Electric Bass")["family_hint"], "bass")
        self.assertEqual(hint("Synth Bass")["family_hint"], "electronic")
        self.assertEqual(hint("Cloud")["family_hint"], "unknown")
        self.assertEqual(hint("Contrabass")["family_hint"], "bowed_strings")
        self.assertEqual(hint("Bass Clarinet")["family_hint"], "woodwinds")
        self.assertEqual(hint("Darbuka")["family_hint"], "percussion")
        self.assertEqual(hint("Ney")["family_hint"], "winds")
        self.assertEqual(hint("Unknown Patch")["basis"], "no_name_match")

    def test_bridge_is_read_only_and_exports_channel_and_mixer_inventory(self):
        source = BRIDGE.read_text(encoding="utf-8")
        self.assertIn('"read_only": True', source)
        self.assertIn('"destination_key_stability": "best_effort_not_host_guid"', source)
        self.assertIn('_destination_key', source)
        self.assertIn('channels.channelCount(1)', source)
        self.assertIn('channels.getChannelName', source)
        self.assertIn('plugins.getPluginName', source)
        self.assertIn('_instrument_hint', source)
        self.assertIn('explicit_name_match', source)
        self.assertIn('mixer.getTrackName', source)
        self.assertIn('mixer_index = int(mixer_index_value) if mixer_index_value is not None else -1', source)
        self.assertNotIn('getTargetFxTrack(i, True), -1) or -1', source)
        self.assertNotIn('channels.setChannelName', source)
        self.assertNotIn('mixer.setTrackName', source)

    def test_piano_roll_importer_is_append_only(self):
        source = IMPORTER.read_text(encoding="utf-8")
        self.assertIn('flp.score.addNote(note)', source)
        self.assertNotIn('flp.score.clearNotes', source)
        self.assertNotIn('flp.score.clear(', source)
        self.assertIn('midi_pitch - 12', source)
        self.assertIn('flp.score.PPQ', source)

    def test_importer_rejects_invalid_numeric_and_boolean_values(self):
        tree = ast.parse(IMPORTER.read_text(encoding="utf-8"))
        helpers = [
            node for node in tree.body
            if isinstance(node, ast.FunctionDef) and node.name in {"_is_int", "_is_number"}
        ]
        namespace = {"math": math}
        exec(compile(ast.Module(body=helpers, type_ignores=[]), str(IMPORTER), "exec"), namespace)
        self.assertTrue(namespace["_is_int"](960))
        self.assertFalse(namespace["_is_int"](True))
        self.assertTrue(namespace["_is_number"](0.5))
        self.assertFalse(namespace["_is_number"](float("nan")))
        self.assertFalse(namespace["_is_number"](True))

    def test_vst_instrument_selector_matches_versioned_profile_catalog(self):
        profiles_path = ROOT / "config" / "instruments" / "instrument_profiles.json"
        controller_path = ROOT / "src" / "vst3" / "HmsController.cpp"
        profiles = json.loads(profiles_path.read_text(encoding="utf-8"))["profiles"]
        controller = controller_path.read_text(encoding="utf-8")
        labels = re.findall(
            r'targetInstrument->appendString\(STR16\("([^"]+)"\)\);',
            controller
        )
        self.assertEqual(labels, [profile["label"] for profile in profiles])
        ids = [profile["id"] for profile in profiles]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertTrue(all(profile.get("icon") for profile in profiles))
        self.assertTrue(all(profile.get("technique_detection_status") for profile in profiles))

    def test_installer_bundles_optional_fl_studio_integration_files(self):
        manifest = (ROOT / "installer" / "HMS-Setup.iss").read_text(encoding="utf-8")
        self.assertIn('Name: "flstudiointegration"', manifest)
        expected_sources = [
            "integrations/fl_studio/midi_controller/device_HMS_Bridge.py",
            "integrations/fl_studio/piano_roll_scripts/HMS_Import_Continuation.pyscript",
            "integrations/fl_studio/schemas/hms_midi_clip.schema.json",
            "integrations/fl_studio/schemas/hms_arrangement.schema.json",
            "integrations/fl_studio/examples/hms_midi_clip.example.json",
            "integrations/fl_studio/README.md"
        ]
        normalized_manifest = manifest.replace("\\\\", "\\")
        for relative_path in expected_sources:
            with self.subTest(path=relative_path):
                self.assertTrue((ROOT / relative_path).is_file())
                self.assertIn(relative_path.replace("/", "\\"), normalized_manifest)


    def test_installer_offers_host_setup_guides(self):
        manifest = (ROOT / "installer" / "HMS-Setup.iss").read_text(encoding="utf-8")
        expected = {
            "cubaseguide": "docs/host-guides/Cubase-AI-16.txt",
            "abletonguide": "docs/host-guides/Ableton-Live-Lite.txt",
            "kontaktguide": "docs/host-guides/Kontakt-8.txt",
        }
        normalized = manifest.replace("\\\\", "\\")
        for task, relative_path in expected.items():
            with self.subTest(task=task):
                self.assertIn(f'Name: "{task}"', manifest)
                self.assertTrue((ROOT / relative_path).is_file())
                self.assertIn(relative_path.replace("/", "\\"), normalized)

    def test_installer_uses_per_user_paths_without_admin_elevation(self):
        manifest = (ROOT / "installer" / "HMS-Setup.iss").read_text(encoding="utf-8")
        self.assertIn("PrivilegesRequired=lowest", manifest)
        self.assertIn('DestDir: "{localappdata}\\Programs\\Common\\VST3\\hms_voice_to_midi.vst3"', manifest)
        self.assertIn('Name: "{localappdata}\\Programs\\Common\\VST3\\hms_voice_to_midi.vst3"', manifest)
        self.assertIn('DestDir: "{userdocs}\\Image-Line\\FL Studio\\Settings\\Hardware\\HMS Bridge"', manifest)
        self.assertNotIn("PrivilegesRequired=admin", manifest)
        self.assertNotIn("{commoncf64}", manifest)

    def test_adapter_registry_declares_requested_hosts_and_evidence_levels(self):
        registry_path = ROOT / "config" / "integrations" / "host_adapter_registry.json"
        registry = json.loads(registry_path.read_text(encoding="utf-8"))
        adapters = {item["id"]: item for item in registry["adapters"]}
        for adapter_id in ("fl_studio", "ableton_live_lite", "cubase_ai_16", "kontakt_8", "generic_vst3"):
            self.assertIn(adapter_id, adapters)
            self.assertIn(adapters[adapter_id]["status"], {"prototype", "planned", "optional"})
            self.assertTrue(adapters[adapter_id]["limitations"])
        self.assertIn("unknown", registry["evidence_states"])

    def test_example_clip_contract(self):
        fixture = {
            "schema_version": "1.0.0",
            "ticks_per_quarter": 960,
            "notes": [
                {"pitch": 60, "start_ticks": 0, "duration_ticks": 480, "velocity": 90},
                {"pitch": 64, "start_ticks": 480, "duration_ticks": 480, "velocity": 84}
            ]
        }
        self.assertEqual(json.loads(json.dumps(fixture))["schema_version"], "1.0.0")
        clip_schema = json.loads((ROOT / "integrations/fl_studio/schemas/hms_midi_clip.schema.json").read_text(encoding="utf-8"))
        arrangement_schema = json.loads((ROOT / "integrations/fl_studio/schemas/hms_arrangement.schema.json").read_text(encoding="utf-8"))
        self.assertEqual(clip_schema["properties"]["schema_version"]["const"], "1.0.0")
        self.assertEqual(arrangement_schema["properties"]["read_only"]["const"], True)
        self.assertTrue(all(n["duration_ticks"] > 0 for n in fixture["notes"]))


if __name__ == "__main__":
    unittest.main()
