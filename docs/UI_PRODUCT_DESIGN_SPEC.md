# HMS — Product UI & Interaction Design Specification

**Status:** Visual direction and component contract. The VSTGUI implementation remains a compact editor; the full arrangement/library workspace is a separate HMS Studio companion surface.

## 1. Product surfaces
### HMS Studio (desktop companion)
The full workspace owns DAW selection, host connection status, arrangement recognition, multi-track instrument palette, library inspection, candidate comparison, MIDI preview, and export/import workflows.

### HMS VST3 (in-DAW plug-in)
The VST3 editor stays compact and focused: input mode, maqam/tonic, target role/profile, live signal state, interpretation controls, and MIDI output diagnostics. It must not display controls that the current engine does not implement.

Both surfaces share design tokens, icon vocabulary, profile registry, and interaction states.

## 2. Visual language
- Canvas #10141B; panels #171E28; raised panels #202A37; fields #111923.
- Primary text #F2F5F8; secondary text #91A0B2.
- Maqam/selected-performance accent: warm gold #E8B45B.
- Live signal/MIDI activity: teal #58C7B5.
- Dividers #344151.
- Semantic status: teal verified/active, amber needs attention, slate unavailable/unknown, red only for errors/destructive confirmation.
- Use an 8-point spacing rhythm, 8–12 px corner radii, restrained shadows, and a readable sans-serif. Reserve monospace for note numbers, MIDI channels, IDs, and diagnostics.

## 3. Main Studio layout
1. Top bar: HMS identity, live engine status, selected DAW and connection state, settings/help.
2. Performance Input: Humming, Singing, Instrument Imitation, Beatboxing/Percussion, Recorded Audio (experimental), Auto-detect.
3. Arrangement Recognition: scan action, host snapshot, track rows with instrument icon, exact name, plug-in/patch, confidence, and selected/context/destination state.
4. Target Performance: target instrument, role, techniques, maqam/tonic, register and expression settings.
5. Instrument Palette: categorized pictograms for voice, guitar, bass, keys, strings, winds, brass, oud/qanun/ney, drums, hand percussion, ensemble and custom profiles.
6. MIDI Output: piano-roll preview, pitch/expression curve, timing grid, output track, preview, send/import and export.
7. Diagnostics footer: host/API capability state, latency, audio input, MIDI output, snapshot freshness and warnings.

## 4. Icon system
Icons are semantic assets, not emoji-only placeholders in the final Studio UI. Use one consistent stroke family and a 24 px grid with 2 px default stroke, optically centered silhouettes, and filled selected states.

Required families: input (waveform, microphone, voice, instrument, percussion, auto-detect); hosts (Ableton Live, Cubase, FL Studio, generic DAW); libraries (Kontakt, instrument library, preset, patch, keyswitch, articulation); instruments (guitar, bass, piano, organ, synth, violin, cello, strings, flute, clarinet, sax, trumpet, brass, oud, qanun, ney, drum kit, darbuka, riq, tabla, ensemble); workflow (scan, refresh, destination, context track, preview, send, export, import, undo, warning, verified, unsupported, settings).

Brand/host marks must follow vendor trademark/logo-use rules; use neutral host icons if brand assets cannot be used.

## 5. Interaction and transitions
- DAW connection: disconnected → connecting → connected / limited / failed.
- Scan: idle → scanning (progress and cancel) → results → stale snapshot → refresh required.
- Track selection: context tracks may be multi-selected; exactly one destination is highlighted unless multi-destination is explicitly supported.
- MIDI output: preview → validation → confirmation → sending/importing → success/error. Never show success before the host confirms it.
- Instrument profile: detected → confidence-ranked suggestions → user accepted / manual mapping → verified.
- Motion: 120–180 ms for selection/focus; 180–240 ms for panel transitions; no audio-critical meter animation beyond smooth level decay. Respect reduced-motion settings.

## 6. State clarity
Every host/library field is tagged as observed from host, read from a public manifest, supplied by a KSP/profile bridge, inferred by HMS (with confidence), manually entered by user, or unknown/unsupported.

Do not use a confidence percentage for a deterministic host-provided fact. Confidence applies to inference only.

## 7. Accessibility
Maintain strong contrast and minimum 12–13 px body text in the full desktop workspace. Every icon has a text label or accessible name. Support keyboard navigation, visible focus, and 100–200% Windows display scaling. Never rely on color alone for state. Use clear destructive confirmation and undo for any project write.


## 8. Composer, Harmony Lab and MIDI Transform

The full HMS Studio companion adds four connected workspaces:
- **Composer:** source melody/brief, maqam and tonic, tempo/meter/style, register, instrument-role lanes and editable arrangement.
- **Harmony Lab:** lead melody, chord progression/voicings, independent harmony line, bass and percussion lanes; candidate compare and Regenerate/Variation.
- **MIDI Transform:** source track selection, target maqam/tonic/melody/register/instrument, preserve/change controls and a before/after event diff.
- **MIDI Knowledge Library:** local collections, content-derived tags, style/role/meter/tempo filters, source/license/provenance and pattern preview.

The workspaces share one stateful composition brief and selected candidate. Lock controls must be visible for melody, maqam, tonic, register, tempo/meter, chords and user-edited notes. Regenerate changes only unlocked dimensions. Source/detected material, generated proposals and user edits must have distinct lane provenance.

Use dedicated vector icons for Compose, Transform, Harmony, Counter-line, Chords, Bass, Rhythm, Maqam, Knowledge Library, Regenerate, Lock, Compare, Preview and Export. Color-code role lanes while retaining icon and text labels. Long-running scan/generation jobs show progress and cancellation. No control may be decorative: unsupported or unimplemented actions are disabled with an explanation.

All workspaces share the same selected phrase, track, time range and locked musical brief. Cross-navigation from a library pattern, chord, counter-line or transform result opens the corresponding Composer/Harmony/Piano Roll context without losing edits. Generated candidates retain links to their seed, source knowledge and parent candidate; transformed takes retain a link to the immutable source and event diff. Switching views never silently regenerates material or commits DAW changes.

## 9. Delivery gates
- [x] Define shared visual tokens and icon families.
- [x] Define full Studio information architecture and state transitions.
- [ ] Implement the desktop Studio shell and reusable component library.
- [ ] Replace emoji-only instrument selector visuals with consistent vector icons.
- [ ] Implement scan/track-selection/preview/send states against real adapters.
- [ ] Validate VSTGUI layout on Windows and in all target DAWs.
- [ ] Add screenshot regression and keyboard/accessibility checks.
