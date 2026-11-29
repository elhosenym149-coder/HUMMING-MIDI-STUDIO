# HMS — Test-Only JSON Schema Validator Dependency Review

**Purpose:** validate the review-only UMEM JSON Schema against Draft 2020-12 and exercise invalid-document cases in CI.  
**Status:** Approved for CI/test tooling only; not a product/runtime dependency.

## Pinned package set

All package versions are pinned in `requirements-ci-schema.txt`; wheel SHA-256 hashes are required during installation. The selected wheels cover CPython 3.12 Windows x64 and Linux x86_64.

| Package | Version | Role | License |
|---|---:|---|---|
| jsonschema | 4.26.0 | Draft 2020-12 validator | MIT |
| attrs | 26.1.0 | Required transitive dependency | MIT |
| jsonschema-specifications | 2025.9.1 | Draft vocabularies/metaschemas | MIT |
| referencing | 0.37.0 | JSON Schema reference resolution | MIT |
| rpds-py | 2026.9.1 | Persistent data structures used by referencing | MIT |
| typing-extensions | 4.16.0 | Python 3.12 compatibility dependency | PSF-2.0 |

## Compatibility and provenance checks

- Python CI baseline is 3.12 on Windows x64 and Ubuntu x86_64.
- PyPI publishes CPython 3.12 Windows x64 and manylinux x86_64 wheels for rpds-py 2026.9.1; the pinned file includes both wheel hashes.
- PyPI release artifacts for the other pinned packages are universal Python wheels; their SHA-256 values are recorded in the requirements file.
- The packages are installed only by the toolchain CI workflow for schema tests. They are not added to CMake, the native runtime, application packaging, or the end-user installation.
- No optional extras are installed; no format-checking dependencies are pulled in.
- The dependency set must be re-reviewed if versions, platforms, Python baseline, or package extras change.

## Verification tests

`tests/test_umem_json_schema.py`:
1. Checks the schema against the Draft 2020-12 metaschema.
2. Validates the canonical example document.
3. Rejects signed-int64 timestamp overflow and underflow.
4. Accepts the exact signed-int64 timestamp endpoints.
5. Rejects sample-index overflow and negative sample indices.
6. Rejects source-duration overflow.
7. Rejects unknown event properties.
8. Rejects empty source references on audio-analysis events.

The independent project-owned semantic validator remains in place; JSON Schema validation does not replace cross-record and musical-domain invariants. The current regression suite also verifies exact integer bounds rather than relying on rounded floating-point representations of the int64 endpoints. These tests are implemented but have not yet run in GitHub Actions because hosted-runner assignment fails before any workflow step.

## Sources

- [jsonschema 4.26.0 on PyPI](https://pypi.org/project/jsonschema/4.26.0/)
- [attrs 26.1.0 on PyPI](https://pypi.org/project/attrs/26.1.0/)
- [jsonschema-specifications 2025.9.1 on PyPI](https://pypi.org/project/jsonschema-specifications/2025.9.1/)
- [referencing 0.37.0 on PyPI](https://pypi.org/project/referencing/0.37.0/)
- [rpds-py 2026.9.1 on PyPI](https://pypi.org/project/rpds-py/2026.9.1/)
- [typing-extensions 4.16.0 on PyPI](https://pypi.org/project/typing-extensions/4.16.0/)
