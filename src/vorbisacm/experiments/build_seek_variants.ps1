param(
    [string]$PlatformToolset = "v140",
    [string]$WindowsTargetPlatformVersion = "8.1"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..")).Path
$solution = Join-Path $root "src\vorbisacm\vorbisacm.sln"
$artifacts = Join-Path $PSScriptRoot "artifacts"
$projectRoot = Join-Path $root "src\vorbisacm"

New-Item -ItemType Directory -Force -Path (Join-Path $artifacts "baseline") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $artifacts "stream-start") | Out-Null

$common = @(
    "/m",
    "/p:Configuration=Release",
    "/p:Platform=x86",
    "/p:OVCM_ACM_EXPERIMENT=true"
)
if ($PlatformToolset) { $common += "/p:PlatformToolset=$PlatformToolset" }
if ($WindowsTargetPlatformVersion) { $common += "/p:WindowsTargetPlatformVersion=$WindowsTargetPlatformVersion" }

Write-Host "Building original synchronous ACM baseline (installation disabled)..."
& msbuild $solution @common
if ($LASTEXITCODE -ne 0) { throw "Baseline ACM build failed with exit code $LASTEXITCODE" }
$baseline = Join-Path $projectRoot "Release\vorbis.acm"
if (-not (Test-Path $baseline)) { throw "Baseline output not found: $baseline" }
Copy-Item $baseline (Join-Path $artifacts "baseline\vorbis.acm") -Force

Write-Host "Building opt-in ACM_STREAMCONVERTF_START experiment (installation disabled)..."
$variantArgs = $common + "/p:OVCM_ACM_START_RESET=true"
& msbuild $solution @variantArgs
if ($LASTEXITCODE -ne 0) { throw "Stream-start experiment build failed with exit code $LASTEXITCODE" }
$variant = Join-Path $projectRoot "ReleaseStartReset\vorbis-startreset.acm"
if (-not (Test-Path $variant)) { throw "Stream-start output not found: $variant" }
Copy-Item $variant (Join-Path $artifacts "stream-start\vorbis-startreset.acm") -Force

Write-Host "Build variants are ready. No driver was installed or registered."
Get-FileHash (Join-Path $artifacts "baseline\vorbis.acm") -Algorithm SHA256
Get-FileHash (Join-Path $artifacts "stream-start\vorbis-startreset.acm") -Algorithm SHA256
