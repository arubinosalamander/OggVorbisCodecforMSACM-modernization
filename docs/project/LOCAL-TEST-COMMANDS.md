# ローカルテスト用コマンド一覧

この文書は、リポジトリをローカルにチェックアウトした開発者が、各コンポーネントのビルド・自動テスト・手動動作確認を行うためのコマンド集です。特に記載がない限り、コマンドはリポジトリのルートで実行します。

## 1. 前提環境

- Windows x64: Visual Studio 2022 C++ workload、Windows 10/11 SDK、CMake 3.20 以降、Git。
- DirectShow: 上記に加え、後述の Microsoft DirectShow BaseClasses ソース。
- FFmpeg bridge の Linux テスト: CMake、C/C++ compiler、make/ninja、Python 3。
- FFmpeg Windows portable package: MSYS2 UCRT64、Git、CMake、Ninja、MinGW-w64 UCRT64 GCC、make、Python、SDL2。
- RC3 系の libogg/libvorbis ソースは、このリポジトリの `src/libogg` と `src/libvorbis` を使用します。

## 2. Media Foundation Transform / CLI (Windows x64)

### configure・build・CTest

PowerShell で実行:

```powershell
cmake -S mf-transform -B build-mf -A x64 "-DOGG_SOURCE_DIR=$pwd/src/libogg" "-DVORBIS_SOURCE_DIR=$pwd/src/libvorbis"
cmake --build build-mf --config Release
ctest --test-dir build-mf -C Release --output-on-failure
```

主なテスト:
- `codec_roundtrip`: RC3 codec encode/decode round-trip。
- `ffmpeg_bridge_roundtrip`: FFmpeg bridge の codec/seek round-trip。
- `mft_host`: MFT の COM activation、型ネゴシエーション、入力・出力・drain。
- `vorbis_cli_help`: CLI の help 起動。

個別テスト:

```powershell
ctest --test-dir build-mf -C Release -R "codec_roundtrip|ffmpeg_bridge_roundtrip|mft_host|vorbis_cli_help" --output-on-failure
```

### CLI encode/decode smoke test

`input.wav` は signed 16-bit PCM、mono/stereo、11,025 / 22,050 / 44,100 / 48,000 Hz のいずれかを用意します。

```powershell
.\build-mf\Release\vorbis.exe --help
.\build-mf\Release\vorbis.exe -e -i input.wav -o encoded-mode1.wav -m 1 -q 5
.\build-mf\Release\vorbis.exe -d -i encoded-mode1.wav -o decoded-mode1.wav
.\build-mf\Release\vorbis.exe -e -i input.wav -o encoded-mode1plus.wav -m 1p -q 5
.\build-mf\Release\vorbis.exe -d -i encoded-mode1plus.wav -o decoded-mode1plus.wav
```

全6モードを試す場合:

```powershell
$exe = (Resolve-Path .\build-mf\Release\vorbis.exe).Path
$modes = @('1','2','3','1p','2p','3p')
foreach ($mode in $modes) {
  & $exe -e -i input.wav -o "encoded-$mode.wav" -m $mode -q 5
  if ($LASTEXITCODE -ne 0) { throw "Encode failed: mode $mode" }
  & $exe -d -i "encoded-$mode.wav" -o "decoded-$mode.wav"
  if ($LASTEXITCODE -ne 0) { throw "Decode failed: mode $mode" }
  if (!(Test-Path "decoded-$mode.wav") -or (Get-Item "decoded-$mode.wav").Length -eq 0) { throw "Empty output: mode $mode" }
}
```

### MFT COM 登録 smoke test (任意)

管理者権限の 64-bit PowerShell で実行します。登録・解除はシステムの COM 登録情報を変更します。

```powershell
$dll = (Resolve-Path .\build-mf\Release\vorbis_mf.dll).Path
& "$env:WINDIR\System32\regsvr32.exe" /s $dll
if ($LASTEXITCODE -ne 0) { throw "MFT registration failed" }
& "$env:WINDIR\System32\regsvr32.exe" /s /u $dll
if ($LASTEXITCODE -ne 0) { throw "MFT unregistration failed" }
```

## 3. DirectShow decoder (Windows x64)

DirectShow BaseClasses を取得します。以下は CI と同じ固定 commit を使う例です。

```powershell
git clone --filter=blob:none --no-checkout https://github.com/microsoft/Windows-classic-samples.git external/Windows-classic-samples
git -C external/Windows-classic-samples config core.longpaths true
git -C external/Windows-classic-samples sparse-checkout init --cone
git -C external/Windows-classic-samples sparse-checkout set Samples/Win7Samples/multimedia/directshow/baseclasses
git -C external/Windows-classic-samples checkout 434f6002bdf9cf9829406c3ff2b33387982d6168
$base = "$pwd/external/Windows-classic-samples/Samples/Win7Samples/multimedia/directshow/baseclasses"
cmake -S directshow -B build-dshow -A x64 "-DOGG_SOURCE_DIR=$pwd/src/libogg" "-DVORBIS_SOURCE_DIR=$pwd/src/libvorbis" "-DDIRECTSHOW_BASECLASSES_SOURCE_DIR=$base"
cmake --build build-dshow --config Release
python directshow/tests/prepare_wav_seek_fixtures.py --input-dir test-data/wav --reference test-data/wav/input.wav --output-dir build-dshow/wav-seek-normalized
```

### CTest

```powershell
ctest --test-dir build-dshow -C Release --output-on-failure
```

DirectShow の AVI graph / A/V sync test は、共通 corpus のうち BOS/header を含む5ファイルを使用します。`ovcm-674f.avi` は Ogg page sequence 2 から始まり Mode 1 の in-band BOS/header を欠くため、旧 ACM の仕様に従って decoder が拒否し、graph test 対象外です。WAVE Parser seek test は `prepare_wav_seek_fixtures.py` が `test-data/wav/` から作成した一時コピーを使います。非plus VBR WAVの `nAvgBytesPerSec` が公称値のまま実データ平均と大きく異なり、WAVE Parserのduration/seek byte offsetが誤る問題を分離するためです。canonical corpus自体は変更しません。

```powershell
ctest --test-dir build-dshow -C Release --verbose --output-on-failure -R "directshow_graph_seek_(6750|6751|676f|6770|6771)"
ctest --test-dir build-dshow -C Release --verbose --output-on-failure -R "directshow_graph_seek_wav_(674f|6750|6751|676f|6770|6771)"
ctest --test-dir build-dshow -C Release --verbose --output-on-failure -R "directshow_graph_av_sync_(6750|6751|676f|6770|6771)"
```

共通入力 WAV は `test-data/wav/input.wav` です。MFT/CLI と FFmpeg はこれを encode source として使い、`test-data/wav/ovcm-674f.wav` など6つの圧縮WAVE fixtureを decoder input として使います。AVI fixture は6タグ分を保持しますが、674f は欠落ヘッダーの拒否確認に使い、残る5ファイルを AVI demux / seek / playback regression に使います。デコード出力は component test 内で検査し、PCM形式・長さ・非無音を確認する共通補助スクリプトは `python test-data/tools/validate_pcm_output.py decoded.wav` です。source corpus validator は corpus 更新時だけ実行します。

COM 登録が必要な graph test は、管理者権限の 64-bit PowerShell で実行します。登録解除も必ず行ってください。

```powershell
$dll = (Resolve-Path .\build-dshow\Release\vorbis_dshow.dll).Path
& "$env:WINDIR\System32\regsvr32.exe" /s $dll
if ($LASTEXITCODE -ne 0) { throw "DirectShow registration failed" }
ctest --test-dir build-dshow -C Release --output-on-failure
$testExit = $LASTEXITCODE
& "$env:WINDIR\System32\regsvr32.exe" /s /u $dll
if ($LASTEXITCODE -ne 0) { throw "DirectShow unregistration failed" }
if ($testExit -ne 0) { throw "DirectShow CTest failed: $testExit" }
```

## 4. FFmpeg bridge (Linux / Windows)

### Bridge 単体 CMake test (Linux)

```bash
cmake -S ffmpeg/bridge -B bridge-build \
  -DOGG_SOURCE_DIR="$PWD/src/libogg" \
  -DVORBIS_SOURCE_DIR="$PWD/src/libvorbis" \
  -DBUILD_TESTING=ON
cmake --build bridge-build --parallel
ctest --test-dir bridge-build --output-on-failure
```

Windows UCRT64/MSYS2 でも同様に実行できます。CI と同じ Ninja 構成:

```bash
cmake -S ffmpeg/bridge -B bridge-build -G Ninja \
  -DOGG_SOURCE_DIR="$(cygpath -m "$PWD/src/libogg")" \
  -DVORBIS_SOURCE_DIR="$(cygpath -m "$PWD/src/libvorbis")" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DCMAKE_SHARED_LINKER_FLAGS="-static-libgcc -static-libstdc++"
cmake --build bridge-build --parallel 2
ctest --test-dir bridge-build --output-on-failure
```

### FFmpeg integration patch の適用確認

FFmpeg 9.1 の固定 upstream commit を取得して patch を適用します。ネットワーク接続が必要です。

```bash
git init ffmpeg-src
git -C ffmpeg-src remote add origin https://github.com/FFmpeg/FFmpeg.git
git -C ffmpeg-src fetch --depth 1 origin 74e4393595cf2b5857f0da925c4e0dd74ea306e5
git -C ffmpeg-src checkout --detach FETCH_HEAD
test "$(git -C ffmpeg-src rev-parse HEAD)" = "74e4393595cf2b5857f0da925c4e0dd74ea306e5"
python3 ffmpeg/patches/n9.1/apply.py ffmpeg-src
```

patch の適用だけで、FFmpeg のビルド・FATE 実行まで完了したことにはなりません。FFmpeg の regression matrix は Linux runtime / Windows portable-package workflows、DirectShow graph matrix は `.github/workflows/directshow-targeted.yml` を基準にしてください。DirectShow は committed `test-data/` を直接使い、FFmpeg package artifact から fixture を生成しません。

## 5. FFmpeg portable package の動作確認 (Windows)

CI が生成する portable package の展開先で実行します。DLL を exe と同じディレクトリに置いたままテストしてください。

```powershell
.\ffmpeg.exe -hide_banner -codecs | findstr /i ovcm
.\ffprobe.exe -hide_banner -formats
foreach ($tag in @('674f','6750','6751','676f','6770','6771')) {
  .\ffmpeg.exe -v error -i "..\test-data\avi\ovcm-$tag.avi" -map 0:a:0 -c:a pcm_s16le "decoded-$tag.wav"
  if ($LASTEXITCODE -ne 0) { throw "Canonical AVI decode failed: $tag" }
}
```

手元に PCM WAVE (`input.wav`) がある場合、6タグの encode/decode を実行:

```powershell
$ffmpeg = (Resolve-Path .\ffmpeg.exe).Path
$tags = @('674f','6750','6751','676f','6770','6771')
foreach ($tag in $tags) {
  & $ffmpeg -y -v error -i input.wav -c:a ovcm -tag:a "0x$tag" -b:a 450000 "encoded-$tag.wav"
  if ($LASTEXITCODE -ne 0) { throw "OVCM encode failed: $tag" }
  python ..\..\ffmpeg\tests\check_wave_header.py "encoded-$tag.wav" "0x$tag"
  if ($LASTEXITCODE -ne 0) { throw "WAVE header check failed: $tag" }
  & $ffmpeg -y -v error -i "encoded-$tag.wav" -c:a pcm_s16le "decoded-$tag.wav"
  if ($LASTEXITCODE -ne 0) { throw "OVCM decode failed: $tag" }
}
```

FFplay の実音声出力 (SDL2 が使用可能な Windows audio backend を選択):

```powershell
.\ffplay.exe -i ..\test-data\avi\ovcm-676f.avi
$env:SDL_AUDIODRIVER = 'wasapi'
.\ffplay.exe -i ..\test-data\avi\ovcm-676f.avi
$env:SDL_AUDIODRIVER = 'directsound'
.\ffplay.exe -i ..\test-data\avi\ovcm-676f.avi
Remove-Item Env:SDL_AUDIODRIVER -ErrorAction SilentlyContinue
```

DirectShow capture デバイスの列挙と入力確認:

```powershell
.\ffmpeg.exe -list_devices true -f dshow -i dummy
.\ffplay.exe -f dshow -i audio="Microphone (device name)" -vn
```

ネットワーク配信のテストは、実際にアクセス可能な URL に置き換えてください:

```powershell
.\ffplay.exe https://your-host.example/live.avi
.\ffplay.exe -rtsp_transport tcp rtsp://your-camera.example/live
.\ffplay.exe -fflags nobuffer -flags low_delay -framedrop -rtsp_transport tcp rtsp://your-camera.example/live
```

## 6. OVCM Repair + Mode Converter (Windows / Linux)

Repair and Mode Converter are separate executables in one CMake build. Enabling both profile providers also enables the Mode Converter target and its integration tests; there is no separate Converter build switch.

### Configure, build, and test

```powershell
cmake -S OVCM-repair -B build-repair -A x64 -DOVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON -DOVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON
cmake --build build-repair --config Release
ctest --test-dir build-repair -C Release --output-on-failure
```

On Linux, omit `-A x64` and the `-C Release` arguments:

```bash
cmake -S OVCM-repair -B build-repair \
  -DOVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=ON \
  -DOVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=ON
cmake --build build-repair --parallel
ctest --test-dir build-repair --output-on-failure
```

### Repair profile options

Canonical profile options are `--input_profile FILE` / `-ip FILE` and `--output_profile DIRECTORY` / `-op DIRECTORY`. Profile output is named `output_profile.vorbis` inside an existing directory; create the directory before running an export, for example `New-Item -ItemType Directory -Force .\\profiles`.

```powershell
# Mode 1 WAVE → Mode 2 WAVE, with optional profile export
.\build-repair\Release\ovcm-repair.exe -m mode1 -i input-mode1.wav -o repaired-mode2.wav -op .\profiles

# Mode 3 profile discovery only (no Mode 2 WAVE); defaults beside input
.\build-repair\Release\ovcm-repair.exe -m mode3 -i input-mode3.wav

# Mode 3 profile discovery and Mode 2 WAVE output
.\build-repair\Release\ovcm-repair.exe -m mode3 -i input-mode3.wav -o repaired-mode2.wav -op .\profiles

# Mode 3 input with an externally supplied exact profile bundle
.\build-repair\Release\ovcm-repair.exe -m mode3 -i input-mode3.wav -o repaired-mode2.wav -ip .\profiles\output_profile.vorbis
```

Mode 1 Repair also retains legacy `--profile-out FILE` as a compatibility alias with explicit-file semantics. New commands should use `--output_profile DIRECTORY` or `-op DIRECTORY`.

### Mode Converter

Mode Converter supports all six directed WAVE conversions. For Mode 3 output, the profile output directory is required and must already exist. For Mode 3 input, supply the exact sidecar file.

```powershell
$converter = ".\build-repair\Release\mode-converter.exe"
& $converter -m mode1 -i mode2.wav -o mode1.wav
& $converter -m mode3 -i mode2.wav -o mode3.wav -op .\profiles
& $converter -m mode1-to-mode2 -i mode1.wav -o mode2.wav
& $converter -m mode1-to-mode3 -i mode1.wav -o mode3-from-mode1.wav -op .\profiles
& $converter -m mode3-to-mode1 -i mode3.wav -o mode1-from-mode3.wav -ip .\profiles\output_profile.vorbis
& $converter -m mode3-to-mode2 -i mode3.wav -o mode2-from-mode3.wav -ip .\profiles\output_profile.vorbis
```

Mode Converter retains `--profile-in FILE` and `--profile-out FILE` as compatibility aliases; their old explicit-file semantics remain. New commands should use the canonical options above. All outputs are no-clobber; choose unused output paths.

## 7. ローカル実行時の注意

- `build-mf`、`build-dshow`、`bridge-build` は例示の build directory です。既存 build と混在させないでください。
- CTest の成功は、実機のスピーカー出力、WASAPI / DirectSound の実デバイス動作、HTTP(S) / RTSP の実ネットワーク入力、DirectShow capture デバイスの互換性を保証しません。
- DirectShow の6タグ graph/A/V テストは `test-data/avi/` のうち BOS/header を含む5つの canonical fixture を使います。674f AVI は欠落ヘッダーのため decoder が拒否する負例です。WAVE Parser seek matrix は build directory に作る duration-normalized temporary WAV copies を使います。両方の実行結果を混同しないでください。
- MFT / DirectShow の COM 登録は管理者権限とシステム変更を伴います。テスト後は必ず登録解除してください。
- テスト入力・出力ファイルは作業用ディレクトリに置き、元 fixture や canonical test artifact を上書きしないでください。
- FFmpeg Windows product package は通常の upstream configure feature set を基礎にする一方、Linux runtime workflow は最小構成の regression build です。両者の configure profile を同一視しないでください。
- 実機 acceptance の記録項目と PASS / FAIL / NOT TESTED の判定は [Windows live playback test guide](../../ffmpeg/WINDOWS-LIVE-PLAYBACK-TEST.md) を参照してください。
