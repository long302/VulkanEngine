@echo off cd /d "%~dp0"
cd shaders/hlsl
slangc.exe MyShader.slang -target spirv -entry vertMain -stage vertex -profile spirv_1_5 -o compiled/vertMyShader.spv
slangc.exe MyShader.slang -target spirv -entry fragMain -stage fragment -profile spirv_1_5 -o compiled/fragMyShader.spv
cd /d "%~dp0"
cmake -B buildx64 -A x64
cmake --build buildx64 --config Debug
pause