# Computational Geometry & OpenGL Circle/Ellipse Assignment

A native Windows C++ / OpenGL / GLUT engineering application implementing circle rasterization on a 20×20 discrete grid, numerically stable least-squares circle fitting, and constrained direct least-squares + geometric ellipse fitting from first principles without third-party math or geometry libraries.

---

## Assignment Objectives

1. **Problem 1 — Circle Rasterization:** Interactive click-drag-release circle specification with continuous un-snapped mouse center, adaptive parametric sampling, Euclidean nearest-neighbor grid mapping onto a 20×20 (400-point) grid, and inner/outer radial bounding circles.
2. **Problem 2 — Best-Fit Circle:** Interactive point toggling on the 20×20 grid with centroid-centered, scale-normalized algebraic least-squares fitting via Householder QR decomposition and Levenberg-Marquardt geometric refinement.
3. **Extra Credit — Best-Fit Ellipse:** Direct least-squares conic fitting enforcing $4AC - B^2 > 0$ (Halíř–Flusser / Fitzgibbon formulation via symmetric congruence eigendecomposition) followed by Levenberg-Marquardt orthogonal-distance refinement.

---

## Features

- Independent continuous canvas coordinate system (`upper-left origin`, `X` right, `Y` down) and discrete 20×20 logical grid (`400` equally spaced points).
- Smooth OpenGL/GLUT rendering with variable line widths, contrasting center crosshairs, and wrapped HUD parameter telemetry.
- Seamless mode switching between **Mode 1 (Circle Rasterization)** and **Mode 2 (Best-Fit Circle & Ellipse)** via CLI flags (`--mode=1` / `--mode=2`), keyboard (`1` / `2`), or right-click GLUT context menu.
- Comprehensive degeneracy rejection (insufficient points, duplicates, collinear/nearly collinear inputs, parabolic/hyperbolic conics, non-finite inputs, extreme radii).
- Graphics-independent `AssignmentTests.exe` mathematical verification suite.

---

## Technologies & Software Requirements

- **Language:** Standard C++ (C++14, MSVC `v143` toolset, `/W4` warning level)
- **Graphics Framework:** Win32 OpenGL (`OPENGL32.dll`), GLU (`GLU32.dll`), and supplied 32-bit GLUT 3.7 (`glut.h`, `glut32.lib`, `glut32.dll`)
- **Platform:** Windows (`Win32` / `x86` — required by the supplied 32-bit `glut32.lib` and `glut32.dll`)
- **Build System:** Visual Studio 2022 / MSBuild (`17.x`)

---

## Installation & Build Instructions

1. Ensure Visual Studio 2022 (or Visual Studio 2022 Build Tools) with **Desktop development with C++** and **Windows 10/11 SDK** is installed.
2. Open `Assignment.sln` in Visual Studio 2022, select `Debug|Win32` or `Release|Win32` (do **not** switch to `x64`, as `glut32.lib` and `glut32.dll` are 32-bit `x86` binaries), and build the solution (`Ctrl+Shift+B`).
3. Or build via MSBuild from PowerShell / Developer Command Prompt:

```powershell
MSBuild.exe Assignment.sln /p:Configuration=Release /p:Platform=Win32 /t:Rebuild
```

Post-build events automatically copy `glut32.dll` next to `Assignment.exe` in `Debug\` or `Release\`.

---

## Execution Instructions

Run the unit and integration test suite (no OpenGL window required):

```powershell
.\Release\AssignmentTests.exe
```

Run the interactive graphical application:

```powershell
.\Release\Assignment.exe            # Starts in Mode 1: Circle Rasterization
.\Release\Assignment.exe --mode=1   # Explicit Mode 1: Circle Rasterization
.\Release\Assignment.exe --mode=2   # Explicit Mode 2: Best-Fit Circle & Ellipse
```

---

## Controls

### Global Controls
| Input | Action |
| :--- | :--- |
| `1` key | Switch to Mode 1 (Circle Rasterization) |
| `2` key | Switch to Mode 2 (Best-Fit Circle & Ellipse) |
| Right Mouse Click | Open GLUT mode-selection / exit context menu |
| `ESC` key | Exit application |

### Mode 1: Circle Rasterization
| Input | Action |
| :--- | :--- |
| Left Mouse Press | Clear previous results and set exact continuous circle center |
| Left Mouse Drag | Dynamically update radius with smooth live preview circle |
| Left Mouse Release | Rasterize onto 20×20 grid; draw blue points, thick blue original circle, thin red inner/outer circles |
| `R` or `C` key | Reset grid points and clear all circles |

### Mode 2: Best-Fit Circle & Ellipse
| Input | Action |
| :--- | :--- |
| Left Mouse Click | Toggle nearest grid point (gray <-> blue) and invalidate stale fits |
| `G` key | Compute and render best-fit circle (green) and center marker |
| `E` key | Compute and render best-fit ellipse (purple) and center marker |
| `C` key | Clear all selected points and remove fitted geometry |

---

## Project Folder Structure

```text
FINAL_SUBMISSION/
├── Assignment.sln
├── Assignment.vcxproj
├── Assignment.vcxproj.filters
├── Canvas.h / Canvas.cpp
├── MyCanvas.h / MyCanvas.cpp
├── main.cpp
├── glut.h / glut32.lib / glut32.dll
├── README.md
├── BUILD_INSTRUCTIONS.txt
├── src/
│   ├── core/
│   │   ├── Point2D.h
│   │   ├── Circle.h
│   │   ├── Ellipse.h
│   │   └── Grid.h / Grid.cpp
│   ├── utilities/
│   │   └── MathUtils.h / MathUtils.cpp
│   ├── algorithms/
│   │   ├── CircleRasterizer.h / CircleRasterizer.cpp
│   │   ├── CircleFitter.h / CircleFitter.cpp
│   │   └── EllipseFitter.h / EllipseFitter.cpp
│   ├── graphics/
│   │   └── Renderer.h / Renderer.cpp
│   └── applications/
│       ├── IApplication.h
│       ├── RasterizationApp.h / RasterizationApp.cpp
│       └── BestFitApp.h / BestFitApp.cpp
├── tests/
│   ├── AssignmentTests.vcxproj
│   ├── TestFramework.h
│   ├── TestMain.cpp
│   ├── Phase4Tests.cpp
│   ├── CircleRasterizerTests.cpp
│   ├── CircleFitterTests.cpp
│   ├── EllipseFitterTests.cpp
│   └── IntegrationTests.cpp
├── docs/
│   ├── PROJECT_ANALYSIS.md
│   ├── ARCHITECTURE.md
│   ├── ALGORITHM_EXPLANATION.md
│   ├── TESTING.md
│   └── USER_GUIDE.md
└── screenshots/
```
