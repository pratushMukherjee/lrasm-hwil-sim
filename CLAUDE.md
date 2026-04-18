# CLAUDE.md

Project: `lrasm-hwil-sim` — LRASM HWIL emulator (C++17, CMake, Ninja, MinGW-w64).

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build -j
```

## Test

```bash
ctest --test-dir build --output-on-failure -LE net   # no sockets
ctest --test-dir build --output-on-failure -L  net   # socket loopback only
```

## Run apps

```bash
./build/apps/lrasm_sim.exe   scenarios/chaff_decoy.json --log build/telemetry.bin --duration 10
./build/apps/replay.exe      build/telemetry.bin | head
./build/apps/hwil_bridge.exe scenarios/baseline_ship_transit.json --host 127.0.0.1 --port 45678
```

## Style

- C++17, MinGW-w64. Runtime is linked statically so executables do not
  depend on any specific libstdc++-6.dll in PATH.
- Strict warnings via `lrasm_warnings` INTERFACE lib (applies only to our
  targets; FetchContent deps are untouched).
- Do not use `M_PI`; use `lrasm::kPi` from `util/vec3.hpp`.
- All subsystems are seeded from `scenario.seed + subsystem_id` (see
  `sim_driver.cpp`) to keep telemetry byte-identical across runs.

## Where to add

- New sensor:          `include/lrasm/sensors/*.hpp`, `src/sensors/*.cpp`,
                       test in `tests/test_*.cpp`, wire up in `sim_driver.cpp`.
- New countermeasure:  same pattern under `countermeasures/`.
- New scenario JSON:   `scenarios/*.json`; update `test_scenario_loader.cpp`.
- New HWIL message:    extend `src/hwil/frame.cpp` and reuse `encode_frame`/`decode_frame`.
