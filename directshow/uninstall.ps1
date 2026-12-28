# Unregister both DirectShow filters from the current protected package directory.
param([Parameter(Position=0)][string]$DllPath)
$ErrorActionPreference="Stop"
$identity=[Security.Principal.WindowsIdentity]::GetCurrent()
$principal=[Security.Principal.WindowsPrincipal]::new($identity)
if(-not [Environment]::Is64BitOperatingSystem -or -not [Environment]::Is64BitProcess){throw "Run from 64-bit PowerShell on 64-bit Windows."}
if(-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){throw "Administrator privileges are required."}
$targets = if ($DllPath) { @($DllPath) } else {
    @((Join-Path $PSScriptRoot "vorbis_dshow.dll"), (Join-Path $PSScriptRoot "vorbis_dshow_asc_s.dll"))
}
foreach ($target in $targets) {
    $resolved=(Resolve-Path -LiteralPath $target).Path
    $p=Start-Process "$env:WINDIR\System32\regsvr32.exe" -ArgumentList @("/s", "/u",('"{0}"' -f $resolved)) -Wait -PassThru
    if($p.ExitCode -ne 0){throw "DirectShow filter unregistration failed for $resolved : $($p.ExitCode)"}
    Write-Host "Unregistered $resolved"
}
