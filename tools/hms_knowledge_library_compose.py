#!/usr/bin/env python3
"""Select a licensed local MIDI pattern and pass it to the HMS composer CLI.

This is an offline orchestration layer: it never downloads or edits source MIDI.
Only records passing the explicit production-rights gate can be selected.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path
from typing import Sequence

try:
    from tools.midi_knowledge_retriever import RetrievalError, search_index
except ModuleNotFoundError:  # Direct execution from the tools directory.
    from midi_knowledge_retriever import RetrievalError, search_index


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--index", type=Path, required=True)
    parser.add_argument("--rights-registry", type=Path, required=True)
    parser.add_argument("--composer", type=Path, required=True,
                        help="Path to hms-midi-compose executable")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--role", help="Exact indexed role candidate, e.g. melody or bass")
    parser.add_argument("--tempo", type=float, dest="tempo_bpm")
    parser.add_argument("--tempo-tolerance", type=float, default=12.0)
    parser.add_argument("--meter", help="Meter such as 4/4 or 6/8")
    parser.add_argument("--pitch-min", type=int)
    parser.add_argument("--pitch-max", type=int)
    parser.add_argument("--minimum-notes", type=int, default=1)
    parser.add_argument("--maqam", default="rast")
    parser.add_argument("--tonic", default="C")
    parser.add_argument("--groove", default="maqsum")
    parser.add_argument("--tempo-override", type=float)
    parser.add_argument("--bars", type=int, default=4)
    parser.add_argument("--no-transform", action="store_true")
    parser.add_argument("--no-chords", action="store_true")
    parser.add_argument("--no-counter", action="store_true")
    parser.add_argument("--no-bass", action="store_true")
    parser.add_argument("--no-percussion", action="store_true")
    return parser


def run(args: argparse.Namespace) -> int:
    try:
        index = json.loads(args.index.read_text(encoding="utf-8"))
        rights = json.loads(args.rights_registry.read_text(encoding="utf-8"))
        query = {
            "role": args.role,
            "tempo_bpm": args.tempo_bpm,
            "tempo_tolerance_bpm": args.tempo_tolerance,
            "pitch_min": args.pitch_min,
            "pitch_max": args.pitch_max,
            "minimum_notes": args.minimum_notes,
        }
        if args.meter:
            parts = args.meter.split("/")
            if len(parts) != 2:
                raise RetrievalError("meter must look like 4/4")
            query["meter"] = (int(parts[0]), int(parts[1]))
        results = search_index(
            index, query, rights, include_research=False,
            verify_sources=True, limit=1,
        )
        if not results["matches"]:
            print("No production-approved MIDI pattern matched the query.", file=sys.stderr)
            if results["errors"]:
                print(f"Source/index errors: {len(results['errors'])}", file=sys.stderr)
            return 3

        match = results["matches"][0]
        source = Path(match["source_path"])
        track = match.get("track_number")
        if not isinstance(track, int) or track < 0:
            print("Matched record has no valid source track number.", file=sys.stderr)
            return 3

        command = [
            str(args.composer), "--input", str(source),
            "--output", str(args.output), "--track", str(track),
            "--maqam", args.maqam, "--tonic", args.tonic,
            "--groove", args.groove, "--bars", str(args.bars),
        ]
        if args.tempo_override is not None:
            command.extend(["--tempo", str(args.tempo_override)])
        if args.no_transform:
            command.append("--no-transform")
        for enabled, flag in (
            (args.no_chords, "--no-chords"),
            (args.no_counter, "--no-counter"),
            (args.no_bass, "--no-bass"),
            (args.no_percussion, "--no-percussion"),
        ):
            if enabled:
                command.append(flag)

        completed = subprocess.run(command, check=False)
        if completed.returncode != 0:
            return completed.returncode
        print(json.dumps({
            "status": "composed",
            "source_path": str(source),
            "source_track": track,
            "track_name": match.get("track_name", ""),
            "role_candidate": match.get("role_candidate", "unknown"),
            "rights": "production-approved",
            "license_ref": match.get("license_ref"),
            "output": str(args.output),
        }, ensure_ascii=False, sort_keys=True))
        return 0
    except (OSError, json.JSONDecodeError, ValueError, RetrievalError) as exc:
        print(f"HMS knowledge-library composition failed: {exc}", file=sys.stderr)
        return 2


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    return run(args)


if __name__ == "__main__":
    raise SystemExit(main())
