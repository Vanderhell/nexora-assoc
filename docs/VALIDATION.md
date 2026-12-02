<!-- SPDX-License-Identifier: Apache-2.0 -->

# Validation — nexora-assoc

## Host builds and tests

- **Windows x64, GCC/UCRT:** production build, regression suite (CTest 1/1), and examples (2/2).
- **Windows GNU target, Clang:** strict C11 build and link for tests and examples; both examples executed successfully.

## Retained regression results

- Differential validation over one million operations.
- Snapshot fuzzing and ESP32-S3 associative-classification tests.
- GCC, Clang, ASan, and UBSan validation runs.
