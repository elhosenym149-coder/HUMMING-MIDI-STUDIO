# HMS Engineering Loop — 2026-11-28

**Scope:** evaluator hardening, UMEM semantic validation, trajectory timing provenance, and comparator reproducibility.  
**Repository:** `elhosenym149-coder/HUMMING-MIDI-STUDIO`  
**Status:** Changes committed on `main`; fresh cross-platform execution remains pending.

## 1. Engineering findings

1. The UMEM draft schema described tempo points and expression/pitch curves more completely than the semantic validator enforced. The validator now checks tempo-map ordering and BPM validity, provenance record shape, event origin/confidence, pitch-curve frequency/confidence, expression-curve metadata, and signed-int64 constraints.
2. Python treats `bool` as an `int`; validators now explicitly reject booleans in integer timestamp/sample fields. Extreme integers are handled without leaking `OverflowError`.
3. A source duration expressed in integer nanoseconds can fall between sample boundaries. The validator now uses a ceiling conversion when deriving the maximum valid exclusive sample index, avoiding false rejection caused by truncating fractional sample boundaries; a paired negative test rejects the next sample beyond that boundary.
4. The cents evaluator now computes logarithmic pitch differences without forming a potentially overflowing frequency ratio; extreme finite F0 inputs remain representable in the report.
5. The trajectory format previously exposed a single frame timestamp, while synthetic reference pitch was evaluated at the center of the analysis window. The experimental format now distinguishes the window-start grid anchor from the nominal window-center pitch-reference time.
6. Synthetic annotation sidecars now preserve fixture and annotation hashes, sample rate, frame size/hop, timestamp convention, and pitch-reference convention.
7. Full Draft 2020-12 schema validation is now wired into CI using a pinned and hash-verified test-only dependency set; it does not enter the HMS runtime.
8. pYIN comparison previously reported mostly summary statistics. It now uses the same frame-level evaluator as HMS, verifies frame-count alignment, records exact runtime/package/fixture provenance, and supports an explicit required librosa version.

## 2. Files and tests changed

- `tools/validate_umem_draft.py` and `tests/test_umem_validator.py`
- `tools/evaluate_pitch_trajectory.py` and `tests/test_pitch_evaluator.py`
- `schemas/umem-v0.2-draft.schema.json`, `tests/test_umem_draft.py`, and `tests/test_umem_json_schema.py`
- `requirements-ci-schema.txt` and `docs/SCHEMA_VALIDATOR_DEPENDENCIES.md`
- `tools/generate_synthetic_annotations.py` and `tests/test_synthetic_annotations.py`
- `tools/compare_pyin.py` and `tests/test_pyin_comparator.py`
- `experiments/yin_baseline/src/yin_probe.cpp` and `tools/test_yin_probe.py`
- Evaluation, comparator, toolchain, Stage 0, and decision-log documentation.

The expanded Python unit-test files now contain 64 test methods in total across the UMEM validator, pitch evaluator, schema-reference checks, synthetic annotation metadata, and pYIN alignment tests. Four additional pYIN comparator tests were added during the follow-up review. This is a test inventory count, **not a passing test result**.

## 3. Verification state

- Earlier successful cross-platform run: [Actions run 46179218283](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46179218283). It predates the changes listed in this loop.
- Later validation runs 169–175 created Windows and Ubuntu jobs, but all fourteen jobs ended before runner assignment with empty step lists and `runner_id: 0`. Run 171 included the full-schema dependency install and latest suite, but no workflow step executed. The evidence does not identify a root cause.
- Therefore the latest evaluator, UMEM, full-schema validator, trajectory metadata, and comparator changes have **not** been verified by a fresh Windows/Ubuntu CI run.
- librosa 1.0.1 and CREPE have not been executed in this environment. No comparator dependency is adopted.
- No human recordings, human annotations, production UMEM contract, real-time latency result, or FL Studio compatibility result is claimed.

## 4. Next loop

1. Obtain a functioning Windows/Ubuntu Actions execution path without generating repeated empty validation PRs.
2. Run compileall, the complete Python unit suite, C++ build/CTest, WAV-to-pitch, synthetic evaluation, and MIDI parse-back on both runners.
3. Resolve any actual failures and preserve the resulting logs/artifacts.
4. Run pYIN 1.0.1 in an isolated Python 3.12+ environment using `--require-librosa-version 1.0.1`; retain the JSON report and compare against HMS YIN on identical fixture hashes.
5. Review CREPE model-weight provenance and licensing before any execution/adoption.
6. Continue UMEM contract review; do not freeze it without an explicit architecture decision.


## Static review addendum — YIN numeric configuration

A further source review found that `estimate_yin` validated parameter ordering but did not explicitly reject non-finite configuration values before floating-point lag calculations and integer conversion. The estimator now rejects non-finite configuration parameters and checks calculated lag bounds before converting to `size_t`. Regression cases cover NaN/infinite sample rates and a finite but implausibly small minimum frequency. The C++ changes are committed but have not been compiled or executed because the runner-dispatch issue remains unresolved.
## 5. Follow-up review and CI dispatch investigation

1. Inspected the actual job records for runs 169–171. All six Windows/Ubuntu jobs terminated in approximately 2–3 seconds with `runner_id=0`, an empty runner name, and no steps. The latest job-log request returned `BlobNotFound`. The failure is pre-runner; no compiler, dependency, or HMS test command ran.
2. Checked GitHub's public status history for 2026-11-28: no Actions incident was reported on that date at the time checked. This does not rule out owner-account billing, repository policy, or an account-specific dispatch restriction.
3. Added `docs/CI_RUNNER_DISPATCH_INCIDENT_2026-11-28.md` with exact run/job evidence, a cautious root-cause assessment, and the required owner-side billing/policy/annotation checks. No repeated marker PR was created.
4. Static review of `tools/compare_pyin.py` found that its frame adapter trusted pYIN's numeric ranges and direct callers' frame configuration. It now rejects invalid sample/frame/hop settings, non-finite/out-of-range probability thresholds, non-positive or infinite F0 values, out-of-range finite voiced probabilities, and numeric conversion overflow. The pYIN unit tests now cover these cases, including extreme integers.
5. Temporarily added a `push: branches: [main]` trigger and confirmed run 172 reproduced the same pre-runner failure on a direct push. This rules out a PR-only trigger problem, but does not distinguish billing/quota, account/repository policy, or GitHub-side dispatch causes. Its Windows check-run exposes one annotation; its text still needs owner-side inspection.
6. Documentation commits produced runs 173–175 with the same zero-runner failure. The push trigger was then removed to avoid creating a new failed run for every subsequent main-branch documentation commit; the final workflow retains `pull_request` and `workflow_dispatch` triggers.
7. Updated `docs/VERIFICATION.md` so the latest expanded evaluator and UMEM suite is explicitly pending execution rather than implying that the new tests passed.

**Verification boundary:** These latest edits and the newly added pYIN tests have not been executed. A subsequent static test-file audit found that `tests/test_pitch_evaluator.py` used `math.isfinite` without importing `math`; the missing import was added in commit `2b4c459ecccc1cfd9b70a0413655872dfcf5f39a`. This was a statically identified defect and a source-level correction, not a test execution. The complete suite remains unverified. The GitHub Actions runner-dispatch blocker remains unresolved and must not be represented as an HMS code failure or a passing test run.

