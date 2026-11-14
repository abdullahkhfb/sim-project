# Top-level build for the modelling and simulation project: the model
# libraries, the headless CLI, the unit tests and the GUI under src/gui/.

cmake_minimum_required(VERSION 3.16)
project(modsim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Warnings are errors in this project's own targets only, never in downloaded
# dependencies.
add_library(modsim_warnings INTERFACE)
if(MSVC)
  target_compile_options(modsim_warnings INTERFACE /W4 /WX)
else()
  target_compile_options(modsim_warnings INTERFACE -Wall -Wextra -Werror)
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
target_link_libraries(core PRIVATE modsim_warnings)

add_library(clinic STATIC
  src/clinic/clinic_config.cc
  src/clinic/clinic_experiment.cc
  src/clinic/clinic_simulation.cc
)
target_link_libraries(clinic PUBLIC core PRIVATE modsim_warnings)

add_library(store STATIC
  src/store/store_config.cc
  src/store/store_experiment.cc
  src/store/store_simulation.cc
)
target_link_libraries(store PUBLIC core PRIVATE modsim_warnings)

add_library(study STATIC
  src/study/clinic_study.cc
  src/study/store_study.cc
)
target_link_libraries(study PUBLIC clinic store PRIVATE modsim_warnings)

add_library(io STATIC
  src/io/csv_export.cc
)
target_link_libraries(io PUBLIC study PRIVATE modsim_warnings)

add_executable(cli
  src/cli/clinic_report.cc
  src/cli/main.cc
  src/cli/store_report.cc
)
target_link_libraries(cli PRIVATE io modsim_warnings)
set_target_properties(cli PROPERTIES WIN32_EXECUTABLE FALSE
                                     OUTPUT_NAME modsim_cli)
if(MINGW)
  target_link_options(cli PRIVATE -static -static-libgcc -static-libstdc++)
endif()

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
    tests/test_io.cc
    tests/test_main.cc
    tests/test_store.cc
    tests/test_study.cc
  )
  target_link_libraries(test_main PRIVATE io GTest::gtest modsim_warnings)
  add_test(NAME test_main COMMAND test_main)
endif()

# The GUI needs only network access to fetch Dear ImGui and ImPlot. The window
# itself also needs GLFW and OpenGL, which are on by default only on Windows.
option(MODSIM_BUILD_GUI "Build the GUI library and its smoke test" ON)
if(WIN32)
  option(MODSIM_BUILD_GUI_APP "Build the modsim_gui executable" ON)
else()
  option(MODSIM_BUILD_GUI_APP "Build the modsim_gui executable" OFF)
endif()
if(MODSIM_BUILD_GUI)
  add_subdirectory(src/gui)
endif()
