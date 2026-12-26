$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build,Output | Out-Null
$b="$PWD\tools\core\packages\toolchain-sdcc\bin"
$env:Path="$b;$env:Path"
if((Test-Path "$b\cc1") -and !(Test-Path "$b\cc1.exe")){Copy-Item "$b\cc1" "$b\cc1.exe"}
sdcc.exe -mmcs51 -ICommon --xram-size 1024 --code-size 61440 -o build/ct107d.ihx Bridge/ct107d.c
if($LASTEXITCODE){throw "SDCC failed"}
packihx.exe build/ct107d.ihx | Set-Content -Encoding ascii Output/CT107D.hex
if($LASTEXITCODE){throw "HEX failed"}
$job=Start-Process -WindowStyle Hidden -FilePath 'D:\Keil_v5\UV4\UV4.exe' -ArgumentList '-r SmartLock.uvprojx -o build\keil.log' -Wait -PassThru
Get-Content build/keil.log
if($job.ExitCode -gt 1){throw "Keil failed"}
Copy-Item build/SmartLock.hex Output/F103ZE.hex


