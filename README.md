# Low-Latency Limit Order Book + Matching Engine (C++20)

## Quick demo
```powershell
.\build\Release\lob_tests.exe
.\build\Release\lob_bench.exe --mode bench --events events.bin --ops 200000 --cancel_ratio 0.05 --seed 1
.\build\Release\lob_bench.exe --mode replay --events events.bin


Build (Windows/MSVC):
  cd "E:\cpp projects\lob_hft"
  cmake -S . -B build -G "Visual Studio 17 2022" -A x64
  cmake --build build --config Release

Run tests:
  .\build\Release\lob_tests.exe

Run benchmark (creates events.bin):
  .\build\Release\lob_bench.exe --mode bench --events events.bin --ops 200000 --cancel_ratio 0.05 --seed 1

Replay (book_hash should match):
  .\build\Release\lob_bench.exe --mode replay --events events.bin
