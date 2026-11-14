# The desktop application. Dear ImGui, ImPlot and GLFW are downloaded at
# configure time. Everything except the GLFW window lives in gui_core, which
# the headless smoke test links without any graphics backend.

include(FetchContent)

set(MODSIM_IMGUI_TAG v1.91.5)
set(MODSIM_IMPLOT_TAG v0.16)
set(MODSIM_GLFW_TAG 3.4)

# Dear ImGui and ImPlot have no CMake build, so they are populated without
# add_subdirectory and compiled below.
FetchContent_Declare(imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG ${MODSIM_IMGUI_TAG}
  GIT_SHALLOW TRUE
  SOURCE_SUBDIR cmake-not-used)
FetchContent_Declare(implot
  GIT_REPOSITORY https://github.com/epezent/implot.git
  GIT_TAG ${MODSIM_IMPLOT_TAG}
  GIT_SHALLOW TRUE
  SOURCE_SUBDIR cmake-not-used)
FetchContent_MakeAvailable(imgui implot)

add_library(imgui_plot STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${implot_SOURCE_DIR}/implot.cpp
  ${implot_SOURCE_DIR}/implot_items.cpp
)
target_include_directories(imgui_plot SYSTEM PUBLIC
  ${imgui_SOURCE_DIR} ${implot_SOURCE_DIR})

add_library(gui_core STATIC
  application.cc
  clinic_view.cc
  store_view.cc
  widgets.cc
)
target_include_directories(gui_core PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(gui_core PUBLIC imgui_plot io PRIVATE modsim_warnings)
find_package(Threads REQUIRED)
target_link_libraries(gui_core PUBLIC Threads::Threads)

if(MODSIM_BUILD_TESTS AND TARGET GTest::gtest)
  add_executable(gui_smoke_test ${PROJECT_SOURCE_DIR}/tests/test_gui.cc
                                ${PROJECT_SOURCE_DIR}/tests/test_main.cc)
  target_link_libraries(gui_smoke_test PRIVATE gui_core GTest::gtest
                                               modsim_warnings)
  add_test(NAME gui_smoke_test COMMAND gui_smoke_test)
endif()

if(MODSIM_BUILD_GUI_APP)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG ${MODSIM_GLFW_TAG}
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(glfw)

  add_library(imgui_backends STATIC
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  )
  target_include_directories(imgui_backends SYSTEM PUBLIC
    ${imgui_SOURCE_DIR}/backends)
  if(WIN32)
    set(MODSIM_OPENGL_LIBRARY opengl32)
  else()
    find_package(OpenGL REQUIRED)
    set(MODSIM_OPENGL_LIBRARY OpenGL::GL)
  endif()
  target_link_libraries(imgui_backends PUBLIC imgui_plot glfw
                                              ${MODSIM_OPENGL_LIBRARY})

  add_executable(modsim_gui main.cc)
  target_link_libraries(modsim_gui PRIVATE gui_core imgui_backends
                                           modsim_warnings)
  if(WIN32)
    set_target_properties(modsim_gui PROPERTIES WIN32_EXECUTABLE TRUE)
    if(MSVC)
      target_link_options(modsim_gui PRIVATE /ENTRY:mainCRTStartup)
    elseif(MINGW)
      target_link_options(modsim_gui PRIVATE -Wl,--subsystem,windows -static
                                             -static-libgcc
                                             -static-libstdc++)
    endif()
  endif()
endif()
