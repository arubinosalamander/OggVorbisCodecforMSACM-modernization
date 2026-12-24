# Releasing

This repository uses annotated version tags to trigger the Windows x64 release workflow.

## Branch policy

- `master` is the canonical development branch and default branch.
- `mf-transform` is deprecated. `master` is the only active development branch; the former branch is pending deletion after references to it are no longer needed.
- `directshow-v0.1.0-20261224` is a historical DirectShow snapshot; do not use it as the release source.
- `archive/master-legacy` preserves the former `master` history.

Develop and validate changes only on `master`. Do not create new commits on `mf-transform`.

## Before a release

1. Confirm the intended commit is on `master`.
2. Confirm the MFT and DirectShow Windows x64 workflows pass.
3. Review the installation instructions and packaged licenses.
4. For DirectShow, describe manual player validation accurately. CI's COM activation test is not an end-to-end player test.
5. Do not include `test-data/OVCM.AVI` in binary release packages.

## Publish

Choose the next unused version tag. `v0.1.0-alpha.2` was published on 2026-12-23 with the MFT and DirectShow ZIPs. The next candidate for this alpha line is `v0.1.0-alpha.3`; verify the tag does not already exist immediately before publishing. Do not reuse or move either published tag.

From a clone with the latest `master` fetched:

```sh
git switch master
git pull --ff-only origin master
git tag -a v0.1.0-alpha.2 HEAD -m "v0.1.0-alpha.2"
git push origin v0.1.0-alpha.2
```

Pushing a `v*` tag starts `.github/workflows/release.yml`. The workflow builds and tests MFT/CLI and DirectShow on Windows x64, packages both products, and creates a GitHub prerelease with:

- `vorbis-mf-transform-x64.zip`
- `vorbis-directshow-x64.zip`

The release is marked as a prerelease. The DirectShow package remains an alpha preview.

## Verify the published release

Open the Actions run triggered by the tag and confirm it completed successfully. Then open the GitHub Release for the tag and verify both ZIP assets are attached. Download and inspect the packages before announcing the release.

If the workflow fails, fix the issue on `master`, rerun validation, and publish a new incremented tag. Do not move or reuse an already-published version tag.
