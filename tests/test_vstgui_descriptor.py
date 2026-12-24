#!/usr/bin/env python3
"""Validate VSTGUI descriptor structure and exact controller parameter bindings."""
from __future__ import annotations
import argparse
import xml.etree.ElementTree as ET
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SOURCE_DESCRIPTOR = ROOT / "src" / "vst3" / "resources" / "hms.uidesc"
EXPECTED = {"Maqam":"1000","Tonic":"1001","Interpretation":"1002","Gate Threshold":"1003","Pitch Bend Range":"1004","Bypass":"1005","MIDI Channel":"1006","MIDI Velocity":"1007","Note Stability":"1008","Performance Input":"1009","Target Instrument":"1010","Virtual MIDI Keyboard":"1011","Virtual MIDI Status":"1012","Capture Take":"1013","Manual Tempo":"1014","Host Tempo Sync":"1015","Take Selection":"1016","Refresh Takes":"1017","Export Selected MIDI":"1018","MIDI Export Status":"1019","Check Export Status":"1020"}
def validate(path: Path) -> None:
    try: root = ET.parse(path).getroot()
    except (ET.ParseError, OSError) as exc: raise SystemExit(f"Invalid or unreadable VSTGUI descriptor {path}: {exc}") from exc
    if root.tag != "vstgui-ui-description": raise SystemExit(f"Unexpected VSTGUI root element: {root.tag}")
    if not any(item.attrib.get("name") == "view" for item in root.findall("template")): raise SystemExit("Missing editor template 'view'")
    tags = root.find("control-tags")
    if tags is None: raise SystemExit("Missing <control-tags>")
    items = tags.findall("control-tag")
    names = [item.attrib.get("name") for item in items]; ids = [item.attrib.get("tag") for item in items]
    if any(not name for name in names) or len(names) != len(set(names)): raise SystemExit("Control-tag names must be non-empty and unique")
    if len(ids) != len(set(ids)): raise SystemExit("Duplicate control-tag IDs")
    actual = {item.attrib.get("name"): item.attrib.get("tag") for item in items}
    if actual != EXPECTED:
        missing=sorted(set(EXPECTED)-set(actual)); extra=sorted(set(actual)-set(EXPECTED))
        wrong=sorted(name for name in set(actual)&set(EXPECTED) if actual[name]!=EXPECTED[name])
        raise SystemExit(f"Controller map mismatch: missing={missing}, extra={extra}, wrong_ids={wrong}")
    referenced={element.attrib["control-tag"] for element in root.iter() if "control-tag" in element.attrib}
    missing=sorted(referenced-set(actual))
    if missing: raise SystemExit("Undeclared control tags: "+", ".join(missing))
if __name__ == "__main__":
    parser=argparse.ArgumentParser(); parser.add_argument("--descriptor",type=Path,default=SOURCE_DESCRIPTOR)
    args=parser.parse_args(); validate(args.descriptor)
    print(f"VSTGUI descriptor and controller bindings OK: {args.descriptor}")
