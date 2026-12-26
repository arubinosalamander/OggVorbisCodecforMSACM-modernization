## Change type

- [ ] Feature
- [ ] Bug fix
- [ ] Refactoring / maintenance
- [ ] Build / CI
- [ ] Tests
- [ ] Documentation
- [ ] Test-data / corpus maintenance
- [ ] Release / packaging

## Summary

<!-- What changed? Keep this readable without requiring the reviewer to inspect every file. -->

## Why

<!-- What problem, limitation, or maintenance need does this address? Link the issue/design decision. -->

## Affected components

- [ ] MFT / CLI (`mf-transform/`)
- [ ] DirectShow (`directshow/`)
- [ ] FFmpeg 9.1 (`ffmpeg/`)
- [ ] Shared codec / dependencies (`src/libogg/`, `src/libvorbis/`, shared headers)
- [ ] Test data / corpus (`test-data/`)
- [ ] Documentation / repository policy
- [ ] CI / build / packaging
- [ ] Legacy reference only (`legacy/`, `src/vorbisacm/`, `src/hmc/`)

<!-- Mark every affected area. For documentation-only changes, say so explicitly. -->

## Implementation notes

<!-- Explain important design choices, alternatives rejected, and any behavior changes. -->

## Validation

| Check | Command / workflow | Result |
|---|---|---|
| Local build | | |
| Unit / integration tests | | |
| Windows x64 / MSVC / Win32 / COM validation | | |
| FFmpeg / FATE (if applicable) | | |
| Test-data integrity (if applicable) | | |
| Other manual checks | | |

- [ ] Tests passed
- [ ] Tests failed (describe below)
- [ ] Not run — documentation-only change
- [ ] Not run — explain why

<!-- Include exact commands, CI run links, and relevant output. Do not claim tests that were not run. -->

## Compatibility

- Six legacy WAVE tags (`0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, `0x6771`): [ ] unchanged [ ] changed [ ] not applicable
- Modes 1 / 2 / 3 and pseudo-CBR variants: [ ] unchanged [ ] changed [ ] not applicable
- Existing files / backward compatibility: [ ] preserved [ ] affected [ ] not applicable
- Public interfaces, COM registration, CLI options, or package contents: [ ] unchanged [ ] changed [ ] not applicable

<!-- If changed, describe migration, compatibility impact, and affected consumers. -->

## Documentation and tracking

- [ ] Component README / design docs updated
- [ ] `AGENTS.md` or repository policy updated (if workflow/rules changed)
- [ ] `docs/project/PROJECT-STATUS.md` updated when project status/evidence changed
- [ ] Related issue updated with outcome/evidence
- [ ] No documentation update needed (explain why)

## Reviewer notes

<!-- Point to the most important files/sections, known risks, and anything that needs particular attention. -->
