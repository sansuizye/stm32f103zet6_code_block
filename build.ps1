param(
    [string]$Keil = 'D:\Keil_v5\UV4\UV4.exe',
    [string]$SdccBin = "$PSScriptRoot\tools\core\packages\toolchain-sdcc\bin",
    [ValidateSet('All','Master','Slave')][string]$Target = 'All'
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build,Output | Out-Null
if ($Target -ne 'Master') {
    if (Test-Path "$SdccBin\sdcc.exe") {
        $env:Path = "$SdccBin;$env:Path"
        if ((Test-Path "$SdccBin\cc1") -and !(Test-Path "$SdccBin\cc1.exe")) {
            Copy-Item "$SdccBin\cc1" "$SdccBin\cc1.exe"
        }
    }
    $flags = @('-mmcs51','-ICommon','-ICT107D_Slave/BSP','-ICT107D_Slave/Drivers',
               '-ICT107D_Slave/Services','-ICT107D_Slave/App')
    $objects = @()
    $sources = Get-ChildItem CT107D_Slave,Common -Recurse -Filter *.c | Sort-Object FullName
    foreach ($source in $sources) {
        $obj = "build/slave_$($source.BaseName).rel"
        if ($objects -contains $obj) { throw "Duplicate object: $obj" }
        & sdcc.exe @flags -c $source.FullName -o $obj
        if ($LASTEXITCODE) { throw "SDCC failed: $source" }
        $objects += $obj
    }
    & sdcc.exe -mmcs51 --xram-size 1024 --code-size 61440 -o build/ct107d.ihx @objects
    if ($LASTEXITCODE) { throw 'SDCC link failed' }
    $hex = & packihx.exe build/ct107d.ihx
    if ($LASTEXITCODE) { throw 'HEX conversion failed' }
    $hex | Set-Content -Encoding ascii Output/CT107D.hex
}
if ($Target -ne 'Slave') {
    $job = Start-Process -WindowStyle Hidden -FilePath $Keil -ArgumentList '-r SmartLock.uvprojx -o build\keil.log' -Wait -PassThru
    $log = Get-Content build/keil.log
    $log
    if ($job.ExitCode -gt 1 -or !($log -match '0 Error\(s\)')) { throw 'Keil failed' }
    Copy-Item build/SmartLock.hex Output/F103ZE.hex
}
