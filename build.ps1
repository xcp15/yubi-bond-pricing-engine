$ErrorActionPreference = 'Stop'
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
if (Test-Path 'build/Release/bond_pricer.exe') { & 'build/Release/bond_pricer.exe' --demo } else { & 'build/bond_pricer.exe' --demo }
