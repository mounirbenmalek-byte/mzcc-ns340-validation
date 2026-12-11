# GitHub Actions run #35 — successful NS-3.40 build and HELLO/ZCDI smoke test

Date: 2026-12-11
Run: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48765372083
Commit: `f8e105d958e9d526b1cf7f4d30e45d7119a7dcfd`
Job: `codec-and-hello-smoke`
Conclusion: **success**

## Completed steps

All workflow steps completed successfully:
1. Checkout curated snapshot.
2. Install build prerequisites.
3. Run standalone ZCDI codec tests.
4. Validate patcher and staging script syntax.
5. Fetch ns-3.40.
6. Apply HELLO/ZCDI patch and stage MZCC.
7. Configure and compile ns-3.40 plus MZCC.
8. Verify native OLSR HELLO/ZCDI serialization.
9. Upload bounded validation evidence.

The Ninja build reached 1009 build steps; MZCC application objects and the executable linked successfully. The smoke test output was:

```
PASS native HELLO/ZCDI serialization, payload bytes 17
```

The build emitted three non-fatal unused-variable warnings in `mzcc-cache-app.cc` (`holderId`, and two `now` variables). These warnings did not fail the build.

## Uploaded CI artifact

- Name: `public-ns340-smoke-evidence`
- Artifact ID: `16512937459`
- Size: 14,130 bytes
- SHA-256: `2744b5e4029bc75c32341c46faa92c99972e2fd9c9c9046c1e1c5decc26f159a`
- [Download artifact from run #35](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48765372083/artifacts/16512937459)

## What this proves

The curated public repository snapshot at commit `f8e105d` configures and compiles against ns-3.40 in GitHub Actions, and its native OLSR HELLO/ZCDI serialization smoke test passes.

## What this does not prove

- Exact source/build/executable/run provenance for historical U15-R6.
- End-to-end cooperative content delivery under forced failures.
- Coordinator-free runtime behavior for every MZCC policy. Source audit shows legacy Zone Coordinator election paths remain available for some policy settings.
- Reproducibility of the historical 20-run U15-R6 campaign from this exact public commit.

No new performance simulation or historical data modification occurred in this workflow. The successful run is a bounded compile and serialization validation, not the full reliability acceptance campaign.
