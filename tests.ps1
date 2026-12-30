$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (!$env:CC -and !(Get-Command gcc.exe -ErrorAction SilentlyContinue)) {
    $env:Path = "D:\vivado\Vivado\2020.2\tps\win64\msys64\mingw64\bin;$env:Path"
}
python tests/run.py
if ($LASTEXITCODE) { throw 'Tests failed' }
