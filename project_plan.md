# LRASM HWIL Sim — Build Plan

## Goal

Desktop HWIL emulator for anti-ship-missile sensors and countermeasures with
a deterministic 100 Hz scheduler and UDP/TCP telemetry bus. All tests must
pass on MinGW Windows; no external package managers.

## Phases (each phase = one commit)

- **Phase 1 — Skeleton.** Top-level `CMakeLists.txt`, `.gitignore`, CI stub,
  `CompilerWarnings.cmake`, `FetchDeps.cmake`. FetchContent pulls a release
  tarball for GoogleTest 1.15.2 and the include-only zip for
  nlohmann/json 3.11.3 (much smaller than cloning the repos).

- **Phase 2 — Utilities.** `Vec3`/`Quat` math, `Rng` (xorshift64* + Box-Muller
  with deterministic cached spare), `BinaryLogger`/`BinaryReader`, CSV
  formatter, `IClock`/`SteadyClock`/`FakeClock`. 104-byte
  `TelemetryRecord` with `static_assert` on size.

- **Phase 3 — Scheduler + bus.** Fixed-step `Scheduler` (100 Hz default).
  `MessageBus` type-erased pub/sub with mutex protection.

- **Phase 4 — HWIL transport.** `socket_compat.hpp` unifies Winsock2/BSD,
  `NetInit` RAII. Non-blocking `UdpSocket`. `TcpListener`/`TcpClient`.
  CRC-16-CCITT (poly 0x1021, init 0xFFFF) table-free. Length-prefixed frame
  with magic `0xA55A5AA5`. KAT `"123456789" -> 0x29B1`.

- **Phase 5 — Truth + scenario.** Simple 6-DOF integrator. JSON-driven
  `Scenario` with targets, chaff/flare/jammer events, GPS denial windows,
  per-subsystem sensor config, optional expected miss-distance with
  tolerance.

- **Phase 6 — Sensors.**
  - RF monopulse: Gaussian gain `G(α) = exp(-2.77·(α/θ3dB)²)`,
    `SNR = Pt·G²·σ/(R⁴·N0)`, RCS-weighted centroid when multiple
    scatterers, deception jammer capture inside main beam.
  - IR: FOV + discriminator; locks on brightest unless target retains.
  - GPS: NO_FIX during any denial window, Gaussian noise otherwise.
  - IMU: bias + white + random-walk integration.

- **Phase 7 — Countermeasures.** Chaff bloom curve
  `σ0·(1-e^(-τ/τ_rise))·e^(-τ/τ_bloom)`. Flare
  `I_peak·e^(-τ/τ_burn)`. Jammer with noise or deception mode.

- **Phase 8 — Apps + end-to-end.** `sim_driver.cpp` wires sensors,
  countermeasures, simple PN guidance; writes binary telemetry. `lrasm_sim`,
  `hwil_bridge`, `replay` CLIs. End-to-end regression asserts byte-identical
  telemetry over 3 runs.

- **Phase 9 — Scenarios/docs.** 5 seed scenarios (baseline, chaff, flare,
  GPS denied, multi-threat). 3 RCS tables (destroyer/frigate/patrol_boat).
  README + CLAUDE.md + this plan.

## Decisions / notes

- MinGW does not define `M_PI` under `-Wpedantic`. Use `lrasm::kPi`.
- Git Bash ships an older `libstdc++-6.dll` that gets picked up before
  MinGW's own DLL. Fix: link the runtime statically via `-static
  -static-libgcc -static-libstdc++` so the test binaries run from any shell.
- `FetchContent` with `GIT_REPOSITORY` for nlohmann/json pulls 170 MB of
  pack objects even with `GIT_SHALLOW`. Switching to the release tarball /
  include-only zip keeps the whole `build/` directory under ~30 MB.
- CMake's bundled curl fails TLS verify on this Windows host; set
  `CMAKE_TLS_VERIFY=FALSE` in `FetchDeps.cmake`.

## Acceptance

- `ctest --test-dir build --output-on-failure` exits 0 — 99 unit tests +
  1 `net` socket loopback = 100 total.
- `lrasm_sim`/`replay`/`hwil_bridge` produce telemetry for all 5 scenarios.
- `EndToEnd.ByteIdenticalAcrossThreeRuns` proves determinism.
