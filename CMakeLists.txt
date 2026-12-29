# SPDX-License-Identifier: LicenseRef-NEXORA-Evaluation-1.0
cmake_minimum_required(VERSION 3.16)
project(nexora-assoc VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(NEXORA_BUILD_TESTS "Build selected deterministic regression tests" OFF)
option(NEXORA_BUILD_EXAMPLES "Build the examples" OFF)
option(NEXORA_BUILD_BENCHMARKS "Build benchmarks (not run by default)" OFF)
option(NEXORA_BUILD_RESEARCH "Build historical experimental components and campaigns" OFF)

add_library(nexora_assoc
  src/combinatorial_memory.c
)
add_library(nexora::assoc ALIAS nexora_assoc)
add_library(combinatorial_memory ALIAS nexora_assoc)
set_target_properties(nexora_assoc PROPERTIES EXPORT_NAME assoc INTERFACE_NEXORA_LICENSE "LicenseRef-NEXORA-Evaluation-1.0" NEXORA_LICENSE "LicenseRef-NEXORA-Evaluation-1.0")
set_property(TARGET nexora_assoc APPEND PROPERTY EXPORT_PROPERTIES NEXORA_LICENSE)
target_include_directories(nexora_assoc
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(nexora_assoc PUBLIC c_std_11)
if(MSVC)
  target_compile_options(nexora_assoc PRIVATE /W4 /WX)
else()
  target_compile_options(nexora_assoc PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(NEXORA_BUILD_TESTS)
  include(CTest)
  if(BUILD_TESTING)
    add_executable(nexora_assoc_test_test_combinatorial_memory tests/test_combinatorial_memory.c tests/reference_memory.c)
    target_link_libraries(nexora_assoc_test_test_combinatorial_memory PRIVATE nexora_assoc)
    if(MSVC)
      target_compile_options(nexora_assoc_test_test_combinatorial_memory PRIVATE /UNDEBUG /W4 /WX)
    else()
      target_compile_options(nexora_assoc_test_test_combinatorial_memory PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME nexora_assoc_test_combinatorial_memory COMMAND nexora_assoc_test_test_combinatorial_memory)
  endif()
endif()

if(NEXORA_BUILD_EXAMPLES)
  foreach(example minimal application_fixed_memory)
    add_executable(nexora_assoc_example_${example} examples/${example}.c)
    target_link_libraries(nexora_assoc_example_${example} PRIVATE nexora_assoc)
  endforeach()
  if(NEXORA_BUILD_TESTS AND BUILD_TESTING)
    add_test(NAME nexora_assoc_example_minimal COMMAND nexora_assoc_example_minimal)
    add_test(NAME nexora_assoc_example_application COMMAND nexora_assoc_example_application_fixed_memory)
  endif()
endif()

if(NEXORA_BUILD_BENCHMARKS)
  add_executable(nexora_assoc_benchmark bench/bench_combinatorial_memory.c)
  target_link_libraries(nexora_assoc_benchmark PRIVATE nexora_assoc)
endif()

if(NEXORA_BUILD_RESEARCH)
  add_executable(nexora_assoc_random_campaign tests/random_campaign.c tests/reference_memory.c)
  add_executable(nexora_assoc_learning_campaign tests/learning_campaign.c)
  add_executable(nexora_assoc_fuzz_snapshot tests/fuzz_snapshot.c)
  foreach(t nexora_assoc_random_campaign nexora_assoc_learning_campaign nexora_assoc_fuzz_snapshot)
    target_link_libraries(${t} PRIVATE nexora_assoc)
  endforeach()
endif()

install(TARGETS nexora_assoc
  EXPORT NEXORAassocTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES LICENSE NOTICE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${PROJECT_NAME}
)
install(EXPORT NEXORAassocTargets
  FILE nexora-assocTargets.cmake
  NAMESPACE nexora::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-assoc
)
configure_package_config_file(
  cmake/nexora-assocConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-assocConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-assoc
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-assocConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-assocConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-assocConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-assoc
)
