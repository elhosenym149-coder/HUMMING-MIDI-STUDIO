# HMS VST3 Library Scanner

**Status:** Read-only metadata scanner implemented. Local unit tests pass against the Windows HMS VST3 bundle. It is not a plug-in host and does not inspect private presets or sample-library internals.

## Run
From the repository root:

```powershell
python tools/vst3_library_scanner.py --profiles config/instruments/instrument_profiles.json --output vst3-inventory.json
```

Add custom paths with repeatable `--path` arguments:

```powershell
python tools/vst3_library_scanner.py --path "D:\\VST3" --path "C:\\Program Files\\Common Files\\VST3" --output vst3-inventory.json
```

Default scan roots cover the standard system and user VST3 locations on Windows, macOS, and Linux.

## Metadata and safety
- Reads public `Contents/Resources/moduleinfo.json` only. Never loads or executes a plug-in binary.
- The Steinberg SDK-generated moduleinfo.json in the current HMS Windows bundle contains trailing commas. A string-aware parser cleanup handles those without editing the source manifest.
- Reports vendor, product, version, public class IDs, categories, and subcategories.
- Profile mapping remains null / unknown; plug-in names are not treated as proof of instrument identity.
- A discovered class is not proof of MIDI input, DAW routing, or a particular preset.
- Does not inspect VST2 or proprietary formats, Kontakt NKI/NKX/NICNT/NKC internals, sample zones, groups, or keyswitch maps.

## Evidence
Local validation against the downloaded HMS Windows VST3 bundle found one bundle with zero metadata errors. Four unit tests cover trailing commas, escaped strings, bundle discovery, unknown profile mapping, no-binary-load behavior, and malformed manifests. CI runs the same test module.
