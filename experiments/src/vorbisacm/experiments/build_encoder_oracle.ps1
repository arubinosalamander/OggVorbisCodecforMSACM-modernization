param(
    [string]$PlatformToolset = "v143",
    [string]$WindowsTargetPlatformVersion = "10.0.22621.0"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..")).Path
$solution = Join-Path $root "src\vorbisacm\vorbisacm.sln"
$projectRoot = Join-Path $root "src\vorbisacm"
$artifacts = Join-Path $PSScriptRoot "artifacts"

New-Item -ItemType Directory -Force -Path (Join-Path $artifacts "baseline") | Out-Null

$common = @(
    "/m",
    "/p:Configuration=Release",
    "/p:Platform=x86",
    "/p:OVCM_ACM_EXPERIMENT=true"
)
if ($PlatformToolset) { $common += "/p:PlatformToolset=$PlatformToolset" }
if ($WindowsTargetPlatformVersion) { $common += "/p:WindowsTargetPlatformVersion=$WindowsTargetPlatformVersion" }

Write-Host "Building the preserved original ACM driver (baseline only; installation disabled)..."
& msbuild $solution @common
if ($LASTEXITCODE -ne 0) { throw "Original ACM baseline build failed with exit code $LASTEXITCODE" }
$baseline = Join-Path $projectRoot "Release\vorbis.acm"
if (-not (Test-Path $baseline)) { throw "Original ACM baseline output not found: $baseline" }
Copy-Item $baseline (Join-Path $artifacts "baseline\vorbis.acm") -Force

Write-Host "Building isolated EOF-PCM-drain decoder variant..."
$eofDrainArgs = $common + "/p:OVCM_ACM_EOF_DRAIN=true"
& msbuild $solution @eofDrainArgs
if ($LASTEXITCODE -ne 0) { throw "EOF-PCM-drain ACM build failed with exit code $LASTEXITCODE" }
$eofDrain = Join-Path $projectRoot "ReleaseEofDrain\vorbis.acm"
if (-not (Test-Path $eofDrain)) { throw "EOF-PCM-drain output not found: $eofDrain" }
Copy-Item $eofDrain (Join-Path $artifacts "baseline\vorbis-eof-drain.acm") -Force

Write-Host "Building opt-in encoder mode-tag correction plus EOF-drain decoder..."
$correctedArgs = $common + "/p:OVCM_ACM_EOF_DRAIN=true" + "/p:OVCM_ACM_ENCODER_MODE_TAG_FROM_DST=true"
& msbuild $solution @correctedArgs
if ($LASTEXITCODE -ne 0) { throw "Mode-tag-corrected ACM build failed with exit code $LASTEXITCODE" }
$modeCorrected = Join-Path $projectRoot "ReleaseModeCorrected\vorbis.acm"
if (-not (Test-Path $modeCorrected)) { throw "Mode-tag-corrected output not found: $modeCorrected" }
Copy-Item $modeCorrected (Join-Path $artifacts "baseline\vorbis-mode-corrected.acm") -Force

$probeArgs = @(
    "/m",
    "/p:Configuration=Release",
    "/p:Platform=Win32"
)
if ($PlatformToolset) { $probeArgs += "/p:PlatformToolset=$PlatformToolset" }
if ($WindowsTargetPlatformVersion) { $probeArgs += "/p:WindowsTargetPlatformVersion=$WindowsTargetPlatformVersion" }

foreach ($name in @("acm_encoder_probe", "acm_manager_probe")) {
    Write-Host "Building process-local $name (no ACM registration)..."
    $project = Join-Path $PSScriptRoot "$name.vcxproj"
    & msbuild $project @probeArgs
    if ($LASTEXITCODE -ne 0) { throw "$name build failed with exit code $LASTEXITCODE" }
    $binary = Join-Path $PSScriptRoot "Release\$name.exe"
    if (-not (Test-Path $binary)) { throw "$name output not found: $binary" }
    Copy-Item $binary (Join-Path $artifacts "$name.exe") -Force
}

Write-Host "Original ACM encoder oracle build is ready. No driver was installed or registered."
Get-FileHash (Join-Path $artifacts "baseline\vorbis.acm") -Algorithm SHA256
