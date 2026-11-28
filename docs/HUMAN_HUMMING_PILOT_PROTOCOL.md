# HMS — Human Humming Pilot Capture & Annotation Protocol

**Version:** 0.1  
**Status:** Preparation protocol only. No human recording has been collected or approved by this document.

## 1. Purpose and limits
Create a small, consented pilot corpus to expose failure modes in monophonic humming F0 and note-boundary analysis. The pilot is exploratory; it must not be used to claim population-level accuracy or set release thresholds from a small convenience sample.

## 2. Consent and privacy gate
- Obtain explicit, recorded consent before capture. State the purpose, internal research use, storage location, retention period, who can access the audio, whether any external service/model will receive it, and whether deletion can be requested.
- Do not collect legal names, phone numbers, email addresses, or other direct identifiers in the audio manifest. Use random participant IDs.
- Do not upload raw voice recordings to the public Git repository or CI artifacts. Keep them in access-controlled storage; publish only permitted metadata, annotations, and derived reports.
- Do not reuse a recording for model training, publication, public distribution, or a different purpose without separate permission.
- If consent or permitted-use scope is unclear, exclude the recording.

## 3. Capture format
- Preferred master: WAV, PCM 24-bit or PCM 16-bit, mono, 44.1 kHz or 48 kHz.
- Preserve the untouched original. Any resampled/filtered derivative must be a separately named artifact with processing provenance.
- Record device/microphone model when known, sample rate, bit depth, channel count, approximate mouth-to-mic distance, room/environment, and any clipping or interruptions.
- Use a quiet room for clean strata; record a separate noisy-room stratum rather than contaminating every sample.
- Avoid automatic noise suppression, AGC, echo cancellation, pitch correction, and lossy compression where possible. Record any unavoidable device processing.
- Keep comfortable, natural humming level; do not ask participants to force uncomfortable ranges or sustain notes beyond comfort.

## 4. Pilot recording set
For each consenting participant, aim for short, separate takes rather than one long recording:
1. Comfortable low, middle, and high held hums (about 2–4 seconds each).
2. Ascending and descending intervals, including a deliberate semitone movement where comfortable.
3. Smooth ascending and descending glides.
4. Natural vibrato and a separate straight-tone attempt if comfortable.
5. A short legato phrase and a detached-note phrase.
6. Soft/breathy humming and a gradual fade.
7. A controlled octave transition if the participant can do it comfortably.
8. A separate background-noise take only when safe and practical.
9. Arabic melodic examples with quarter-tone/neutral-third movement only when the participant is comfortable and the intended reference is documented.

Do not instruct participants to imitate copyrighted melodies. Use original short patterns or isolated pitch gestures.

## 5. Reference and annotation method
- Annotate the actual recorded humming, not only the intended notes. A requested 220 Hz hum is not ground truth unless the recording itself measures that frequency.
- Two reviewers independently mark voiced/unvoiced regions and continuous F0 on a subset; adjudicate disagreements and retain both original annotations plus the adjudicated version.
- Use interval annotations as the canonical human-reviewed record: start/end time, voiced flag, F0 samples/curve or a documented sampling grid, confidence, reviewer, annotation tool/version, and ambiguity notes.
- Frame-aligned CSV is a generated adapter for a specific estimator's frame grid. Record frame length, hop, centering convention, and timestamp origin. Never silently shift frames to make results align.
- If a reference tone or instrument is used, record its measured calibration and do not treat it as the participant's actual pitch trajectory.

## 6. Required metadata per recording
- pseudonymous participant ID and consent reference stored separately from audio;
- fixture ID, original-file SHA-256, duration, sample rate, channels, encoding;
- capture device/microphone and known processing;
- environment/noise stratum and take description;
- permitted-use/access policy and retention/deletion status;
- annotation version, reviewer IDs (pseudonymous), and adjudication status.

## 7. Pilot review outputs
Report results separately by voice, pitch range, gesture type, noise condition, and annotation confidence. Include failures and excluded takes. Do not collapse the pilot into one headline accuracy score. Use pilot evidence to decide whether the estimator, frame policy, confidence gate, and annotation procedure need revision before setting numeric acceptance thresholds.

## 8. Exit criteria
The pilot is ready for benchmark use only when consent scope is verified, file hashes and metadata are complete, annotations have been reviewed, disagreement is documented, the evaluation adapter is reproducible, and no restricted audio has entered public CI or the repository.
