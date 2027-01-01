param(
    [string]$PlatformToolset = "v143",
    [string]$WindowsTargetPlatformVersion = "10.0.22621.0"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..\..")).Path
$artifacts = Join-Path $PSScriptRoot "artifacts"
New-Item -ItemType Directory -Force -Path $artifacts | Out-Null

# The historical ACM is an immutable binary oracle. Never build src/vorbisacm.
$legacy = Join-Path $root "legacy\vorbis.acm"
if (-not (Test-Path $legacy)) { throw "Immutable legacy ACM binary is missing: $legacy" }
$expectedBlob = "b3cbe91134df92b67f1201000778f98724c098a9"
$actualBlob = (& git -C $root hash-object -- legacy/vorbis.acm).Trim()
if ($LASTEXITCODE -ne 0 -or $actualBlob -ne $expectedBlob) {
    throw "legacy/vorbis.acm identity mismatch: expected $expectedBlob, got $actualBlob"
}

$probeArgs = @("/m", "/p:Configuration=Release", "/p:Platform=Win32")
if ($PlatformToolset) { $probeArgs += "/p:PlatformToolset=$PlatformToolset" }
if ($WindowsTargetPlatformVersion) { $probeArgs += "/p:WindowsTargetPlatformVersion=$WindowsTargetPlatformVersion" }

foreach ($name in @("acm_encoder_probe", "acm_manager_probe")) {
    Write-Host "Building process-local $name only; no historical ACM source is built."
    $project = Join-Path $PSScriptRoot "$name.vcxproj"
    & msbuild $project @probeArgs
    if ($LASTEXITCODE -ne 0) { throw "$name build failed with exit code $LASTEXITCODE" }
    $binary = Join-Path $PSScriptRoot "Release\$name.exe"
    if (-not (Test-Path $binary)) { throw "$name output not found: $binary" }
    Copy-Item $binary (Join-Path $artifacts "$name.exe") -Force
}

Write-Host "Immutable legacy ACM identity verified: $actualBlob"
Write-Host "Only process-local probes were built. The ACM binary was not rebuilt, installed, registered, or modified."
