# lrasm-hwil-sim

Desktop HWIL (Hardware-in-the-Loop) emulator for an anti-ship-missile RF/IR
seeker suite, complete with chaff/flare/jammer/GPS-denial countermeasures,
a deterministic 100 Hz fixed-step scheduler, and a length-prefixed UDP/TCP
telemetry bus with CRC-16-CCITT integrity.

The project is designed to build and run cleanly on Windows with MinGW-w64
(the same environment the author uses daily). No system packages, no
vcpkg: every third-party dependency comes in via CMake `FetchContent`.

## Architecture

```
     +------------------+       +---------------------+
     | scenarios/*.json | ----> |  Scenario  loader   |
     +------------------+       +----------+----------+
                                           |
                        +------------------+------------------+
                        |                  |                  |
                        v                  v                  v
                  +-----------+      +-----------+      +-----------+
                  |  Truth    |      |  Sensors  |      |  CMs      |
                  | (6-DOF)   |----->|  RF / IR  |<-----| chaff /   |
                  +-----------+      |  GPS / IMU|      | flare /   |
                        |            +-----+-----+      | jammer    |
                        |                  |            +-----------+
                        v                  v
                  +------------------------------+
                  |  sim_driver (100 Hz)         |
                  |  + simple PN guidance        |
                  |  + per-subsystem seeded RNG  |
                  +--------------+---------------+
                                 |
                +----------------+----------------+
                |                |                |
                v                v                v
          telemetry.bin     HWIL frames       CSV replay
          (BinaryLogger)   UDP/TCP over       (replay.exe)
                            127.0.0.1
```

All stochastic subsystems seed their RNG from `scenario.seed + subsystem_id`,
so three consecutive runs of the same scenario produce byte-identical
telemetry — one of the end-to-end tests asserts this.

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build -j
```

Requires CMake >= 3.20, Ninja, and a C++17 toolchain. MinGW executables are
linked statically so they run regardless of which `libstdc++-6.dll` is
first in PATH.

## Test

```bash
ctest --test-dir build --output-on-failure -LE net   # everything but sockets
ctest --test-dir build --output-on-failure -L  net   # UDP loopback only
```

99 GoogleTest cases plus 1 CTest-labeled socket loopback test. CI skips the
`net` label by default.

## Run

```bash
# Headless: load scenario, run fast-sim, write binary telemetry
./build/apps/lrasm_sim.exe scenarios/chaff_decoy.json \
    --log build/telemetry.bin --duration 10

# CSV replay of recorded telemetry
./build/apps/replay.exe build/telemetry.bin | head -20

# Live HWIL bridge: stream framed telemetry over UDP (default) or TCP
./build/apps/hwil_bridge.exe scenarios/baseline_ship_transit.json \
    --host 127.0.0.1 --port 45678
```

## Scenarios

| File                             | Highlights                                  |
|----------------------------------|---------------------------------------------|
| `baseline_ship_transit.json`     | Clean ingress vs. destroyer target          |
| `chaff_decoy.json`               | Two chaff clouds deployed in sequence       |
| `flare_salvo.json`               | Three-flare IR salvo with a discriminator   |
| `gps_denied_ingress.json`        | 30 s GPS denial window mid-flight           |
| `multi_threat.json`              | Chaff + flare + noise jammer + GPS denial   |

## Key math

- **RF monopulse.** `G(α) = exp(-2.77·(α/θ3dB)²)`, `SNR = Pt·G²·σ_RCS /
  (R⁴·N0)`, bearing noise `σ_b = σ_ang / √SNR`. When multiple scatterers sit
  inside the beam (chaff, decoys), the seeker reports the RCS-weighted
  centroid bearing.
- **Chaff RCS.** `σ(t) = σ0·(1−e^(−τ/τ_rise))·e^(−τ/τ_bloom)`.
- **Flare IR.** `I(t) = I_peak·e^(−τ/τ_burn)`. IR seeker locks on the
  brightest source unless the target intrinsic intensity, scaled by the
  discriminator factor, still dominates.
- **Jammer J/S.** Noise: `N_j = P_j·G_side / R²` added to the seeker's
  noise floor. Deception: inject a false bearing when the jammer sits
  inside the main beam.
- **CRC-16-CCITT.** Polynomial 0x1021, init 0xFFFF, no reflection, no
  xorout. Table-free. Known-answer test: `CRC("123456789") = 0x29B1`.
- **HWIL frame.** Little-endian:
  `u32 magic=0xA55A5AA5 | u16 msg_id | u32 len | payload | u16 crc16`.

## Directory tree

```
include/lrasm/...    C++17 public headers (sensors, countermeasures, hwil, truth, util)
src/...              Matching .cpp for every non-inline header
src/apps/            lrasm_sim, hwil_bridge, replay
tests/               GoogleTest unit + end-to-end suite
scenarios/           JSON scenario files
data/rcs_tables/     Per-target-class RCS curves
cmake/               CompilerWarnings + FetchDeps modules
```
