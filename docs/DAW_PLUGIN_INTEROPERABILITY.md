# HMS — DAW & Plug-in Interoperability Contract

**Status:** Architecture contract and implementation plan; host-specific runtime validation is pending.  
**Targets:** FL Studio, Ableton Live Lite, Cubase AI 16, Native Instruments Kontakt 8, and generic VST3 instruments.

## 1. Goal
HMS should recognize the musical destination that the user has actually loaded, let the user select existing instruments, and continue the arrangement without damaging existing work. The same musical event model must work across hosts. DAW-specific discovery and write operations belong in adapters, not in the pitch/instrument inference engine.

## 2. Three independent layers
1. HMS performer: audio capture, humming/singing/instrument imitation analysis, maqam interpretation, note/gesture reconstruction, and expressive MIDI generation.
2. Host adapter: discovers what the DAW exposes (tracks, channels, plug-in instances, routing, tempo, selected region, and MIDI write/import facilities).
3. Instrument/library profile: describes the target's range, polyphony, articulation, keyswitches, CCs, tuning, and confidence/provenance.

A discovered track is not automatically an identified instrument. A plug-in name is not automatically a preset name. A preset name is not automatically an articulation map.

## 3. Adapter contract
Every adapter implements these logical operations; unavailable operations return an explicit unsupported result:
- connect(): report host/version/edition and adapter version.
- capabilities(): list read/write operations actually supported by this host/edition.
- scan_project(): read-only inventory with a fresh snapshot ID.
- refresh_inventory(): discard stale channel indices and retrieve a new snapshot.
- get_destination(snapshot_id, destination_id): validate that the destination still exists.
- get_context(destination_ids): return only exposed musical context (tempo, meter, regions, notes, routing, role labels).
- preview_midi(destination_id, clip): validate and show what would be written.
- write_midi(destination_id, clip, mode): require explicit user action; default mode is append/import, never destructive replace.
- export_midi(clip): produce a standard MIDI file with event and loss metadata.
- diagnostics(): report missing permissions, unsupported API, stale snapshot, invalid mapping, and host errors.

### Canonical destination record
Each record should carry host ID/version/edition, adapter version, snapshot ID, host-provided persistent instance/track ID if available, current index only as a temporary address, exact displayed track name, plug-in/vendor/format/patch if exposed, track type, MIDI/audio status, routing, MIDI port/channel, inferred instrument/role separately from observed facts, selected profile/version, confidence/provenance, and read/write capabilities.

Never treat a name hash or index as a permanent host GUID. Re-scan and validate immediately before writing.

## 4. Capability evidence states
| State | Meaning |
|---|---|
| Unknown | No evidence; do not infer support. |
| Planned | Contract/design exists; no implementation evidence. |
| Prototype | Code exists but has not passed a real host session. |
| Host-observed | A real host session exposed the stated data. |
| MIDI-verified | A fixture was recorded/played at the intended destination. |
| Production-verified | Repeatable tests, recovery, undo, and compatibility matrix passed. |

The UI shows the evidence state near each host action. A successful plug-in scan is not proof of MIDI routing, and MIDI routing is not proof of articulation mapping.

## 5. Host target matrix

### FL Studio
Existing prototype: read-only Channel Rack/Mixer inventory bridge and append-only Piano Roll script. It has not been executed inside the user's FL Studio installation; destination identity is best-effort, and the importer is offline. Next: stale-snapshot validation, selected channel confirmation, preview, append, rollback/undo evidence, and MIDI event routing test.

### Ableton Live Lite
Baseline: install HMS as VST3 where supported, route MIDI through standard Live tracks/ports when the installed edition exposes the required path, and always support Standard MIDI File import/export. Virtual MIDI ports may be offered as an optional live bridge after host/device tests.

Max for Live / Live Object Model is an optional enhanced path only if the user's installed Live edition/license includes Max for Live. It is not a dependency for Live Lite. MIDI Remote scripts are control-surface scripts, not a general project-inspection API.

Verification: import a multi-track MIDI fixture, route one track to a loaded instrument, test pitch bend/CC, save/reopen the Set, and confirm no pre-existing clips changed.

### Cubase AI 16
Baseline: MIDI tracks, configured MIDI inputs/outputs, VST instrument routing, and Standard MIDI File import/export. MIDI Remote API is for controller-surface scripts and mappings; do not treat it as an API for reading arbitrary project tracks or Kontakt internals.

A deeper project scanner requires a separately verified supported Cubase interface or a user-driven export/selection workflow. Verification: record live notes or import a fixture, route to a Kontakt VST instrument, test expression/channel, save/reopen, and compare project state.

### Native Instruments Kontakt 8 and libraries
Kontakt is a MIDI destination hosted by Ableton, Cubase, or another supported DAW. HMS can identify the Kontakt plug-in instance when the host reports it, but cannot assume access to the loaded NKI's private state, sample zones, encrypted containers, groups, or full articulation setup.

Library metadata can come from an author-provided manifest, a user-authored profile, public/user-accessible metadata where permitted, or an optional KSP handshake authored for the instrument. The KSP handshake is opt-in and may report only what the instrument author exposes: patch identity, supported articulations, keyswitch notes, MIDI CCs, range, tuning, and profile version.

When no reliable map exists, HMS uses standard MIDI and asks the user to map articulations. Never infer keyswitches from a patch name. Verify at least one Kontakt Factory Library patch and one third-party library with exact versions and MIDI evidence.

### Generic VST / VST3 and other instruments
Prefer public VST3 bundle metadata (for example moduleinfo.json where present) and metadata supplied by the DAW host. Normalize vendor, product, version, class/category, plug-in ID, bus layouts, exposed parameters, MIDI/event input/output, and program lists only when actually available.

A separate scanner may inspect user-approved plug-in folders and manifests. It must not execute arbitrary plug-in code just to inspect a file. VST2, proprietary plug-in formats, and closed library containers are host-reported or manually profiled unless a supported licensed reader exists.

A VST3 plug-in loaded as an effect cannot enumerate other plug-ins in its host unless the host explicitly provides that facility.

## 6. Library profile manifest
HMS will define a versioned hms_instrument_profile.json format. Minimum fields: schema version, profile ID, display name, aliases, vendor, source plug-in/library, source version; family/subtype, playable range, transposition, tuning and microtonal support; mono/polyphony behavior and preferred roles; articulation names and evidence state; keyswitch note/channel, CC number/range, program/bank, articulation lane mapping; metadata provenance, user overrides, confidence, reviewer, and last verified host.

Missing fields remain null/unknown. User overrides are stored separately from vendor/library source facts.

## 7. Non-destructive continuation rules
- Scan is read-only and user initiated.
- Every scan has a snapshot ID and expiry/refresh rule.
- Before writing, revalidate the chosen destination against the latest snapshot.
- Display exact destination name, plug-in, channel/track and output route.
- Preview note count, time range, pitch range, articulation messages, and conflicts.
- Append/import is the default. Replace is a separate explicit operation with a backup and undo/recovery path.
- Never clear a Piano Roll, delete clips, change routing, or overwrite a track silently.
- If a host API cannot provide safe writes, export a MIDI file and explain the manual import path.

## 8. Test matrix and release gates
For every host/version/edition, record OS, DAW exact version/edition, plug-in format/version, Kontakt/library patch version where applicable, discovery result and observed fields, MIDI note-on/off/pitch bend/CC/channel/timing results, destination identity stability after reorder/rename/reload, append behavior, preservation of existing notes/clips, undo/rollback, screenshots/logs, and a reproducible MIDI fixture.

No host is marked supported until its MIDI destination test passes. No library is marked library-aware until its articulation metadata is verified.

## 9. Official technical references
- Ableton Max for Live and Live Object Model: https://help.ableton.com/hc/en-us/articles/5402681764242-Controlling-Live-using-Max-for-Live
- Ableton Live 12 Max for Live availability: https://www.ableton.com/en/live-manual/12/max-for-live/
- Ableton third-party Remote Scripts: https://help.ableton.com/hc/en-us/articles/209072009-Installing-third-party-remote-scripts
- Cubase AI 16 MIDI Remote API: https://www.steinberg.help/r/cubase-ai/16.0/en/cubase_nuendo/topics/midi_remote/midi_remote_api_c.html
- Cubase AI 16 MIDI track routing: https://www.steinberg.help/r/cubase-ai/16.0/en/cubase_nuendo/topics/recording/recording_setting_the_midi_channel_and_output_t.html
- Kontakt Script Processor reference: https://docs.native-instruments.com/ni-tech-manuals/ksp-manual/en/welcome-to-ksp
- Steinberg VST3 SDK plug-in model: https://github.com/steinbergmedia/vst3sdk
