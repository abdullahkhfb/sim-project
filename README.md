# Modelling and Simulation project

Discrete-event simulations of Problem 1 (medical clinic) and Problem 2
(electric appliance store), with a console report and a desktop GUI. Each
problem can use the tables of the project description or fully random tables
(random outcomes and probabilities) drawn from a seeded generator; tables can
also be edited by hand in the GUI.

## Download

Windows builds are attached to every
[GitHub Release](../../releases): `modsim-gui-windows-x64.exe` (the GUI, no
installation needed) or `modsim-windows-x64.zip` (GUI and console program).

To publish a release, push a version tag:

    git tag v1.0.0
    git push origin v1.0.0

The `Build and release` workflow builds with MinGW, runs the tests and uploads
the files to the release.

## Build

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build

On Windows with MSYS2 add `-G "MinGW Makefiles"` (or `-G Ninja`); the GUI
executable `modsim_gui.exe` is built by default. On other systems add
`-DMODSIM_BUILD_GUI_APP=ON` (needs GLFW's system dependencies). Dear ImGui,
ImPlot, GLFW and GoogleTest are downloaded during configuration.

## Run

- `modsim_gui`: choose the tables, press Run simulation, read the tables and
  charts, export CSV.
- `modsim_cli`: prints both reports for both table sources.
