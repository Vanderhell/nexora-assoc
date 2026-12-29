<!-- SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0 -->

# Integration — nexora-assoc

```cmake
add_subdirectory(path/to/nexora-assoc)
target_link_libraries(my_app PRIVATE nexora::assoc)
```

The build target is `nexora::assoc`. There is no mandatory sibling dependency. Tests, examples, benchmarks, and research are opt-in. Installed package name is `nexora-assoc`. Manual integration compiles production source file(s) with the public include directory; header-only use is not promised.
