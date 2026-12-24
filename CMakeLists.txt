cmake_minimum_required(VERSION 3.16)
project(vectrune LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VR_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(VR_IOS "Configure for iOS (Apple Clang, static library)" OFF)
option(VR_ANDROID "Configure for Android NDK (CMake toolchain)" OFF)

add_library(vectrune_core
  core/src/units.cpp
  core/src/range.cpp
  core/src/build_validation.cpp
  core/src/value_result.cpp
  core/src/baseline.cpp
  core/src/catalog.cpp
  core/src/validated_resolution.cpp
  core/src/calculations.cpp
  core/src/validation.cpp
  core/src/abi.cpp
)
target_include_directories(vectrune_core PUBLIC core/include)
target_compile_options(vectrune_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

if(VR_SANITIZE)
  set(VR_SAN_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  target_compile_options(vectrune_core PRIVATE ${VR_SAN_FLAGS})
  target_link_options(vectrune_core PUBLIC ${VR_SAN_FLAGS})
endif()

if(VR_IOS)
  message(STATUS "iOS configuration: expecting Apple Clang and iOS toolchain")
  set_target_properties(vectrune_core PROPERTIES
    FRAMEWORK FALSE
    XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
  )
  # Static library packaging ready; Swift interop via C ABI.
endif()

if(VR_ANDROID)
  message(STATUS "Android configuration: expecting NDK CMake toolchain")
  # ARM64-v8a and other ABIs supported via ANDROID_ABI.
  # JNI or direct C ABI integration available.
endif()

enable_testing()

add_executable(vr_core_tests core/tests/test_core.cpp)
target_link_libraries(vr_core_tests PRIVATE vectrune_core)
target_compile_definitions(vr_core_tests PRIVATE VR_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/core/tests/golden")
target_compile_options(vr_core_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vr_abi_test core/tests/abi_test.c)
target_link_libraries(vr_abi_test PRIVATE vectrune_core)
set_target_properties(vr_abi_test PROPERTIES LINKER_LANGUAGE CXX)
target_compile_options(vr_abi_test PRIVATE -Wall -Wextra -Wpedantic -Werror -std=c11)

add_executable(vr_catalog_tests core/tests/test_catalog.cpp)
add_executable(vr_heuristic_tests core/tests/test_heuristics.cpp)
target_link_libraries(vr_heuristic_tests PRIVATE vectrune_core)
target_link_libraries(vr_catalog_tests PRIVATE vectrune_core)
target_compile_options(vr_catalog_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(vr_integrity_tests core/tests/test_integrity.cpp)
target_link_libraries(vr_integrity_tests PRIVATE vectrune_core)
# These tests use assert(); keep checks active in Release and prevent NDEBUG-only unused warnings.
target_compile_options(vr_integrity_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)

add_executable(vr_validated_resolution_tests core/tests/test_validated_resolution.cpp)
target_link_libraries(vr_validated_resolution_tests PRIVATE vectrune_core)
target_compile_options(vr_validated_resolution_tests PRIVATE -Wall -Wextra -Wpedantic -Werror -UNDEBUG)

add_test(NAME core_tests COMMAND vr_core_tests)
add_test(NAME abi_c11 COMMAND vr_abi_test)
add_test(NAME catalog_tests COMMAND vr_catalog_tests)
add_test(NAME heuristic_tests COMMAND vr_heuristic_tests)
add_test(NAME integrity_tests COMMAND vr_integrity_tests)
add_test(NAME validated_resolution_tests COMMAND vr_validated_resolution_tests)
