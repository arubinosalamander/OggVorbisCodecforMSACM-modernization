# Changelog

## [Unreleased]

### 追加
- OVCM Repair と Mode Converter のプロファイル sidecar CLI オプションを統一。入力は `--input_profile FILE` / `-ip FILE`、出力は `--output_profile DIRECTORY` / `-op DIRECTORY` とし、出力 sidecar 名を `output_profile.vorbis` に統一しました。Mode Converter と Mode 1 Repair では旧 `--profile-in` / `--profile-out`（Repair は `--profile-out FILE`）も互換用に受け付けます。\n- 独立した OVCM Repair ユーティリティを Windows x64 向けの第4パッケージ `ovcm-repair-x64.zip` としてリリースセットに追加。Mode 1 WAVE/classic AVI → Mode 2 WAVE、および Mode 3/3+ WAVE → Mode 2 WAVE をサポートし、圧縮音声を再エンコードせずに新しい出力を作成します。Mode 3 の ACM/V1 と upstream V2 の両テーブルを有効にしてビルドし、experimental converter はパッケージに含めません。パッケージ専用の Windows x64 リリース検証を追加しました。
- FFmpeg 9.1のOVCMエンコーダーで、モード省略時はMode 2+（`0x6770`）、品質・ビットレート省略時は既存88プロファイル表に基づくq=5を選択するプリセットを実装。`-q:a` / `-quality`、`-m` / `-mode`、`-tag:a`、`-b:a`の優先関係とターミナルへのプリセット表示を追加。回帰スクリプトは追加済みだが、Linux FFmpeg 9.1 CIで回帰スクリプトと既存ランタイム行列が通過しました（run 52757042374）。CodeQLも通過済み（run 52757042237）。Windowsパッケージ検証は継続中です。
- `vorbis.exe` のエンコードで `-m` / `--mode` を省略した場合、Mode 2+（WAVE tag `0x6770`）を既定値として選択するようにしました。明示的なモード指定は引き続き優先され、デコード時のモード判定は入力WAVE tagに従います。既定値と明示指定の両方を確認するCLI回帰テストを追加しました（MFT/CLI Windows x64 CIで検証済み、CTest 10/10）。
- `vorbis.exe` CLI と FFmpeg 9.1 連携で、Mode 3/3+ の完全な3ヘッダー Ogg ページ束を sidecar として書き出し・読み込みできるようにしました。読み込み時は固定プロファイル表の検索を迂回します。既定の固定表動作は変更せず、DirectShow と MFT にはこのオプションを追加していません。

### 修正と互換性
- MFT/CLI と FFmpeg 9.1 の OVCM エンコーダーで、Mode 2/2+/3/3+ も元ACMと同じインバンド BOS/Vorbis ヘッダーページを保持するよう修正しました。Mode 1/1+ の既存動作は維持し、Mode 2/2+ の WAVEFORMATEX extra に格納する重複ヘッダーページと、Mode 3/3+ のプロファイル由来セットアップも維持します。
- RC3 Vorbis の coupling 計算で、通常の有限値では従来の float 演算を維持し、ゼロ・subnormal・float overflow の場合に限って double で再計算するようにしました。通常ケースの既存エンコード出力を維持しながら、例外的な数値条件を堅牢化します。リリース前の検証結果は CHMEMO と PROJECT-STATUS を参照してください。

---

## [v0.1.3] — 2026-12-28 (prerelease)

### 修正
- DirectShow のアンインストール処理を修正し、登録済みの baseline／ASC_S フィルターを正しく登録解除するようにしました。
- DirectShow フィルター DLL の配置先として、一般ユーザーが書き換えられない `%ProgramFiles%` 配下を推奨するよう、インストール手順を明確化しました。

### セキュリティと堅牢性
- Vorbis セットアップヘッダー内の次元数 0 のコードブックを早期に拒否するようにしました。これにより、不正な maptype 1 コードブックによる無限ループと、ゼロ次元データに起因する不正な演算を防ぎます。

### 互換性と制限事項
- Windows Media Player では従来の ACM 経由、MPC-HC ではインストール済みの外部 DirectShow フィルター経由、MPC-BE x64 1.9.3 では内蔵 WAV／Wave64／RF64 フィルターを無効にした状態で、実機再生を確認しました。MPC-HC では外部 DirectShow フィルターを有効にする必要があります。これらの確認は記載した構成に限られ、すべてのプレーヤーや設定での互換性を保証するものではありません。
- 既存のシーク制限は引き続き存在します。non-plus VBR WAVE ヘッダーに対する Windows WAVE Parser の再生時間推定、および FFmpeg 9.1 の AVI VBR ランダムシークは、それぞれ別の制約です。

---

## [v0.1.2] — 2026-12-28 (prerelease)

### Fixed
- Media Foundation Transform now completes an empty end-of-stream drain by resetting its codec and timing state, allowing a subsequent stream to start without requiring a separate flush.
- DirectShow now handles decoder-reset failures during seek by clearing decoder state and returning an invalid-format error instead of allowing an exception to escape.
- FFmpeg OVCM encoding no longer lets padding-only or granule-less pages move packet timestamps backward; padding pages are excluded from the audio granule calculation.

### Security and robustness
- Hardened libvorbis bitrate-management allocation and indexing against size overflow, invalid stack state, and allocation failure; initialization now reports failure cleanly.
- Hardened Vorbis setup cleanup for invalid or partially initialized mapping, time, floor, and residue structures.
- Added bounds and allocation checks to the bundled codebook/residue vector-quantization utilities to reject empty, malformed, or oversized input safely.

### Compatibility and limitations
- The original ACM driver remains reference-only and is not replaced, registered, or included as a modernized release product.
- The six legacy OVCM WAVE tags and the three independent Windows x64 products remain the release scope.
- Existing seeking limitations remain: unchanged non-plus WAV headers can cause the Windows WAVE Parser to estimate an incorrect duration; FFmpeg 9.1 AVI VBR random seeking remains separately limited. The DirectShow decoder-reset change does not resolve upstream parser or splitter byte-position limitations.

---

## [v0.1.1] — 2026-12-27 (prerelease)

### Added
- Three independent Windows x64 preview packages:
  - Media Foundation Transform and command-line encoder/decoder.
  - DirectShow baseline and ASC_S decoder filters, independently selectable.
  - FFmpeg 9.1 integration with OVCM encode/decode support.
- Six legacy OVCM WAVE tags are represented: `0x674f`, `0x6750`, `0x6751`, `0x676f`, `0x6770`, and `0x6771`.
- Package-specific installation/use documentation, manifests, notices, and applicable license/attribution files.

### Compatibility and limitations
- The original `vorbis.acm` driver is preserved as historical reference material. These packages do not replace or register a new ACM driver.
- DirectShow graph tests cover the six AVI tags and duration-normalized WAV Parser inputs. They do not establish correct time-based seeking for unchanged non-plus VBR WAVE headers whose nominal average byte rate causes the Windows WAVE Parser to estimate a shorter duration.
- FFmpeg 9.1 AVI VBR random seeking has a separate demuxer limitation; full AVI decode and header validation are tested. Do not assume that the FFmpeg seek limitation applies to DirectShow.
- This is a preview release. Review the component READMEs and known limitations before deployment.
