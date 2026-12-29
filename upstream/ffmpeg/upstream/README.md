# Pinned FFmpeg upstream source

The integration targets **FFmpeg 9.1** at immutable commit
`74e4393595cf2b5857f0da925c4e0dd74ea306e5` from
`https://github.com/FFmpeg/FFmpeg.git`.

The upstream FFmpeg source tree is intentionally not vendored into this repository. It is a large third-party codebase with its own license and update lifecycle; copying it into `ffmpeg/patches/n9.1/` would mix upstream files with OVCM-owned patches and make reviews unnecessarily noisy.

## Reproducible source workflow

- The immutable upstream commit is the source of truth; do not follow the moving `n9.1` branch/tag during builds.
- Linux and Windows workflows cache a bare Git object database keyed by that exact commit.
- On a cache hit, CI creates a fresh worktree from the cached objects and checks out the pinned commit without downloading the upstream source again.
- On a cache miss, CI fetches the pinned commit once and saves the object database for later runs.
- The OVCM integration remains maintained separately under `ffmpeg/patches/n9.1/` and is applied to the fresh worktree.
- Build outputs are separate from source caching. Compiler caches can reuse unchanged translation-unit outputs, but configure, linking, tests, and package assembly still run as required.

To update FFmpeg, deliberately change the pinned commit, inspect the upstream release/tag and license changes, update the integration patches and configure checks, then run the full affected CI matrix. Do not update the pin automatically during ordinary builds.

The shared Ogg and Vorbis source dependencies remain in `src/libogg/` and `src/libvorbis/`; those are project-level shared dependencies used by multiple components, not a copy of the FFmpeg source tree.
