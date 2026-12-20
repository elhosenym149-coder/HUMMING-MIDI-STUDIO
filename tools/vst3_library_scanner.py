#!/usr/bin/env python3
"""Read-only VST3 bundle metadata scanner. Never loads plug-in binaries."""
from __future__ import annotations
import argparse
import json
import os
import sys
from pathlib import Path
from typing import Any

SCHEMA_VERSION = "1.0.0"


def _strip_trailing_commas(source: str) -> str:
    """Remove trailing commas outside quoted JSON strings."""
    out = []
    in_string = escaped = False
    i = 0
    while i < len(source):
        char = source[i]
        if in_string:
            out.append(char)
            if escaped:
                escaped = False
            elif char == chr(92):
                escaped = True
            elif char == '"':
                in_string = False
            i += 1
            continue
        if char == '"':
            in_string = True
            out.append(char)
            i += 1
            continue
        if char == ",":
            j = i + 1
            while j < len(source) and source[j].isspace():
                j += 1
            if j < len(source) and source[j] in "}]":
                i += 1
                continue
        out.append(char)
        i += 1
    return "".join(out)


def parse_moduleinfo(path: Path) -> dict[str, Any]:
    raw = path.read_text(encoding="utf-8-sig")
    try:
        data = json.loads(raw)
    except json.JSONDecodeError:
        data = json.loads(_strip_trailing_commas(raw))
    if not isinstance(data, dict) or not isinstance(data.get("Classes", []), list):
        raise ValueError("invalid VST3 moduleinfo object or Classes array")
    return data


def default_scan_roots() -> list[Path]:
    if sys.platform == "win32":
        roots = [Path(os.environ[k]) / "VST3" for k in
                 ("CommonProgramFiles", "CommonProgramW6432", "ProgramFiles") if os.environ.get(k)]
        if os.environ.get("LOCALAPPDATA"):
            roots.append(Path(os.environ["LOCALAPPDATA"]) / "Programs" / "Common" / "VST3")
        return list(dict.fromkeys(roots))
    if sys.platform == "darwin":
        return [Path("/Library/Audio/Plug-Ins/VST3"),
                Path.home() / "Library/Audio/Plug-Ins/VST3"]
    return [Path("/usr/lib/vst3"), Path("/usr/local/lib/vst3"),
            Path.home() / ".vst3", Path.home() / ".local/lib/vst3"]


def _metadata_path(bundle: Path) -> Path | None:
    for candidate in (bundle / "Contents/Resources/moduleinfo.json",
                      bundle / "Contents/moduleinfo.json", bundle / "moduleinfo.json"):
        if candidate.is_file():
            return candidate
    return None


def scan_bundles(roots: list[Path], profile_catalog: Path | None = None) -> dict[str, Any]:
    profile_count = 0
    if profile_catalog and profile_catalog.is_file():
        catalog = json.loads(profile_catalog.read_text(encoding="utf-8-sig"))
        profile_count = len(catalog.get("profiles", []))
    found: dict[str, dict[str, Any]] = {}
    errors = []
    for root in roots:
        if not root.is_dir():
            continue
        candidates = [root] if root.suffix.lower() == ".vst3" else sorted(
            (p for p in root.rglob("*.vst3") if p.is_dir()), key=lambda p: str(p).casefold())
        for bundle in candidates:
            key = str(bundle.resolve()).casefold()
            if key in found:
                continue
            metadata = _metadata_path(bundle)
            if metadata is None:
                errors.append({"path": str(bundle), "error": "moduleinfo.json not found"})
                continue
            try:
                module = parse_moduleinfo(metadata)
            except (OSError, UnicodeError, ValueError, json.JSONDecodeError) as exc:
                errors.append({"path": str(metadata), "error": str(exc)})
                continue
            factory = module.get("Factory Info", {})
            classes = []
            for cls in module.get("Classes", []):
                if not isinstance(cls, dict) or cls.get("Category") != "Audio Module Class":
                    continue
                classes.append({
                    "class_id": cls.get("CID"), "name": cls.get("Name"),
                    "vendor": cls.get("Vendor", factory.get("Vendor")),
                    "category": cls.get("Category"),
                    "sub_categories": cls.get("Sub Categories", []),
                    "version": cls.get("Version", module.get("Version")),
                })
            found[key] = {
                "bundle_path": str(bundle.resolve()),
                "moduleinfo_path": str(metadata.resolve()),
                "name": module.get("Name") or bundle.stem,
                "vendor": factory.get("Vendor"), "version": module.get("Version"),
                "classes": classes, "profile_match": None,
                "profile_match_status": "unknown_manual_mapping_required",
                "evidence_state": "discovered_public_metadata", "binary_loaded": False,
            }
    bundles = sorted(found.values(),
                     key=lambda x: ((x["vendor"] or "").casefold(), x["name"].casefold()))
    return {
        "schema_version": SCHEMA_VERSION, "scanner": "HMS VST3 Library Scanner",
        "scan_mode": "read_only_metadata_only", "roots_scanned": [str(p) for p in roots],
        "bundles": bundles, "errors": errors,
        "summary": {"bundles_found": len(bundles), "errors": len(errors),
                    "profile_templates_loaded": profile_count},
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--path", action="append", default=[], help="Extra VST3 folder or bundle")
    parser.add_argument("--profiles", type=Path, help="HMS instrument_profiles.json")
    parser.add_argument("--output", type=Path, help="Write inventory JSON")
    args = parser.parse_args(argv)
    roots = list(dict.fromkeys(default_scan_roots() + [Path(p).expanduser() for p in args.path]))
    report = scan_bundles(roots, args.profiles)
    rendered = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(rendered, encoding="utf-8")
    else:
        sys.stdout.write(rendered)
    return 0 if not report["errors"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
