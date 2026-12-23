param([Parameter(Position=0)][string]$DllPath=(Join-Path $PSScriptRoot "..\build-dshow\Release\vorbis_dshow.dll"))
$ErrorActionPreference="Stop"
$identity=[Security.Principal.WindowsIdentity]::GetCurrent()
$principal=[Security.Principal.WindowsPrincipal]::new($identity)
if(-not [Environment]::Is64BitOperatingSystem -or -not [Environment]::Is64BitProcess){throw "Run from 64-bit PowerShell on 64-bit Windows."}
if(-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){throw "Administrator privileges are required."}
$resolved=(Resolve-Path -LiteralPath $DllPath).Path
$p=Start-Process "$env:WINDIR\System32\regsvr32.exe" -ArgumentList @("/s","/u",('"{0}"' -f $resolved)) -Wait -PassThru
if($p.ExitCode -ne 0){throw "DirectShow filter unregistration failed: $($p.ExitCode)"}
Write-Host "Legacy Vorbis DirectShow filter unregistered."
