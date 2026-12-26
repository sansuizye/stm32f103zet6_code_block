Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build,Output | Out-Null
$env:Path="D:\vivado\Vivado\2020.2\tps\win64\msys64\mingw64\bin;$env:Path"
gcc.exe -std=c99 -Wall -Wextra -IApp -ICommon tests/test.c -o build/test.exe
if($LASTEXITCODE){throw "Test build failed"}
./build/test.exe
if($LASTEXITCODE){throw "Test failed"}
python tests/hex.py
if($LASTEXITCODE){throw "HEX validation failed"}

