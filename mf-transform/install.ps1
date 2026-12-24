param(
    [Parameter(Position=0)]
    [string]$DllPath
)
if ([string]::IsNullOrWhiteSpace($DllPath)) {
    $packagedDll = Join-Path $PSScriptRoot "vorbis_mf.dll"
    $buildDll = Join-Path $PSScriptRoot "..\build-mf\Release\vorbis_mf.dll"
    $DllPath = if (Test-Path -LiteralPath $packagedDll) { $packagedDll } else { $buildDll }
}
$ErrorActionPreference = "Stop"
function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = [Security.Principal.WindowsPrincipal]::new($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}
if (-not [Environment]::Is64BitOperatingSystem) { throw "This build requires 64-bit Windows." }
if (-not [Environment]::Is64BitProcess) { throw "Run this script from 64-bit PowerShell." }
if (-not (Test-Administrator)) { throw "Administrator privileges are required. Re-open PowerShell as Administrator and retry." }
$resolved = (Resolve-Path -LiteralPath $DllPath).Path
$regsvr32 = Join-Path $env:WINDIR "System32\regsvr32.exe"
$process = Start-Process -FilePath $regsvr32 -ArgumentList @("/s", ('"{0}"' -f $resolved)) -Wait -PassThru
if ($process.ExitCode -ne 0) { throw "MFT registration failed (regsvr32 exit code $($process.ExitCode))." }
Write-Host "Legacy Vorbis MFT registered: $resolved"
Write-Host "This registers the Media Foundation Transform; it does not install a DirectShow filter."
