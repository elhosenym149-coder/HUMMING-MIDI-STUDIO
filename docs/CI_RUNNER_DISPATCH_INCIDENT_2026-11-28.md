# GitHub Actions Runner Dispatch Incident — 2026-11-28

## Status

**Classification:** CI infrastructure / account-policy investigation  
**Application-code result:** Not evaluated by these failed runs  
**Root cause:** Unknown; do not attribute this to the HMS code or to a confirmed GitHub outage.

The repository's workflow creates both matrix jobs, but GitHub terminates them before assigning a hosted runner. No workflow step executes, so these runs provide no evidence that the newly added tests pass or fail.

## Evidence

Workflow: `.github/workflows/toolchain-spike.yml`  
Workflow name: `HMS Toolchain Spike`  
Requested labels: `ubuntu-latest`, `windows-latest`

| Run | UTC creation time | Job IDs | Result |
|---|---|---|---|
| [169](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46180460880) | 2026-11-28 19:18:18Z | 141088693103, 141088693360 | Both failed before runner assignment |
| [170](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46180824601) | 2026-11-28 19:22:21Z | 141089725556, 141089725709 | Both failed before runner assignment |
| [171](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46185243401) | 2026-11-28 20:13:21Z | 141103570834, 141103571104 | Both failed before runner assignment |
| [172](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46189428375) | 2026-11-28 21:01:38Z | 141116601024, 141116601195 | Both failed before runner assignment on a direct push to `main` |
| [173](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46189481445) | 2026-11-28 21:02:14Z | 141116767229, 141116767399 | Both failed before runner assignment |
| [174](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46189485180) | 2026-11-28 21:02:17Z | 141116778807, 141116779094 | Both failed before runner assignment |
| [175](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46189489350) | 2026-11-28 21:02:19Z | 141116791723, 141116791962 | Both failed before runner assignment |

Run 171 API evidence:
- Ubuntu job: completed / failure at 20:13:24Z; `runner_id=0`; empty `runner_name`; `runner_group_id=0`; `steps=[]`.
- Windows job: completed / failure at 20:13:23Z; `runner_id=0`; empty `runner_name`; `runner_group_id=0`; `steps=[]`.
- Both jobs requested standard hosted labels, not self-hosted labels.
- The job-step endpoint returned an empty array.
- Downloading the job log returned HTTP 404 / `BlobNotFound`, consistent with no runner log being created.
- The GitHub Status history showed no Actions incident reported on 2026-11-28 at the time checked. This does not rule out an account-specific or unreported service issue.

Run 172 was triggered by a direct push to `main` after the workflow gained a normal `push: branches: [main]` trigger. Both jobs again completed within 2–3 seconds with `runner_id=0`, empty runner names, and `steps=[]`; both job-log downloads returned `BlobNotFound`. This demonstrates that the failure is not limited to `pull_request` events. The Windows check-run reports one annotation, but the available connector cannot retrieve the annotation text; the repository owner should inspect it in the GitHub Actions UI. Runs 173–175 were also created by subsequent documentation commits while the push trigger was active; all six additional jobs repeated the same zero-runner / empty-steps failure. The push trigger was then removed to prevent every documentation commit from creating another pre-runner failure while the account-side blocker is unresolved. PR #5 then produced runs 181 and 183; the full job payloads again show `runner_id=0`, empty runner names, `runner_group_id=0`, and `steps=[]`, with each job starting and completing within roughly two seconds. The workflow definition still requests ordinary `windows-latest` and `ubuntu-latest` hosted labels, and the repository metadata confirms the repository is private and enabled (not disabled). These observations narrow the failure to hosted-runner dispatch or an account/repository Actions restriction, but do not identify which one.

## Interpretation

The workflow file was accepted far enough for GitHub to create the two jobs. The failure occurs before checkout and before any command, compiler, dependency installation, or HMS test runs. Editing YIN, UMEM, pYIN, or the test code cannot fix a runner that was never assigned.

Potential causes still to distinguish:
1. Included GitHub Actions compute minutes or a spending/budget restriction for this private repository's owner account.
2. Repository or account Actions policy preventing GitHub-hosted runner execution.
3. An account-level restriction or runner-provisioning issue that is not exposed in the available job payload.
4. A transient GitHub-side dispatch failure.

No one of these causes is confirmed by the available API evidence.

## Required account-side diagnostic sequence

These checks require the repository owner's GitHub web/account settings; the connected read-only repository integration cannot inspect billing or all Actions administration settings.

1. **Billing:** Open the owner account's Settings → Billing and licensing / Usage, then inspect GitHub Actions compute usage for the current billing cycle. Check included minutes, remaining allowance, budgets, spending limits, and any payment warnings. Private repositories use plan-dependent included compute usage; see [GitHub Actions billing and usage](https://docs.github.com/en/actions/concepts/billing-and-usage).
2. **Repository policy:** Open this repository's Settings → Actions → General. Confirm Actions are enabled and the policy permits GitHub-hosted runners and the standard runner types requested by this workflow.
3. **Run annotations:** Open each run and inspect the run summary / job annotations. Record any explicit reason such as spending limit, billing restriction, invalid runner request, or hosted-runner acquisition failure.
4. **Run annotations:** For run 172, inspect the Windows check's single reported annotation in particular; the annotation text is not available through the connected read-only integration.
5. **Repository type context:** This is a private repository. Confirm the owner account plan and the included private-repository Actions minutes/spending settings against the current billing cycle; do not assume public-repository free-minute terms apply.
6. **Escalation:** If billing and repository policy are clear and annotations do not explain the failure, contact GitHub Support (or the available GitHub support channel) with the repository name, UTC timestamps, run IDs 46180460880 / 46180824601 / 46185243401, job IDs above, and the `runner_id=0`, `steps=[]` evidence. Ask them to inspect the hosted-runner dispatch rejection for the private repository owner account.

## HMS engineering policy while blocked

- Do not create repeated marker PRs just to retry the same pre-runner failure.
- Do not weaken tests or remove the hash-pinned schema validator to make the workflow appear green.
- Keep the expanded evaluator, synthetic annotation, UMEM semantic/schema, and pYIN comparator checks marked **implemented but CI-unverified** until a runner actually executes them.
- Continue static review and any independently executable validation available; record exact commands and outcomes.
- Once runner dispatch is restored, run the complete workflow on both Windows and Ubuntu and inspect every step before updating verification status.
