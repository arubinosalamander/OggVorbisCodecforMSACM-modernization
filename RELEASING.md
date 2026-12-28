# Releasing

The detailed package, workflow, qualification, branch-integration, and publication design is maintained in [`docs/project/RELEASE-DESIGN.md`](docs/project/RELEASE-DESIGN.md). This file is the operator-facing release checklist. PR #6 merged the initial pipeline into `master` at `0b477e03ceb5d6e000172b4ded9e1c564f374a99`; subsequent fixes are developed on `development`. The default-branch handoff documents and CI branch-management updates are kept synchronized from `development` to `master` through reviewed PRs. Product release promotion, tagging, and publication remain subject to the release gates below.

A version tag on `master` produces **one GitHub Release containing three independently installable/downloadable Windows x64 ZIP packages**. The release is the coordinated distribution point for the MFT/CLI, DirectShow, and FFmpeg products. CI artifacts are previews only; they are not substitutes for release assets.

## Branch and source policy

- Snapshot branches are immutable historical references, not release targets or work branches. Consult `docs/project/BRANCH-REGISTER.md` for their current inventory and SHAs.
- Never tag the development branch or a component-only snapshot for a coordinated release. Create the coordinated release tag on the approved `master` commit only.
- Do not infer that historical tags still exist from old documentation. Check the live tag refs before release operations; the 2026-12-28 audit confirms `v0.1.1` and `v0.1.2`.
- The original ACM driver is retained in the repository but is not one of the three modernization packages in this release set.

## Release package set

Every coordinated release must attach all three assets, built from the exact same tagged source commit:

| Asset | Contents | Product |
|---|---|---|
| `vorbis-mf-transform-x64.zip` | `vorbis_mf.dll`, `vorbis.exe`, `interop_wav.exe`, MFT install/uninstall scripts, README, required licenses | Media Foundation Transform and CLI |
| `vorbis-directshow-x64.zip` | `vorbis_dshow.dll` (baseline), `vorbis_dshow_asc_s.dll` (ASC_S), both CLSIDs, DirectShow install/uninstall scripts, README, manifests, project/libogg/libvorbis licenses, original-code attribution, and Microsoft DirectShow BaseClasses MIT license | Two independently selectable DirectShow filters built from the same source tree |
| `vorbis-ffmpeg-x64.zip` | Portable `ffmpeg.exe`, `ffplay.exe`, `ffprobe.exe`, shared FFmpeg DLLs, OVCM bridge DLL, SDL2 and required MinGW runtime DLLs, usage/compatibility notes, exact patched FFmpeg 9.1 corresponding-source archive, OVCM patch, configure recipe/log, and FFmpeg/runtime license texts | FFmpeg 9.1 integration |

Keep the packages separate. They have different host dependencies, installation procedures, and compatibility boundaries; a single combined installer would obscure those differences. Publish one GitHub Release so users can identify a matched set of component builds. Do not include test fixtures under `test-data/wav/` and `test-data/avi/`, generated diagnostics, or CI-only debug files in the FFmpeg release ZIP. CI test packages are not release packages. Validate the coordinated release artifacts separately.

## Release-note preparation

During routine development, keep [`docs/development/CHMEMO.md`](docs/development/CHMEMO.md) updated with user-visible changes, compatibility effects, and known limitations. Keep the next-release summary under `## Unreleased` in `CHANGELOG.md`; do not assign a version or date yet.

When preparing a release and before candidate validation or opening the promotion PR:

1. Review CHMEMO and the Unreleased section; remove stale or non-user-facing notes.
2. Decide the release version and date, then convert the Unreleased section into the versioned entry. Use the established `(prerelease)` suffix when applicable.
3. Ensure the commit being validated contains this reviewed CHANGELOG entry. A successful run against an earlier SHA does not validate a later changelog-bearing commit.
4. If pre-merge validation fails, postpone the merge. Update CHMEMO and the versioned entry to reflect the actual candidate, then rerun applicable checks against the new commit. Keep CHMEMO; do not reset it on a failed attempt.

After successful tag-run validation and operator publication, verify that the versioned CHANGELOG entry accurately describes the changes delivered. Do not copy Release asset names, asset lists, download links, or publication metadata into CHANGELOG; maintain those on the GitHub Release page. Only after this check, clear completed CHMEMO entries for the next development cycle.

If the tag-triggered run fails after promotion, retain CHMEMO and the candidate notes. Fix on `development`, update both documents, and follow the normal reviewed PR/promotion and new-unused-tag recovery procedure. Never move or reuse the failed candidate tag.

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

Tag run [52239525428](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52239525428) passed source verification, FFmpeg FATE, all three package jobs, release assembly, and Draft Release asset publication. The v0.1.2 GitHub prerelease was published on 2026-12-28 with the three expected ZIP assets. This record supersedes earlier references that identify v0.1.1 as the latest release.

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
- [ ] Release-note preparation and candidate commit confirmation.
- [ ] Required qualification and package validation gates.
- [ ] Pre-merge backup decision and any explicitly approved backup operation.
- [ ] Reviewed promotion PR and merge verification.
- [ ] Post-merge backup, branch-register update, and source identity verification.
- [ ] Draft Release title/body review and unused-tag confirmation.
- [ ] Annotated tag creation and tag-triggered workflow validation.
- [ ] Verification of all three package assets and matching manifests.
- [ ] CHANGELOG accuracy check and operator-controlled publication.
- [ ] Post-release CHMEMO review/reset and final state verification.

Record explicit operator approvals next to the exact operation they authorize; an Issue checkbox or the existence of this procedure is not authorization to create refs, merge, tag, publish, or reset CHMEMO. A GO for one operation does not authorize another.

Close the release Issue only after the applicable post-release checks, including CHMEMO handling, are verified. Preserve the closed Issue as the release audit trail. Create a new Issue for each subsequent release rather than reopening or reusing a previous release's checklist. If the release is abandoned or blocked, leave the Issue open with its state, evidence, and next action recorded.

## Release gates for a future version

Before creating a new release tag or publishing a release:

1. Finish/confirm FFmpeg integration validation, including the full FATE/regression run and Windows portable-package checks. Physical speaker/backend and live network-input acceptance remain explicitly deferred from the current preview scope.
2. Confirm the existing DirectShow graph, Stop/Run, seek, and A/V timestamp CI evidence; describe known player-specific seeking limits accurately. Do not require physical capture-device acceptance or universal player coverage unless the next release scope explicitly adds them.
3. Finish MFT/CLI build, tests, COM registration checks, and package inspection.
4. Run the release ZIP validator against all three archives. Verify manifests share one full source commit/version/architecture, required files are present, test/build payloads are absent, and every bundled FFmpeg/MSYS2 runtime DLL has a corresponding license inventory and license text. Verify the FFmpeg executables dynamically link to the shipped shared DLLs, the exact corresponding source archive matches those binaries and includes the OVCM modifications, and the configure recipe/log is included. Record the current decision on external review accurately: the request for independent LGPL/dependency review was declined and closed. Do not claim an independent legal opinion or blanket compliance clearance; engineering/package checks remain technical evidence only.
5. Confirm that the release candidate is based on the already-integrated `master` commit. Do not merge additional work into `master` without explicit approval; run release-candidate checks against the exact approved source commit.
6. Confirm the next version tag is unused. Create an annotated tag on that `master` commit only.

The coordinated three-package pipeline is integrated into `master`. Historical master run [51727479305](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/51727479305) passed all three package jobs, upstream FFmpeg FATE, and the three-ZIP assembly check; publication was skipped on the non-tag push. That historical FFmpeg artifact used a static-link build and is not the current FFmpeg release design. Subsequent work on `development` adopted the shared-DLL route and added the exact patched FFmpeg 9.1 corresponding-source archive, configure materials, runtime DLL inventory, and license texts (tracked in [Issue #10](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/issues/10)). That historical pre-release checklist is superseded for v0.1.1 by the successful tag run [52052764127](https://github.com/arubinosalamander/OggVorbisCodecforMSACM-modernization/actions/runs/52052764127), which passed source verification, FFmpeg FATE, all three package jobs, and release assembly. The run's release-validator and publish jobs were skipped; GitHub currently shows the prerelease and its three uploaded ZIP assets. No independent legal opinion or blanket compliance conclusion is asserted. A partial release must fail rather than publish only whichever component happened to build successfully.

Current tag, published-release, asset, and qualification state is recorded in [PROJECT-STATUS.md](docs/project/PROJECT-STATUS.md). This checklist contains the operator procedure only; verify live GitHub state there and in the linked Release/Actions records before each operation.

## Release page body template

Every coordinated GitHub Release must use [`.github/RELEASE_TEMPLATE.md`](.github/RELEASE_TEMPLATE.md) as its body. The template is part of the publication contract, not optional prose.

**The `## 更新内容` section is mandatory and must appear before `## ダウンロード`.** For each release, replace the template prompts with a concise, user-facing summary derived from the matching version entry in `CHANGELOG.md`. Include the actual additions, fixes, security/robustness changes, and compatibility effects that apply to that release. Remove headings that do not apply; do not leave bracketed prompts, generic examples, or empty bullets in a published Release. If there are genuinely no user-facing changes, state that explicitly rather than omitting the section.

Keep the Release body and versioned CHANGELOG entry consistent, but do not copy asset names, asset lists, download links, or publication metadata into CHANGELOG. After inserting the update summary, retain the template's package descriptions, README directions, actual qualification scope, known limitations/deferred acceptance, and source/license notices. Update the template itself when product scope, qualification evidence, or known limitations change. Do not rely solely on GitHub-generated commit notes.

## Release title convention

Use the following title format for every coordinated GitHub Release:

`OggVorbisCodecforMSACM-Modernization — vX.Y.Z`

The latest published release is `OggVorbisCodecforMSACM-Modernization — v0.1.2`. For the next release, substitute the approved version in both the title and bare Git tag; the title includes the project name, an em dash separator, and the same version. Keep the release title distinct from the release-notes body, which must follow [the release-page body template](.github/RELEASE_TEMPLATE.md).

## 正式リリース実行手順（重複検証禁止）

通常の協調リリースでは、**PR検証後にタグを作成し、タグ起点のワークフローを唯一のリリース検証・ビルド実行とする**。同一ソースについて、タグ実行前に `workflow_dispatch` で全体ワークフローを事前実行してはならない。PRで必要な変更検証が完了しているのに手動全体実行を追加すると、Windows 3製品ビルドとFFmpeg FATEを重複実行するだけで、タグ実行の代替にもならない。

1. 開発中は `docs/development/CHMEMO.md` にユーザー向け変更を随時記録し、`CHANGELOG.md` は `## Unreleased` で管理する。Release準備時にバージョンと日付を決定し、候補検証前にバージョン付き項目へ切り替える。その変更を含むコミットで必須PRチェックを通す。失敗時はマージせず、developmentで修正してCHMEMOとCHANGELOGを更新し、新しいSHAで再検証する。通常のリリース準備を理由に、同じ全体ワークフローを手動起動しない。
2. 上記「Mandatory pre-/post-merge backup and promotion procedure」に従う。Merge前Backupは前回のMerge後Backupとツリー比較し、実質同一なら省略する。Merge後Backupはマージ後に必ず作成する。各バックアップ作成について操作者の個別GOを得てから作成し、レビュー済みのPRを履歴保持マージする。
3. `master` のマージ結果、親コミット、マージした `development` tip とのツリー一致、およびPRチェック成功を確認する。Merge後Backupがマージ後の `master` を指していることも確認する。次のバージョンタグが未使用であることも確認する。
4. Draft Releaseのタイトルを `OggVorbisCodecforMSACM-Modernization — vX.Y.Z`、タグを `vX.Y.Z` とする。本文には `.github/RELEASE_TEMPLATE.md` を使い、`## 更新内容` を必ず `## ダウンロード` より前に置く。対象バージョンの `CHANGELOG.md` から実際のユーザー向け変更を記入し、未記入の例示・プレースホルダーを残さない。ワークフローのRelease名設定もこの正規タイトルと一致させる。
5. 検証済みの `master` コミットに注釈付きタグを作成してpushする。このタグpushが唯一のリリース実行トリガーとなる。
6. タグ起点の1回の実行で、ソース確認、MFT/CLI・DirectShow・FFmpegの3パッケージビルド、FFmpeg FATE、3 ZIPの完全性検証、Draft Releaseへの3 ZIP添付を行う。完了まで待つ。ブランチpushや手動実行のCI artifactをRelease assetとして流用・手動添付しない。
7. 実行成功後、タグが承認済みmasterコミットを指すこと、FATE・全パッケージ・assembly・asset添付が成功したこと、Draftのタイトル・本文・prerelease状態、および次の3 assetが各1つ存在することを確認する。
   - `vorbis-mf-transform-x64.zip`
   - `vorbis-directshow-x64.zip`
   - `vorbis-ffmpeg-x64.zip`
   各ZIPのmanifestが同一のタグ・source commit・Windows x64を示すことも確認する。
8. `CHANGELOG.md` のバージョン付き項目が実際に提供したユーザー向け変更を正確に表していることを確認する。Release asset名・一覧・ダウンロードリンク・公開メタデータはCHANGELOGに転記せず、GitHub Releaseページで管理する。
9. 最終的なGitHubの「Publish release」は操作者が実行する。アシスタントや自動化は、操作者の明示的な指示なしに公開しない。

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
