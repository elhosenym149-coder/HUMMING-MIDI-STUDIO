# HMS — Prototype Artifact Inventory

**Review date:** 2026-11-28  
**Status:** Historical inspection notes; not a fresh build or runtime verification.

## Artifact A — HummingMidiStudio-VST3-project.zip
- **Artifact identity:** previously supplied archive named HummingMidiStudio-VST3-project.zip.
- **Hash:** not recorded in the available inspection notes; must be computed from the original archive before archival/reproduction.
- **Reported project stack:** C++17 and JUCE 8.0.4.
- **Inspected/reported components:**
  - AudioProcessor with audio input and MIDI output.
  - YIN-style fundamental-frequency estimation.
  - Analysis window of 2048 samples and hop of 512 samples.
  - Monophonic frequency-to-MIDI-note conversion.
  - Eight fixed maqam choices: Rast, Bayati, Hijaz, Nahawand, Saba, Sikah, Kurd, Ajam.
  - Tonic chromatic choices.
  - Strict / Expressive / Raw modes.
  - Gate threshold in dB.
  - Pitch-bend range configured through RPN 0, reported as ±2 semitones.
  - VST3 and Standalone CMake targets.
- **Known limitations from inspection:**
  - Monophonic only.
  - MIDI channel 1 path; no complete polyphonic/MPE event model.
  - No Drawing-to-Music engine.
  - GenericAudioProcessorEditor rather than a completed product UI.
  - README described latency around 50 ms, but it was not independently measured.
  - Archive documentation stated build/testing had not yet been performed.
- **Disposition:** research/prototype reference only. Not accepted as production architecture. Do not copy into HMS mainline without a separate source, license, architecture, and provenance review.

## Current recovery status
- The original archive was not found among files attached to the current conversation or in the searched personal Library results on 2026-11-28.
- The historical inspection notes remain usable as reported context, but the archive itself is not available here for hashing, fresh inspection, or reproducible build verification.
- This is an evidence blocker, not permission to reconstruct or substitute an unverified archive.

## Reproduction actions required
1. Reacquire the exact original archive.
2. Compute SHA-256 and record file size and acquisition date.
3. Preserve an immutable copy outside the production source tree.
4. Inspect source tree and dependency manifests.
5. Reproduce build in a clean environment, recording compiler, OS, JUCE version, and commands.
6. Run tests and separately verify plugin load/audio/MIDI behavior in FL Studio.
7. Compare prototype behavior against current HMS requirements and record gaps.

## Evidence boundary
The notes above summarize a previous inspection. They do not prove the archive is currently available, that the project builds, or that any feature works on the user's machine.
