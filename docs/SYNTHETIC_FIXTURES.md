# HMS — Synthetic Audio Fixture Set

**Status:** Generator and determinism test committed; no fixture WAV files are checked in.  
**Provenance:** Fully synthetic, generated locally from deterministic equations and a fixed noise seed.

## Generate
```bash
python tools/generate_synthetic_fixtures.py --output-dir build/fixtures
```

The generator writes seven mono PCM16 WAV files and a JSON manifest containing sample format, duration, sample count, provenance, and SHA-256.

## Fixture strata
- `silence`: no voiced signal.
- `tone_220`, `tone_440`: stable pure tones.
- `harmonic_220`: fundamental plus second and third harmonics.
- `glide_220_330`: continuous ascending pitch trajectory.
- `vibrato_220`: frequency modulation around 220 Hz.
- `seeded_noise`: deterministic low-level noise.
- `two_note_phrase`: two stable notes separated by a silent gap, for note-hypothesis segmentation tests.

## Verification
`tests/test_fixture_generator.py` generates the corpus twice and verifies identical manifests, file bytes, SHA-256 values, and WAV metadata.

## Limitations
These fixtures validate plumbing, determinism, and known synthetic conditions. They do not represent human vocal anatomy, breathiness, consonants, room acoustics, microphone response, or natural humming variability. They cannot replace consented human recordings or musician-reviewed annotations and must not be used alone to claim transcription quality.
