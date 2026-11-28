# Contributing to HMS

## Engineering change protocol
1. Identify affected requirements, modules, interfaces, and roadmap stage.
2. Review dependencies and downstream impact before editing.
3. Label work as research, prototype, or production.
4. Add or update tests with implementation.
5. Record evidence and limitations honestly.
6. Update architecture and decision records when contracts or boundaries change.
7. Keep changes focused and reviewable.

## Architecture change control
Changes to UMEM, module boundaries, real-time/threading rules, pitch representation, microtonal output, dependency policy, or DAW integration require an Architecture Decision Record in docs/DECISION_LOG.md before becoming the baseline.

## Project independence
- Do not fork HMS from MAI or import MAI code as a shortcut.
- Do not add sibling-project dependencies without documented review and explicit approval.
- Preserve source and license provenance for external research material.
- Never commit private recordings, personal data, credentials, API keys, or unlicensed samples.

## Verification discipline
A commit or pull request must not claim a feature is tested or verified unless supporting evidence is included or linked.
