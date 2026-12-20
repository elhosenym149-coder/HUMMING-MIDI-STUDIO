# name=HMS Arrangement Bridge
"""Read-only FL Studio Channel Rack and Mixer inventory exporter."""
import hashlib
import json
import os
import re
import tempfile
import channels
import mixer
import plugins

_last_payload = None


def _bridge_dir():
    override = os.environ.get("HMS_BRIDGE_DIR")
    if override:
        return os.path.abspath(os.path.expanduser(override))
    return os.path.join(
        os.path.expanduser("~"), "Documents", "Image-Line", "FL Studio",
        "Settings", "HMS Bridge"
    )


def _safe(fn, default=None):
    try:
        return fn()
    except Exception:
        return default


def _destination_key(name, plugin_name, channel_type, duplicate_ordinal):
    """Best-effort channel identity; FL Studio exposes no persistent channel GUID here."""
    identity = {
        "channel_name": str(name or "").strip().casefold(),
        "plugin_name": str(plugin_name or "").strip().casefold(),
        "channel_type": channel_type,
        "duplicate_ordinal": int(duplicate_ordinal)
    }
    encoded = json.dumps(identity, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    digest = hashlib.sha256(encoded.encode("utf-8")).hexdigest()[:20]
    return "hms-fl-channel-v1-" + digest


def _instrument_hint(name):
    text = re.sub(r"[^a-z0-9]+", " ", str(name or "").casefold()).strip()
    words = set(text.split())
    rules = [
        (("darbuka", "tabla", "riq", "drum", "drums", "percussion", "frame drum"), "🥁", "percussion"),
        (("bassoon", "bass clarinet"), "🪈", "woodwinds"),
        (("contrabass", "double bass", "violin", "viola", "cello", "string", "strings"), "🎻", "bowed_strings"),
        (("synth bass", "sub bass", "808 bass"), "🎛", "electronic"),
        (("bass",), "🎸", "bass"),
        (("guitar",), "🎸", "guitar"),
        (("piano", "keys", "keyboard"), "🎹", "keys"),
        (("organ", "synth", "synthesizer"), "🎛", "electronic_keys"),
        (("flute", "piccolo", "clarinet", "oboe", "ney", "kawala", "nay"), "🪈", "winds"),
        (("sax", "saxophone"), "🎷", "woodwinds"),
        (("trumpet", "trombone", "horn", "tuba"), "🎺", "brass"),
        (("oud", "qanun", "buzuq", "saz", "baglama", "sitar", "harp", "mandolin", "banjo"), "🪕", "plucked_strings")
    ]
    for keywords, icon, family in rules:
        for keyword in keywords:
            matched = keyword in words if " " not in keyword else (
                (" " + keyword + " ") in (" " + text + " ")
            )
            if matched:
                return {"icon": icon, "family_hint": family, "basis": "explicit_name_match"}
    return {"icon": "🔎", "family_hint": "unknown", "basis": "no_name_match"}


def _collect_inventory():
    rows = []
    identity_occurrences = {}
    count = int(_safe(lambda: channels.channelCount(1), 0) or 0)
    for index in range(count):
        name = _safe(lambda i=index: channels.getChannelName(i, True), "") or ""
        kind = _safe(lambda i=index: channels.getChannelType(i, True), None)
        valid = bool(_safe(lambda i=index: plugins.isValid(i, -1, True), False))
        plugin = _safe(lambda i=index: plugins.getPluginName(i, -1, 0, True), "") if valid else ""
        mixer_index_value = _safe(lambda i=index: channels.getTargetFxTrack(i, True), -1)
        try:
            mixer_index = int(mixer_index_value) if mixer_index_value is not None else -1
        except (TypeError, ValueError):
            mixer_index = -1
        mixer_name = _safe(lambda m=mixer_index: mixer.getTrackName(m), "") if mixer_index >= 0 else ""
        identity_base = (
            str(name or "").strip().casefold(),
            str(plugin or "").strip().casefold(),
            kind
        )
        duplicate_ordinal = identity_occurrences.get(identity_base, 0)
        identity_occurrences[identity_base] = duplicate_ordinal + 1
        destination_key = _destination_key(name, plugin, kind, duplicate_ordinal)
        rows.append({
            "channel_index": index,
            "channel_name": str(name),
            "destination_key": destination_key,
            "duplicate_ordinal": duplicate_ordinal,
            "destination_key_basis": "channel_name_plugin_name_channel_type_duplicate_ordinal",
            "destination_key_stability": "best_effort_not_host_guid",
            "channel_type": kind,
            "plugin_valid": valid,
            "plugin_name": str(plugin or ""),
            "instrument_hint": _instrument_hint(str(name) + " " + str(plugin or "")),
            "mixer_track_index": mixer_index,
            "mixer_track_name": str(mixer_name or ""),
            "color": _safe(lambda i=index: channels.getChannelColor(i, True), None),
            "muted": bool(_safe(lambda i=index: channels.isChannelMuted(i, True), False)),
            "solo": bool(_safe(lambda i=index: channels.isChannelSolo(i, True), False)),
            "selected": bool(_safe(lambda i=index: channels.isChannelSelected(i, True), False))
        })
    mixer_rows = []
    mixer_count = int(_safe(mixer.getTrackCount, 0) or 0)
    for index in range(mixer_count + 1):
        mixer_rows.append({
            "mixer_track_index": index,
            "mixer_track_name": str(_safe(lambda m=index: mixer.getTrackName(m), "") or ""),
            "color": _safe(lambda m=index: mixer.getTrackColor(m), None),
            "muted": bool(_safe(lambda m=index: mixer.isTrackMuted(m), False)),
            "solo": bool(_safe(lambda m=index: mixer.isTrackSolo(m), False)),
            "enabled": bool(_safe(lambda m=index: mixer.isTrackEnabled(m), True))
        })
    return {
        "schema_version": "1.0.0",
        "producer": "HMS FL Studio Arrangement Bridge",
        "host": "FL Studio",
        "inventory_kind": "channel_rack_and_mixer",
        "read_only": True,
        "tempo_bpm": _safe(mixer.getCurrentTempo, None),
        "channels": rows,
        "mixer_tracks": mixer_rows,
        "limitations": [
            "Playlist tracks are clip lanes, not instrument-bound tracks.",
            "Plugin and preset names are included only when exposed by FL Studio.",
            "This bridge does not read MIDI note contents or proprietary library metadata.",
            "Observed names must remain separate from inferred instrument roles."
        ]
    }


def _write_snapshot():
    global _last_payload
    serialized = json.dumps(_collect_inventory(), ensure_ascii=False, sort_keys=True, indent=2)
    if serialized == _last_payload:
        return
    folder = _bridge_dir()
    temp_path = None
    try:
        os.makedirs(folder, exist_ok=True)
        fd, temp_path = tempfile.mkstemp(prefix="hms-arrangement-", suffix=".tmp", dir=folder)
        with os.fdopen(fd, "w", encoding="utf-8") as handle:
            handle.write(serialized + "\n")
        os.replace(temp_path, os.path.join(folder, "hms_arrangement.json"))
        temp_path = None
        _last_payload = serialized
    except Exception as exc:
        print("HMS Bridge could not write inventory: " + str(exc))
    finally:
        if temp_path and os.path.exists(temp_path):
            try:
                os.remove(temp_path)
            except OSError:
                pass


def OnInit():
    _write_snapshot()


def OnProjectLoad(status):
    _write_snapshot()


def OnRefresh(flags):
    _write_snapshot()
