param(
    [string]$PlatformToolset = "v143",
    [string]$WindowsTargetPlatformVersion = "10.0.22621.0"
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

Write-Host "Building the x86 DriverProc comparison probe (no ACM registration)..."
$probeProject = Join-Path $PSScriptRoot "acm_seek_probe.vcxproj"
$probeArgs = @(
    "/m",
    "/p:Configuration=Release",
    "/p:Platform=Win32"
)
if ($PlatformToolset) { $probeArgs += "/p:PlatformToolset=$PlatformToolset" }
if ($WindowsTargetPlatformVersion) { $probeArgs += "/p:WindowsTargetPlatformVersion=$WindowsTargetPlatformVersion" }
& msbuild $probeProject @probeArgs
if ($LASTEXITCODE -ne 0) { throw "ACM DriverProc probe build failed with exit code $LASTEXITCODE" }
$probe = Join-Path $PSScriptRoot "Release\acm_seek_probe.exe"
if (-not (Test-Path $probe)) { throw "ACM DriverProc probe not found: $probe" }
Copy-Item $probe (Join-Path $artifacts "acm_seek_probe.exe") -Force

Write-Host "Building the x86 ACM Manager comparison probe (process-local, no system registration)..."
$managerProject = Join-Path $PSScriptRoot "acm_manager_probe.vcxproj"
& msbuild $managerProject @probeArgs
if ($LASTEXITCODE -ne 0) { throw "ACM Manager probe build failed with exit code $LASTEXITCODE" }
$managerProbe = Join-Path $PSScriptRoot "Release\acm_manager_probe.exe"
if (-not (Test-Path $managerProbe)) { throw "ACM Manager probe not found: $managerProbe" }
Copy-Item $managerProbe (Join-Path $artifacts "acm_manager_probe.exe") -Force

Write-Host "Building the x86 ACM encoder oracle probe (process-local, no system registration)..."
$encoderProject = Join-Path $PSScriptRoot "acm_encoder_probe.vcxproj"
& msbuild $encoderProject @probeArgs
if ($LASTEXITCODE -ne 0) { throw "ACM encoder probe build failed with exit code $LASTEXITCODE" }
$encoderProbe = Join-Path $PSScriptRoot "Release\acm_encoder_probe.exe"
if (-not (Test-Path $encoderProbe)) { throw "ACM encoder probe not found: $encoderProbe" }
Copy-Item $encoderProbe (Join-Path $artifacts "acm_encoder_probe.exe") -Force

Write-Host "Build variants and comparison probes are ready. No driver was installed or registered."
Get-FileHash (Join-Path $artifacts "baseline\vorbis.acm") -Algorithm SHA256
Get-FileHash (Join-Path $artifacts "stream-start\vorbis-startreset.acm") -Algorithm SHA256
