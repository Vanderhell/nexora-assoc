# nexora-assoc

**Bounded sparse binary pattern classification.** Stores labeled sparse binary prototypes and classifies or retrieves candidates using Hamming distance, capacity, support, and configurable radii.

Deterministic computational primitives for resource-constrained and intelligent software systems. NEXORA is a family of independent C libraries; this is a narrowly scoped component, not a general artificial intelligence system.

## Capabilities

The production API is defined by public headers in `include/`. The default build contains production sources only; research and benchmarks are opt-in. See [API reference](docs/API_REFERENCE.md).

## Practical use

Potential uses include deterministic processing of the described data in firmware, local device software, desktop tools, or server pipelines. Applications must choose capacities and define handling for unknown results and errors. No deployed application is claimed.

## Technical characteristics

- C11, standalone; no mandatory NEXORA sibling library or production third-party dependency.
- Caller-supplied contexts and buffers; production core does not intentionally allocate from the heap.
- No mandatory operating-system service.
- Determinism applies only where specified by API and implementation.
- Bare-metal and RTOS use require target-specific build and memory review; no universal MCU qualification.

## Build

```sh
cmake -S . -B build -DNEXORA_BUILD_TESTS=ON -DNEXORA_BUILD_EXAMPLES=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

As a subdirectory, link target `nexora::assoc`. See [integration](docs/INTEGRATION.md). Minimum CMake 3.16.

## Examples

[Minimal example](examples/minimal.c) and [fixed-memory application example](examples/application_fixed_memory.c). Inputs are synthetic and do not demonstrate a validated deployment.

## Memory and performance

Historical ESP32-S3 160 MHz: arena 73,832 B; image 213,136 B; observed max stack 6,256 B; full-capacity classification median 4.524 ms / 723,857 cycles. Production code-only size and p95/p99 NOT MEASURED. Historical retained measurements, not measurements from this packaging session. Firmware image size is not production library size. Observed maximum latency is not formal WCET.

## Validation and limitations

Historical closure: GCC 4/4, Clang 4/4, ASan 4/4, UBSan 4/4; million-operation differential validation, snapshot fuzzing and ESP32-S3 campaign. Historical reports, not tests executed during packaging. Fresh results are recorded separately in [validation](docs/VALIDATION.md). Exhaustive prototype scans scale with prototype count and bitset words. Retained comparisons favor conventional references in the measured workload.

Research is closed; no new scientific conclusions are claimed. See [research summary](docs/RESEARCH_SUMMARY.md), [limitations](docs/LIMITATIONS.md), and [contract](docs/CONTRACT.md).

## License and version

**SPDX-License-Identifier:** Apache-2.0

Licensed under the Apache License, Version 2.0 (`Apache-2.0`). See `LICENSE` and `NOTICE`. NEXORA is not affiliated with the Apache Software Foundation. Version 0.1.0 is initial packaging, not a mature or certified release.
