# Releasing

The detailed package, workflow, qualification, branch-integration, and publication design is maintained in [`docs/project/RELEASE-DESIGN.md`](docs/project/RELEASE-DESIGN.md). This file is the operator-facing release checklist. PR #6 merged the initial pipeline into `master` at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`; subsequent fixes are developed on `development`. The default-branch handoff documents and CI branch-management updates are kept synchronized from `development` to `master` through reviewed PRs. Product release promotion, tagging, and publication remain subject to the release gates below.

A version tag on `master` produces **one GitHub Release containing four independently downloadable Windows x64 product ZIP packages**: MFT/CLI, DirectShow, FFmpeg 9.1, and the OVCM Repair package. The Repair package is the fourth product deliverable; it contains separate `ovcm-repair.exe` and `mode-converter.exe` utilities rather than a codec/playback component. CI artifacts are previews only; they are not substitutes for release assets.

## Branch and source policy

- Snapshot branches are immutable historical references, not release targets or work branches. Consult `docs/project/BRANCH-REGISTER.md` for their current inventory and SHAs.
- Never tag the development branch or a component-only snapshot for a coordinated release. Create the coordinated release tag on the approved `master` commit only.
- Do not infer that historical tags still exist from old documentation. Check the live tag refs before release operations; do not rely on this document's historical tag list.
- The original ACM driver is retained in the repository but is not one of the four modernization product packages in this release set.

## Release package set

Every coordinated release must attach all four assets, built from the exact same tagged source commit:

| Asset | Contents | Product |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, MFT install/uninstall scripts, README, Japanese and English OVCM codec references, required licenses | Media Foundation Transform and CLI |
| `vorbis-directshow-x64.zip` | `vorbis_dshow.dll` (baseline), `vorbis_dshow_asc_s.dll` (ASC_S), both CLSIDs, DirectShow install/uninstall scripts, README, Japanese and English OVCM codec references, manifests, project/libogg/libvorbis licenses, original-code attribution, and Microsoft DirectShow BaseClasses MIT license | Two independently selectable DirectShow filters built from the same source tree |
| `vorbis-ffmpeg-x64.zip` | Portable `ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`, shared FFmpeg DLLs, OVCM bridge DLL, SDL2 and required MinGW runtime DLLs, usage/compatibility notes, Japanese and English OVCM codec references, exact patched FFmpeg 9.1 corresponding-source archive, OVCM patch, configure recipe/log, and FFmpeg/runtime license texts | FFmpeg 9.1 integration |
| `ovcm-repair-x64.zip` | `ovcm-repair.exe`, `mode-converter.exe`, Repair and Mode Converter instructions, Japanese and English OVCM codec references, manifest, notice, project/current codec licenses, and upstream libogg/libvorbis licenses | Standalone Repair utility plus six-direction WAVE Mode Converter |

Keep the four product ZIP packages separate. The Repair ZIP itself contains two distinct executables—Repair and Mode Converter—because they share the same standalone utility package and qualification pipeline. Do not create a separate Converter ZIP. Publish one GitHub Release so users can identify a matched set of component builds. Do not include test fixtures under `test-data/wav/` and `test-data/avi/`, generated diagnostics, or CI-only debug files in the FFmpeg release ZIP. CI test packages are not release packages. Validate the coordinated release artifacts separately.

## Release-note preparation

During routine development, keep [`docs/development/CHMEMO.md`](docs/development/CHMEMO.md) updated with user-visible changes, compatibility effects, limitations, and validation state. Do not populate or synchronize `CHANGELOG.md` during development; preserve its published version history and leave `## [Unreleased]` empty if retained. The operator has selected **v0.2.0** as the next release target; state that version explicitly in CHMEMO and release tracking.

Release-note preparation is a mandatory **pre-merge gate**:

1. Create the dedicated release GitHub Issue when release preparation begins. Use it as the authoritative checklist and hand-off for the release.
2. The next release version is already operator-selected as **v0.2.0**. Confirm the release date with the operator; do not treat the version as undecided or select a different version.
3. Review CHMEMO against the actual source changes since the last published release. Remove stale, internal-only, and unverified items from the release candidate notes; do not treat CHANGELOG as a development log.
4. Compose the v0.2.0 dated, versioned CHANGELOG entry from confirmed user-facing changes in CHMEMO. This is the first point at which the current development changes are entered into CHANGELOG. Use the established `(prerelease)` suffix when applicable.
5. Update [`.github/RELEASE_TEMPLATE.md`](.github/RELEASE_TEMPLATE.md) with the corresponding user-facing Release body. The `## 更新内容` section must accurately summarize the same changes as the versioned CHANGELOG entry and appear before `## ダウンロード`. Remove inapplicable headings and every placeholder/example prompt.
6. Review the CHANGELOG entry, Release body, Release title convention, and selected version together with the operator. Obtain explicit approval for both documents **before opening or merging the promotion PR**.
7. Ensure the candidate commit contains both reviewed documents. A successful run against an earlier SHA does not validate a later changelog/template-bearing commit.
8. If pre-merge validation fails or the candidate changes, postpone the merge. Keep CHMEMO as the working record and revise the versioned CHANGELOG and Release body only as needed to reflect the actual release candidate, then rerun applicable checks. Do not reset CHMEMO on a failed attempt.

After the tag-triggered workflow succeeds, inspect the generated Draft Release and compare its actual body against the versioned CHANGELOG entry. After the operator publishes it, verify the live Release is no longer a draft, has the intended prerelease status and all four correct assets, and that its body still matches CHANGELOG. Only then clear the completed CHMEMO entries, retaining the file and its headings as an empty template for the next development cycle.

If the tag-triggered run fails after promotion, retain CHMEMO and the candidate notes. Fix on `development`, update CHMEMO, and revise the candidate CHANGELOG/Release body when the user-facing release content changes; follow the normal reviewed PR/promotion and new-unused-tag recovery procedure. Never move or reuse the failed candidate tag.

## Mandatory pre-/post-merge backup and promotion procedure

Backup target is limited to `master`. Before and after promoting a release candidate from `development` to `master`, preserve the relevant `master` tip according to the rules below. **Backup creation is never automatic.** The operator must first review the proposed exact branch names and base SHAs and give an explicit GO for creating those backup refs. Until that GO is given, stop before branch creation; this procedure is not standing or implied authorization for an assistant, script, or workflow to create them.

1. **Pre-merge backup of `master` (conditional).**
   - Compare the current `master` tip against the latest post-merge backup recorded in [BRANCH-REGISTER.md](docs/project/BRANCH-REGISTER.md). For the next comparison only, `archive/master-20261227` is the operator-designated effective baseline despite the one-commit difference; this is not a general exception for one-commit differences.
   - Ignore pure merge-commit differences that do not change the tree. If the trees are identical (or the only difference is a history-preserving merge commit), treat them as effectively the same and **do not** create a pre-merge backup.
   - If the trees differ, after the operator's explicit GO for this specific backup, create an immutable archive branch named `archive/master-yyyymmdd`, based on the exact current `master` HEAD.
   - This preserves any urgent or direct changes that were applied to `master` since the previous post-merge snapshot.
2. **Merge `development` into `master`.**
   - Use the approved, history-preserving merge procedure. Do not force-push or reset either branch.
3. **Post-merge backup of `master` (mandatory).**
   - After the merge succeeds, obtain the operator's explicit GO for the exact ref and create an immutable backup named `<main-product>-<release-version>-yyyymmdd` from the exact post-merge `master` HEAD (e.g. `ffmpeg-v0.1.1-20261228`).
   - Update the latest pre-merge and post-merge pointers in [BRANCH-REGISTER.md](docs/project/BRANCH-REGISTER.md) after verifying the refs. If the pre-merge backup was skipped, retain the previous pre-merge pointer.
4. **Verify the resulting commit identity.**
   - Confirm the merge commit has the expected pre-merge `master` and `development` parents.
   - Confirm the post-merge backup resolves to the exact post-merge `master` SHA.
   - Confirm the resulting `master` tree equals the `development` tip that was merged. Do not require commit-SHA equality: a history-preserving merge makes `master` one merge commit ahead of that tip.
   - If a pre-merge backup was created, confirm it remains at the exact pre-merge `master` SHA and is not advanced.
   - If parent topology or tree equality is unexpected, stop and inspect the merge; do not reset or force-push.
5. **Release from the verified `master` commit.**
   - Confirm the exact `master` commit and follow the qualification, packaging, tag, and publication steps below. Do not build or publish from a backup branch or an unverified tip.

This procedure ensures that (a) a pre-merge backup of `master` is created only when `master` has diverged in content from the previous post-merge snapshot, and (b) a post-merge backup is always created, preserving both the pre-merge `master` state (when it differed) and the merged development result.

Branch creation is still subject to the repository's branch-register process: record each planned branch before creating it, present the exact planned refs and base SHAs to the operator, and wait for an explicit GO covering those specific creations. **Do not create either backup automatically or merely because a release procedure has started.** A GO for one operation does not authorize other branch operations. This documented procedure defines the required sequence; it is not by itself authorization for an assistant or automation to create branches. Record each created branch's actual starting SHA and retain the backups unchanged as archive evidence.

## Completed promotion record — 2026-12-27

PR [#19](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/19) was merged into `master` with a history-preserving merge at `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.

The pre-merge backups are:
- `archive/master-20261227` — exact pre-merge `master` tip `3ec8f731bad60f9dd7f3bee81b7a6f0d3af10688`.
- `ffmpeg-v0.1.1-20261227` — exact pre-merge `development` tip `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`.

After the merge:
- `master` points to merge commit `e1b10744e0ab13abf5f33e1e699bc6ac687882a6`.
- `development` and `ffmpeg-v0.1.1-20261227` both point to `873bf2edbdbf26af523fdcae4cb57bd3f4cc8120`.
- The `master` merge commit has the same resulting tree as the development head. Therefore the three post-promotion trees are equal, but the three refs do **not** resolve to the same commit: `master` is one merge commit ahead. This is the expected result of the history-preserving merge used here.

Do not require commit-SHA equality across these refs after a merge commit is created. Verify instead that the development backup equals the pre-merge development SHA, that the merge commit has the expected parents, and that `master`'s tree equals the development backup's tree. Keep the pre-merge master backup distinct and unchanged. This completed record supersedes stale statements elsewhere in this checklist that describe the promotion as still pending.

## Completed promotion and release record — 2026-12-28 (v0.1.2)

PR [#34](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/34) promoted the v0.1.2 candidate to `master` at `f84ae3c920b79d928769d02c43efba63f64ddb03`. The pre-merge backup was omitted under the operator's one-time exception documented in that PR. The post-merge backup `ffmpeg-v0.1.2-20261228` points to the exact post-merge `master` SHA.

Tag run [52239525428](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52239525428) passed source verification, FFmpeg FATE, all four package jobs, release assembly, and Draft Release asset publication. The v0.1.2 GitHub prerelease was published on 2026-12-28 with the three expected ZIP assets. This record supersedes earlier references that identify v0.1.1 as the latest release.

## Completed promotion and tag-run record — 2026-12-28 (v0.1.3)

PR [#37](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/pull/37) was merged into `master`. The verified post-merge `master` commit is `bb50443bdc0bae4d0efddb8e7a57dfe3893b7da5`; post-merge backup `ffmpeg-v0.1.3-20261228` points to that exact SHA. Tag-run [52284110116](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52284110116) succeeded: source verification, all three Windows x64 package jobs, FFmpeg FATE, release assembly, and the `publish-release` Draft creation/asset attachment step passed. GitHub Release [v0.1.3](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/releases/tag/v0.1.3) was published on 2026-12-28 at 11:47 UTC as a prerelease (not a draft). The live Release has the canonical title and exactly the three expected ZIP assets; its body was reconciled against the v0.1.3 CHANGELOG entry. CHMEMO was cleared after this verification.

## Release hand-off tracking with GitHub Issues

Every coordinated release must have one dedicated GitHub Issue on this repository, created on `development` when release preparation begins. This Issue is the authoritative, persistent hand-off and progress checklist for that release. Do not rely on chat history or create a separate hand-off document as the primary tracker.

The Issue must identify:
- Release version and intended tag.
- Exact candidate/source commit and relevant PR.
- Links to the applicable release procedure, CHANGELOG entry, validation workflow runs, backup refs, tag, and Draft/Published Release as they become available.
- The ordered checklist below, with completion evidence and the next outstanding step.
- Open blockers, deviations, operator decisions/GO approvals, and deferred items.

Use GitHub task-list checkboxes and update the same Issue throughout the release. When an operator reports a step complete, verify the repository or workflow evidence, then check off only that step and add its evidence link or identifier. Never mark a step complete from the report alone when the result can be independently checked. Keep unchecked items unchecked when evidence is missing or a gate failed. After each update, state the current position and name the next unchecked procedure step; do not substitute an inferred or customary task for the documented sequence.

The Issue checklist must follow the order in this document and include, as applicable:
- [ ] Confirm the operator-selected v0.2.0 target/date; review CHMEMO against the source diff.
- [ ] Versioned CHANGELOG entry and completed `.github/RELEASE_TEMPLATE.md` body reviewed and explicitly approved before the promotion PR.
- [ ] Candidate commit contains both approved documents; required PR qualification checks pass.
- [ ] Pre-merge backup decision and any explicitly approved backup operation.
- [ ] Reviewed promotion PR and merge verification.
- [ ] Post-merge backup, branch-register update, and source identity verification.
- [ ] Confirmation that the next tag is unused.
- [ ] Annotated tag creation and tag-triggered workflow validation.
- [ ] Automatic Draft Release title/body/state review and verification of all four package assets/manifests.
- [ ] CHANGELOG accuracy check and operator-controlled Publish action.
- [ ] Post-publication Release verification and CHMEMO reset.

Record explicit operator approvals next to the exact operation they authorize; an Issue checkbox or the existence of this procedure is not authorization to create refs, merge, tag, publish, or reset CHMEMO. A GO for one operation does not authorize another.

Close the release Issue only after the applicable post-release checks, including CHMEMO handling, are verified. Preserve the closed Issue as the release audit trail. Create a new Issue for each subsequent release rather than reopening or reusing a previous release's checklist. If the release is abandoned or blocked, leave the Issue open with its state, evidence, and next action recorded.

## Release gates for a future version

Before creating a new release tag or publishing a release:

1. Finish/confirm FFmpeg integration validation, including the full FATE/regression run and Windows portable-package checks. Physical speaker/backend and live network-input acceptance remain explicitly deferred from the current preview scope.
2. Confirm the existing DirectShow graph, Stop/Run, seek, and A/V timestamp CI evidence; describe known player-specific seeking limits accurately. Do not require physical capture-device acceptance or universal player coverage unless the next release scope explicitly adds them.
3. Finish MFT/CLI build, tests, COM registration checks, and package inspection.
4. Run the release ZIP validator against all four archives. Verify manifests share one full source commit/version/architecture, required files are present, test/build payloads are absent, and every bundled FFmpeg/MSYS2 runtime DLL has a corresponding license inventory and license text. Verify the FFmpeg executables dynamically link to the shipped shared DLLs, the exact corresponding source archive matches those binaries and includes the OVCM modifications, and the configure recipe/log is included. Record the current decision on external review accurately: the request for independent LGPL/dependency review was declined and closed. Do not claim an independent legal opinion or blanket compliance clearance; engineering/package checks remain technical evidence only.
5. Confirm that the release candidate is based on the already-integrated `master` commit. Do not merge additional work into `master` without explicit approval; run release-candidate checks against the exact approved source commit.
6. Confirm the next version tag is unused. Create an annotated tag on that `master` commit only.

The coordinated three-package pipeline is integrated into `master`. Historical master run [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all three package jobs, upstream FFmpeg FATE, and the three-ZIP assembly check; publication was skipped on the non-tag push. That historical FFmpeg artifact used a static-link build and is not the current FFmpeg release design. Subsequent work on `development` adopted the shared-DLL route and added the exact patched FFmpeg 9.1 corresponding-source archive, configure materials, runtime DLL inventory, and license texts (tracked in [Issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)). That historical pre-release checklist is superseded for v0.1.1 by the successful tag run [52052764127](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52052764127), which passed source verification, FFmpeg FATE, all three package jobs, and release assembly. The run's release-validator and publish jobs were skipped; GitHub currently shows the prerelease and its three uploaded ZIP assets. No independent legal opinion or blanket compliance conclusion is asserted. A partial release must fail rather than publish only whichever component happened to build successfully.

Current tag, published-release, asset, and qualification state is recorded in [PROJECT-STATUS.md](docs/project/PROJECT-STATUS.md). This checklist contains the operator procedure only; verify live GitHub state there and in the linked Release/Actions records before each operation.

## Release page body template

Every coordinated GitHub Release must use [`.github/RELEASE_TEMPLATE.md`](.github/RELEASE_TEMPLATE.md) as its body. The template is part of the publication contract, not optional prose.

**The `## 更新内容` section is mandatory and must appear before `## ダウンロード`.** For each release, replace the template prompts with a concise, user-facing summary derived from the matching version entry in `CHANGELOG.md`. Include the actual additions, fixes, security/robustness changes, and compatibility effects that apply to that release. Remove headings that do not apply; do not leave bracketed prompts, generic examples, or empty bullets in a published Release. If there are genuinely no user-facing changes, state that explicitly rather than omitting the section.

Keep the Release body and versioned CHANGELOG entry consistent, but do not copy asset names, asset lists, download links, or publication metadata into CHANGELOG. After inserting the update summary, retain the template's package descriptions, README directions, actual qualification scope, known limitations/deferred acceptance, and source/license notices. Update the template itself when product scope, qualification evidence, or known limitations change. Do not rely solely on GitHub-generated commit notes.

## Release title convention

Use this format for every coordinated GitHub Release:

`OVCM-M — vX.Y.Z — Release subtitle`

Keep the product identifier short; the Release body already gives the full project name and product context. The subtitle should be a concise, factual description of the main user-visible change in that release (normally 2–6 words), not a generic label reused every time. The exact examples and policy are maintained in [RELEASE-DESIGN.md](docs/project/RELEASE-DESIGN.md).

Store the complete approved title in [`.github/RELEASE_TITLE.txt`](.github/RELEASE_TITLE.txt). Its version must match the bare Git tag exactly. Update it during release preparation for each version, and include the title in the operator's explicit approval alongside the version, CHANGELOG entry, and Release body. The tag-triggered `product-release.yml` workflow validates and uses this file when creating the Draft Release. Do not manually create a Draft Release or infer a subtitle from commit messages. The body is supplied by [`.github/RELEASE_TEMPLATE.md`](.github/RELEASE_TEMPLATE.md).

## 正式リリース実行手順（重複検証禁止）

通常の協調リリースでは、**マージ前にRelease情報を確定し、PR検証後にタグをPushし、タグ起点のワークフローを唯一のリリース検証・ビルド実行とする**。同一ソースについて、タグ実行前に `workflow_dispatch` で全体ワークフローを事前実行してはならない。

1. 開発中は `docs/development/CHMEMO.md` を変更記録の正本として随時更新する。`CHANGELOG.md` に開発中の変更を追記・同期しない。次期リリースは指定済みの **v0.2.0** と明記する。
2. Release準備開始時に専用GitHub Issueを作成する。次期バージョンは指定済みの v0.2.0 とし、リリース日をユーザーに確認する。
3. CHMEMOと実際のソース差分を照合し、確定したユーザー向け変更から v0.2.0 のCHANGELOG項目を新規に作成する。同時に `.github/RELEASE_TEMPLATE.md` の `## 更新内容` を同じ変更内容で完成させ、プレースホルダーや該当しない見出しを残さない。
4. ユーザーがCHANGELOG、Release本文、バージョン、タイトル規則を確認・承認する。**この承認はpromotion PRの作成・マージより前に必要**。両文書を含む候補コミットで必須PRチェックを通す。失敗時はマージせず、developmentで修正してCHMEMO・CHANGELOG・Release本文を更新し、新しいSHAで再検証する。
5. 上記「Mandatory pre-/post-merge backup and promotion procedure」に従う。Merge前Backupは前回のMerge後Backupとツリー比較し、実質同一なら省略する。Merge後Backupはマージ後に必ず作成する。各バックアップ作成について操作者の個別GOを得てから作成し、レビュー済みPRを履歴保持マージする。
6. `master` のマージ結果、親コミット、マージした `development` tip とのツリー一致、PRチェック成功、Merge後Backupの参照先を確認する。次のバージョンタグが未使用であることも確認する。
7. 検証済みの `master` コミットに注釈付きタグを作成してPushする。このタグPushが唯一のリリース実行トリガーとなる。手動でDraft Releaseを作成する工程はない。
8. タグ起点の1回の実行で、ソース確認、MFT/CLI・DirectShow・FFmpegの3パッケージビルド、FFmpeg FATE、3 ZIPの完全性検証を行う。すべて成功した場合、`publish-release` job が `softprops/action-gh-release` を実行し、GitHub ReleaseのDraftを自動作成または更新する。タイトルは正規形式、タグはPushしたタグ、本文は `.github/RELEASE_TEMPLATE.md`、`prerelease: true`、`draft: true` とし、3 ZIPを添付する。完了まで待つ。ブランチPushや手動実行のCI artifactをRelease assetとして流用・手動添付しない。
9. Draftのタイトル・タグ・本文・Pre-release/Draft状態を確認し、本文がCHANGELOGと一致することを確認する。次の3 assetが各1つ存在し、各ZIPのmanifestが同一のタグ・source commit・Windows x64を示すことも確認する。
   - `vorbis-mf-transform-x64.zip`
   - `vorbis-directshow-x64.zip`
   - `vorbis-ffmpeg-x64.zip`
10. 最終的なGitHubの「Publish release」は操作者が実行する。アシスタントや自動化は、操作者の明示的な指示なしに公開しない。
11. 公開後、ReleaseがDraftではなくPublishedであること、Pre-release状態、タイトル、本文、3 asset、manifest、CHANGELOGとの整合性を再確認する。この確認後にのみCHMEMOの完了項目をリセットする。

### workflow_dispatchを使ってよい場合

`workflow_dispatch` は、テストデータ更新など明示された保守用途、またはタグ実行前に解決すべき具体的なワークフロー不具合の切り分けに限る。通常リリースの必須事前工程ではない。手動実行のartifactは最終Release assetではない。タグ実行が失敗した場合は失敗job/stepを特定して原因を修正し、成功済みの全工程を理由なく再実行しない。タグやDraftの不整合を黙ってタグ移動して解決しない。

### 失敗時

タグ実行の失敗は該当job/stepとログを調査する。修正は `development` で行い、通常のバックアップ・PR・master昇格手順を経て、新しい未使用バージョンタグで候補を作る。異なるrefに対する手動実行の成功を、タグ対象コミットの合格証明として扱わない。パッケージ内容・source commitが変わっていない場合、Draftのメタデータ修正だけを理由に全製品を再ビルドしない。

## 添付失敗時の復旧（既存Artifactを再利用）

タグ起点のビルド・検証が成功し、Draft Releaseへの添付ジョブだけがスキップまたは実行不能になった場合、3製品を再ビルドしてはならない。`.github/workflows/attach-release-artifacts.yml` を使い、成功済みタグ実行のArtifactを取得して添付だけを行う。

1. 復旧Workflowが `master` に存在する状態にする（PRで反映する）。`workflow_dispatch` はデフォルトブランチにWorkflowファイルが存在する必要がある。
2. Actionsから **Attach existing release artifacts** を選び、ブランチ `development` を指定して手動起動する。
3. `tag` に対象タグ（例: `v0.1.1`）、`source_run_id` に成功済みタグ実行ID（例: `52052764127`）を指定する。
4. Workflowが実行元runの成功・pushイベント・タグ名を確認し、タグのコミットSHAと一致すること、Draft Releaseが存在すること、3 Artifactを取得できることを検証する。
5. 3 ZIPのmanifestをタグ・source commitと照合した後、既存Draft Releaseに3 ZIPを添付する。Workflowは `draft: true` を維持し、Releaseを公開しない。
6. Draft Releaseに3 assetが揃ったことを確認した後、操作者がPublishする。

この復旧経路は同一リポジトリの成功済みWorkflow runに残るArtifactを再利用する。Artifactが期限切れ、または検証不一致の場合は停止し、再ビルドや手動添付で検証を迂回しない。
