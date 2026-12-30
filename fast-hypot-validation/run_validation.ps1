param()

$ErrorActionPreference = "Stop"
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$tempBase = $env:RUNNER_TEMP
if ([string]::IsNullOrWhiteSpace($tempBase)) { $tempBase = [IO.Path]::GetTempPath() }
$tempRoot = Join-Path $tempBase "fast-hypot-validation"
$baselineRoot = Join-Path $tempBase "fast-hypot-v012-worktree"
$outputRoot = Join-Path $tempRoot "outputs"

if (Test-Path $tempRoot) { Remove-Item -Recurse -Force $tempRoot }
New-Item -ItemType Directory -Force -Path $tempRoot, $outputRoot | Out-Null

try {
  $baselineSha = (& git -C $repoRoot rev-parse 'v0.1.2^{commit}').Trim()
  if ($LASTEXITCODE -ne 0 -or $baselineSha -ne "f84ae3c920b79d928769d02c43efba63f64ddb03") {
    throw "v0.1.2 tag does not resolve to the expected baseline commit: $baselineSha"
  }
  & git -C $repoRoot worktree add --detach $baselineRoot $baselineSha | Out-Host
  if ($LASTEXITCODE -ne 0) { throw "Could not create v0.1.2 baseline worktree" }

  $productPsy = Join-Path $repoRoot "src/libvorbis/lib/psy.c"
  $experimentPsy = Join-Path $repoRoot "experiments/src/libvorbis/lib/psy.c"
  $productOs = Join-Path $repoRoot "src/libvorbis/lib/os.h"
  $experimentOs = Join-Path $repoRoot "experiments/src/libvorbis/lib/os.h"
  if ((Get-FileHash $productPsy -Algorithm SHA256).Hash -ne (Get-FileHash $experimentPsy -Algorithm SHA256).Hash) {
    throw "Product and experiments psy.c copies have drifted; refusing to treat one candidate as both"
  }
  if ((Get-FileHash $productOs -Algorithm SHA256).Hash -ne (Get-FileHash $experimentOs -Algorithm SHA256).Hash) {
    throw "Product and experiments os.h copies have drifted; the agreed no-os.h-change assumption no longer holds"
  }
  $baselinePsy = Get-Content (Join-Path $baselineRoot "src/libvorbis/lib/psy.c") -Raw
  if ($baselinePsy -match 'FAST_HYPOT\(\(double\)') {
    throw "v0.1.2 baseline unexpectedly contains the CodeQL double casts"
  }

  $candidateRoot = Join-Path $tempRoot "candidate-source"
  New-Item -ItemType Directory -Force -Path $candidateRoot | Out-Null
  Copy-Item -Recurse -Force (Join-Path $repoRoot "src/libogg") (Join-Path $candidateRoot "libogg")
  Copy-Item -Recurse -Force (Join-Path $repoRoot "src/libvorbis") (Join-Path $candidateRoot "libvorbis")
  python (Join-Path $PSScriptRoot "apply_candidate.py") (Join-Path $candidateRoot "libvorbis/lib/psy.c")
  if ($LASTEXITCODE -ne 0) { throw "Failed to apply isolated candidate patch" }

  $fixtures = Join-Path $tempRoot "fixtures"
  python (Join-Path $PSScriptRoot "generate_fixtures.py") $fixtures
  if ($LASTEXITCODE -ne 0) { throw "Failed to generate deterministic PCM fixtures" }
  $inputs = @(
    (Join-Path $repoRoot "test-data/wav/input.wav"),
    (Join-Path $fixtures "transient.wav"),
    (Join-Path $fixtures "highlevel.wav"),
    (Join-Path $fixtures "lowlevel.wav")
  )
  $modes = @("1", "2", "3", "1p", "2p", "3p")
  $qualities = @(0, 1, 5, 8, 10)

  function Build-Variant([string]$Name, [string]$OggSource, [string]$VorbisSource) {
    $buildDir = Join-Path $tempRoot "build-$Name"
    Write-Host "=== Configure $Name ==="
    & cmake -S (Join-Path $repoRoot "mf-transform") -B $buildDir -A x64 "-DOGG_SOURCE_DIR=$OggSource" "-DVORBIS_SOURCE_DIR=$VorbisSource" | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed for $Name" }
    Write-Host "=== Build $Name with MSVC Release ==="
    & cmake --build $buildDir --config Release --target vorbis_cli --parallel 2 | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "MSVC Release build failed for $Name" }
  }

  Build-Variant "A-v012" (Join-Path $baselineRoot "src/libogg") (Join-Path $baselineRoot "src/libvorbis")
  Build-Variant "B-development" (Join-Path $repoRoot "src/libogg") (Join-Path $repoRoot "src/libvorbis")
  Build-Variant "C-candidate" (Join-Path $candidateRoot "libogg") (Join-Path $candidateRoot "libvorbis")
  $exeA = Join-Path $tempRoot "build-A-v012/Release/vorbis.exe"
  $exeB = Join-Path $tempRoot "build-B-development/Release/vorbis.exe"
  $exeC = Join-Path $tempRoot "build-C-candidate/Release/vorbis.exe"
  foreach ($exe in @($exeA, $exeB, $exeC)) {
    if (-not (Test-Path $exe)) { throw "Expected CLI executable missing: $exe" }
  }

  $variants = @(
    @{ Name = "A"; Exe = $exeA },
    @{ Name = "B"; Exe = $exeB },
    @{ Name = "C"; Exe = $exeC }
  )
  foreach ($variant in $variants) {
    $variantOut = Join-Path $outputRoot $variant.Name
    $decodedOut = Join-Path $variantOut "decoded"
    New-Item -ItemType Directory -Force -Path $variantOut, $decodedOut | Out-Null
    $variantExe = $variant.Exe
    foreach ($input in $inputs) {
      $stem = [IO.Path]::GetFileNameWithoutExtension($input)
      foreach ($mode in $modes) {
        foreach ($quality in $qualities) {
          $name = $stem + "__mode-" + $mode + "__q-" + $quality + ".wav"
          $dest = Join-Path $variantOut $name
          $decoded = Join-Path $decodedOut $name
          Write-Host "Encode $($variant.Name): $name"
          & $variantExe -e -i $input -o $dest -m $mode -q $quality
          if ($LASTEXITCODE -ne 0) { throw "Encode failed: $($variant.Name) $name" }
          Write-Host "Decode $($variant.Name): $name"
          & $variantExe -d -i $dest -o $decoded
          if ($LASTEXITCODE -ne 0) { throw "Decode failed: $($variant.Name) $name" }
        }
      }
    }
  }

  $probeBuild = Join-Path $tempRoot "probe-build"
  & cmake -S (Join-Path $PSScriptRoot "probe") -B $probeBuild -A x64 | Out-Host
  if ($LASTEXITCODE -ne 0) { throw "MSVC probe configure failed" }
  & cmake --build $probeBuild --config Release --parallel 2 | Out-Host
  if ($LASTEXITCODE -ne 0) { throw "MSVC probe build failed" }
  $probeExe = Join-Path $probeBuild "Release/couple_hypot_probe.exe"
  & $probeExe 2>&1 | Tee-Object -FilePath (Join-Path $tempRoot "couple-hypot-probe.txt")
  if ($LASTEXITCODE -ne 0) { throw "MSVC couple_hypot numerical probe failed" }

  $csv = Join-Path $tempRoot "packet-comparison.csv"
  $json = Join-Path $tempRoot "summary.json"
  python (Join-Path $PSScriptRoot "compare_packets.py") --output-root $outputRoot --csv $csv --json $json
  if ($LASTEXITCODE -ne 0) { throw "Packet/PCM comparison failed to parse one or more outputs" }

  $summary = Get-Content $json -Raw | ConvertFrom-Json
  $lines = @(
    "## FAST_HYPOT MSVC A/B/C validation",
    "",
    "- A: v0.1.2 source ($baselineSha)",
    "- B: development source ($env:GITHUB_SHA)",
    "- C: development source plus isolated couple_hypot candidate",
    "- MSVC numerical probe: passed",
    "- Encoded/decoded cases: $($summary.cases)",
    "",
    "| Pair | Packet-identical cases | Different cases |",
    "|---|---:|---:|",
    "| A vs B | $($summary.packet_pairs.A_vs_B.equal) | $($summary.packet_pairs.A_vs_B.different) |",
    "| A vs C | $($summary.packet_pairs.A_vs_C.equal) | $($summary.packet_pairs.A_vs_C.different) |",
    "| B vs C | $($summary.packet_pairs.B_vs_C.equal) | $($summary.packet_pairs.B_vs_C.different) |",
    "",
    "| Pair | PCM-identical cases | Different cases |",
    "|---|---:|---:|",
    "| A vs B | $($summary.pcm_pairs.A_vs_B.equal) | $($summary.pcm_pairs.A_vs_B.different) |",
    "| A vs C | $($summary.pcm_pairs.A_vs_C.equal) | $($summary.pcm_pairs.A_vs_C.different) |",
    "| B vs C | $($summary.pcm_pairs.B_vs_C.equal) | $($summary.pcm_pairs.B_vs_C.different) |",
    "",
    "Inspect the per-case CSV and JSON artifacts before deciding policy."
  )
  if (-not [string]::IsNullOrWhiteSpace($env:GITHUB_STEP_SUMMARY)) {
    $lines -join [Environment]::NewLine | Add-Content -Path $env:GITHUB_STEP_SUMMARY
  }
  Write-Host "A/B/C packet and PCM validation completed. Reports: $csv ; $json"
}
finally {
  if (Test-Path $baselineRoot) {
    & git -C $repoRoot worktree remove --force $baselineRoot | Out-Host
    & git -C $repoRoot worktree prune | Out-Host
  }
}
