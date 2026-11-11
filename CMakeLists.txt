# CMakeLists.txt
#
# Top-level build for the modelling and simulation project. Builds the
# headless CLI and the test runner. The GUI target is added later under
# src/gui/CMakeLists.txt so that core, clinic, store, and cli remain
# buildable on a machine without a display.

cmake_minimum_required(VERSION 3.16)
project(modsim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Warnings are errors. This is what keeps the code clean by construction
# and matches the "code structure" expectations in the project rubric.
if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Werror)
endif()

# ---------------------------------------------------------------------------
# core: shared simulation utilities.
# ---------------------------------------------------------------------------
add_library(core STATIC
  src/core/discrete_distribution.cc
  src/core/event_queue.cc
  src/core/metrics.cc
  src/core/random.cc
  src/core/statistics.cc
  src/core/theory_check.cc
)
target_include_directories(core PUBLIC src)

# ---------------------------------------------------------------------------
# clinic: Medical Clinic problem model.
# ---------------------------------------------------------------------------
add_library(clinic STATIC
  src/clinic/clinic_config.cc
  src/clinic/clinic_experiment.cc
  src/clinic/clinic_simulation.cc
)
target_link_libraries(clinic PUBLIC core)

# ---------------------------------------------------------------------------
# cli: headless runner. Produces everything in results/.
# ---------------------------------------------------------------------------
add_executable(cli src/cli/main.cc)
# Link against clinic, which automatically pulls in core.
target_link_libraries(cli PRIVATE clinic) 

# Force MinGW/GCC to build a console app, not a Windows GUI app.
set_target_properties(cli PROPERTIES WIN32_EXECUTABLE FALSE)

# ---------------------------------------------------------------------------
# tests: populated after the clinic model exists. Stub for now.
# ---------------------------------------------------------------------------
# enable_testing()
# add_executable(test_main tests/test_main.cc tests/test_core.cc)
# target_link_libraries(test_main PRIVATE clinic)
# add_test(NAME test_main COMMAND test_main)

# ---------------------------------------------------------------------------
# gui: added later. The line below is commented until src/gui/ exists.
# ---------------------------------------------------------------------------
# add_subdirectory(src/gui)