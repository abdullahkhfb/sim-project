# Top-level build for the modelling and simulation project: the model
# libraries, the headless CLI and the unit tests. The GUI target lives under
# src/gui/ and is added separately.

cmake_minimum_required(VERSION 3.16)
project(modsim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Werror)
endif()

add_library(core STATIC
  src/core/check.cc
  src/core/discrete_distribution.cc
  src/core/event_queue.cc
  src/core/metrics.cc
  src/core/random.cc
  src/core/statistics.cc
  src/core/theory_check.cc
)
target_include_directories(core PUBLIC src)

add_library(clinic STATIC
  src/clinic/clinic_config.cc
  src/clinic/clinic_experiment.cc
  src/clinic/clinic_simulation.cc
)
target_link_libraries(clinic PUBLIC core)

add_library(store STATIC
  src/store/store_config.cc
  src/store/store_experiment.cc
  src/store/store_simulation.cc
)
target_link_libraries(store PUBLIC core)

add_library(io STATIC
  src/io/csv_export.cc
)
target_link_libraries(io PUBLIC clinic store)

add_executable(cli
  src/cli/clinic_report.cc
  src/cli/main.cc
  src/cli/store_report.cc
)
target_link_libraries(cli PRIVATE io)
set_target_properties(cli PROPERTIES WIN32_EXECUTABLE FALSE)

option(MODSIM_BUILD_TESTS "Build the unit tests" ON)
if(MODSIM_BUILD_TESTS)
  enable_testing()
  find_package(GTest QUIET)
  if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG v1.14.0)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()

  add_executable(test_main
    tests/test_clinic.cc
    tests/test_core.cc
    tests/test_main.cc
    tests/test_store.cc
  )
  target_link_libraries(test_main PRIVATE clinic store GTest::gtest)
  add_test(NAME test_main COMMAND test_main)
endif()

# add_subdirectory(src/gui)
