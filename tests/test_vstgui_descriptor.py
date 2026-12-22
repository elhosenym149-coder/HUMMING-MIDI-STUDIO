#!/usr/bin/env python3
"""Validate the VSTGUI editor descriptor before packaging it into the VST3 bundle."""
from __future__ import annotations

import argparse
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE_DESCRIPTOR = ROOT / "src" / "vst3" / "resources" / "hms.uidesc"


def validate(path: Path) -> None:
    try:
        root = ET.parse(path).getroot()
    except (ET.ParseError, OSError) as exc:
        raise SystemExit(f"Invalid or unreadable VSTGUI descriptor {path}: {exc}") from exc

    if root.tag != "vstgui-ui-description":
        raise SystemExit(f"Unexpected VSTGUI root element: {root.tag}")

    templates = root.findall("template")
    if not any(item.attrib.get("name") == "view" for item in templates):
        raise SystemExit("VSTGUI descriptor must contain the editor template named 'view'")

    tags = root.find("control-tags")
    if tags is None:
        raise SystemExit("VSTGUI descriptor is missing <control-tags>")

    tag_names = [item.attrib.get("name") for item in tags.findall("control-tag")]
    tag_ids = [item.attrib.get("tag") for item in tags.findall("control-tag")]
    if not tag_names or any(not name for name in tag_names):
        raise SystemExit("VSTGUI control-tag names must be non-empty")
    if len(tag_names) != len(set(tag_names)):
        raise SystemExit("Duplicate VSTGUI control-tag names")
    if len(tag_ids) != len(set(tag_ids)):
        raise SystemExit("Duplicate VSTGUI control-tag IDs")

    declared = set(tag_names)
    referenced = {
        element.attrib["control-tag"]
        for element in root.iter()
        if "control-tag" in element.attrib
    }
    missing = sorted(referenced - declared)
    if missing:
        raise SystemExit("Undeclared VSTGUI control tags: " + ", ".join(missing))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--descriptor", type=Path, default=SOURCE_DESCRIPTOR)
    args = parser.parse_args()
    validate(args.descriptor)
    print(f"VSTGUI descriptor OK: {args.descriptor}")
