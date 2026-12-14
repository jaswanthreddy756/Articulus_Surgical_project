# Project Analysis — C++ Software Engineer Assignment

## 1. Existing Architecture

The original skeleton is a Visual Studio 2013 (`PlatformToolset v120`, `ToolsVersion 12.0`) Win32 C++ console application using GLUT 3.7 and fixed-function OpenGL (`GL/gl.h`, `GL/glu.h`).

### Project Layout (Original)
- `../Assignment.sln` — Visual Studio 2013 solution referencing `Assignment/Assignment.vcxproj` (`Debug|Win32` and `Release|Win32`).
- `Assignment.vcxproj` & `Assignment.vcxproj.filters` — MSBuild project configured with Warning Level 4 (`/W4`), `GLUT_DISABLE_ATEXIT_HACK`, `Console` subsystem, and linking `glut32.lib`.
- `glut.h`, `glut32.lib`, `glut32.dll` — 32-bit (`x86`, PE machine `0x14c`) Win32 GLUT 3.7 headers and binaries.
- `Canvas.h` / `Canvas.cpp` — Abstract base window wrapper around GLUT callbacks and OpenGL 2D orthographic rendering.
- `MyCanvas.h` / `MyCanvas.cpp` — Concrete `Canvas` subclass containing stub drawing and console-logging input handlers.
- `main.cpp` — Entry point initializing GLUT, instantiating `MyCanvas` (`400x400`, `"C++ Coding Challenge"`), and entering `glutMainLoop()`.

### Coordinate System & Rendering Pipeline
- `Canvas::reshape(width, height)` configures `glViewport(0, 0, width, height)` and `gluOrtho2D(0, width, 0, height)` (OpenGL standard origin at bottom-left, Y pointing up).
- `Canvas::drawPoint` and `Canvas::drawCircle` convert from **Canvas coordinates** (origin at upper-left, X right, Y down) to OpenGL coordinates via `cy = _height - cy`, then add `+0.5f` pixel-center offsets before emitting `GL_POINTS` / `GL_LINE_LOOP`.
- `Canvas::create` enables `GL_POINT_SMOOTH`, `GL_LINE_SMOOTH`, `GL_BLEND` (`GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`), `pointSize = 10.0f`, `lineWidth = 1.3f`, and a white (`1,1,1,1`) clear color.
- `Canvas` uses a singleton pointer (`static std::unique_ptr<Canvas> _instance`) to bridge C-style GLUT callbacks (`DisplayFunc`, `ReshapeFunc`, `MouseFunc`, `KeyboardFunc`) to virtual C++ methods.

---

## 2. Existing Functionality

Currently implemented in the skeleton:
- **Window lifecycle**: `Canvas::create`, `Canvas::reshape`, `Canvas::clear`, `Canvas::swapBuffers`, `Canvas::refresh`.
- **Basic primitives**:
  - `Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)`
  - `Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)` (72-slice `GL_LINE_LOOP` with integer center and integer radius).
- **Event forwarding**:
  - `display()`
  - `onMouseButton(int button, int state, int x, int y)` (logs `GLUT_LEFT_BUTTON` press/release in `MyCanvas`).
  - `onKeyboard(unsigned char key, int x, int y)` (logs key presses and exits on `ESC = 27`).
- **Demo stub in `MyCanvas::display()`**: Draws one gray point at `(_width / 2, _height / 2)` and one dark-red circle at `(_width / 3, _height / 3)` with radius `50`.

---

## 3. Missing Functionality

1. **Mouse Dragging (`glutMotionFunc`)**: `Canvas` registers `glutMouseFunc` but does not register `glutMotionFunc` (active mouse drag) or expose a virtual `onMouseMove` / `onMouseDrag` handler needed for live radius updates in Problem 1.
2. **20x20 Grid Domain & Coordinate Separation**: No `Point2D`, `Grid`, or logical-to-canvas coordinate mapping exists to display 400 equally spaced grid points with clean margins and resize handling.
3. **Extended Drawing Primitives**:
   - Varying line widths (thick blue original circle vs. thin red inner/outer circles) and floating-point center/radius precision (existing `drawCircle` truncates to `GLint`/`GLuint`).
   - Ellipse rendering (rotated parametric curve via `GL_LINE_LOOP`).
   - Center marker crosshairs / bitmap HUD text rendering (`glutBitmapCharacter`) for displaying calculated parameters, status, and instructions.
4. **Problem 1 — Circle Rasterization**:
   - Interactive click-drag-release state machine and automatic reset on new click.
   - Adaptive circumference sampling and Euclidean nearest-neighbor mapping onto the 20x20 grid without snapping the original center to a grid point.
   - Deduplicated selected point set and inner/outer bounding circles computed from min/max radial distances to selected grid points.
5. **Problem 2 — Best-Fit Circle**:
   - Interactive grid-point toggling (gray <-> blue) via nearest-grid-point hit testing.
   - Keyboard commands (`G` to fit circle, `C` to clear/reset, `ESC` to exit).
   - Numerically stable centered least-squares circle fitting (Householder QR algebraic fit + optional Gauss-Newton/Levenberg-Marquardt geometric refinement), RMS residual calculation, and degenerate/collinear input validation.
6. **Extra Credit — Best-Fit Ellipse**:
   - Keyboard command (`E` to fit ellipse).
   - Direct least-squares conic fitting with ellipse constraint ($4ac - b^2 > 0$, generalized eigenproblem / scatter-matrix reduction) or validated nonlinear refinement, parameter extraction (center, semi-major/semi-minor axes, rotation angle, RMS error), and degeneracy rejection.
7. **Dual-Application / Mode Selection & Unit Tests**:
   - Clean separation between Application 1 (Circle Rasterization) and Application 2 (Best-Fit Circle & Ellipse), selectable via launcher/menu/CLI or separate executables.
   - Standalone, graphics-independent mathematical test suite covering normal, boundary, noisy, incomplete, collinear, and degenerate cases.

---

## 4. Implementation Strategy

1. **Preserve Skeleton & Coordinate Contract**: Keep `Canvas` intact with its upper-left origin (X right, Y down), extending it minimally (adding `glutMotionFunc` hook and helper primitives/subclasses or a dedicated `Renderer` layer that wraps `Canvas` / OpenGL calls without breaking existing `Canvas` methods).
2. **Decouple Math from OpenGL**: Implement all geometry (`Point2D`, `Circle`, `Ellipse`, `Grid`), linear algebra (`MathUtils`: Householder QR, symmetric eigensolver / Jacobi, Gaussian elimination / SVD helpers), and algorithms (`CircleRasterizer`, `CircleFitter`, `EllipseFitter`) in pure standard C++ using `double` precision with zero OpenGL/GLUT dependencies so they compile and run in headless unit tests.
3. **Application Layer**: Build `RasterizationApp` (Problem 1) and `BestFitApp` (Problem 2 + Extra Credit) implementing a common `IApplication` / `Canvas` controller interface, allowing either a clean mode selector (CLI flag + keyboard/startup switch) or separate build targets within the same maintainable codebase.
4. **Incremental Verification**: Compile and run headless math unit tests after implementing each core module, then build and visually verify both OpenGL applications.

---

## 5. Potential Technical Challenges

1. **Canvas vs. OpenGL Coordinate Inversion**: `Canvas` uses `y = 0` at top, while OpenGL `gluOrtho2D(0, width, 0, height)` uses `y = 0` at bottom, and `drawCircle`/`drawPoint` invert `cy` via `_height - cy`. Bitmap text positioning (`glRasterPos2f`), ellipse rotation angles (clockwise in screen-Y-down vs. counter-clockwise in math-Y-up), and float-precision rendering must consistently account for this convention.
2. **Integer Truncation in `Canvas::drawCircle`**: Existing `Canvas::drawCircle` takes `GLint cx, GLint cy, GLuint radius`. Since the assignment forbids snapping the original circle center to a grid point and best-fit circle centers/radii are real-valued (`double`), rendering must support sub-pixel floating-point centers and radii (while keeping `Canvas::drawCircle` backward-compatible).
3. **Nearest-Neighbor Semantics & Sampling Density in Problem 1**: If angular step $\Delta \theta$ is too large relative to grid spacing $s$, grid points near the circle can be missed; if $r$ is tiny or near zero, fewer than 1 or only 1 grid point may be selected, making inner and outer radii equal or invalid. Adaptive sampling $\Delta \theta \le \frac{s}{4r}$ (clamped to safe bounds) and rigorous handling of `0` or `1` selected points are required.
4. **Numerical Conditioning & Collinearity in Circle Fitting**: Naive Kasa algebraic fitting solves $x^2 + y^2 + Dx + Ey + F = 0$ directly; large canvas coordinates (e.g., $x,y \in [0, 600]$) worsen matrix condition numbers. Translating points to their centroid $(\bar{x}, \bar{y})$ and scaling/solving via Householder QR (plus checking the rank/condition of the $2 \times 2$ or $3 \times 3$ system) detects collinear and nearly collinear point sets reliably.
5. **Conic Validity in Ellipse Fitting**: Unconstrained conic fitting frequently yields hyperbolas or parabolas on noisy/partial arcs. Enforcing the Fitzgibbon et al. $4ac - b^2 > 0$ (direct least-squares ellipse) constraint on centroid-centered, scale-normalized coordinates guarantees a valid ellipse when non-degenerate, while rank/eigenvalue checks reject collinear, circular-degenerate, or insufficient ($< 5$ distinct) point sets.
6. **Legacy `glut.h` Quirks**: `glut.h` includes `#pragma comment(lib, ...)` (MSVC-specific), declares `extern _CRTIMP void __cdecl exit(int);` (which can conflict with modern MSVC/UCRT `<cstdlib>` unless `<cstdlib>`/`glut.h` include order or `GLUT_DISABLE_ATEXIT_HACK` is handled carefully), and relies on 32-bit `glut32.lib`/`glut32.dll`.

---

## 6. Proposed Software Architecture

```text
Assignment/
├── Assignment.sln (updated/preserved)
├── Assignment/
│   ├── Canvas.h / Canvas.cpp          (preserved skeleton + motion callback / float-safe helpers)
│   ├── MyCanvas.h / MyCanvas.cpp      (preserved/delegating to application controller)
│   ├── glut.h, glut32.lib, glut32.dll
│   ├── src/
│   │   ├── main.cpp                   (mode selection: Mode 1 or Mode 2)
│   │   ├── core/
│   │   │   ├── Point2D.h
│   │   │   ├── Circle.h
│   │   │   ├── Ellipse.h
│   │   │   └── Grid.h / Grid.cpp
│   │   ├── utilities/
│   │   │   ├── MathUtils.h / MathUtils.cpp
│   │   ├── algorithms/
│   │   │   ├── CircleRasterizer.h / CircleRasterizer.cpp
│   │   │   ├── CircleFitter.h / CircleFitter.cpp
│   │   │   └── EllipseFitter.h / EllipseFitter.cpp
│   │   ├── graphics/
│   │   │   ├── Renderer.h / Renderer.cpp
│   │   └── applications/
│   │       ├── IApplication.h
│   │       ├── RasterizationApp.h / RasterizationApp.cpp
│   │       └── BestFitApp.h / BestFitApp.cpp
│   ├── tests/
│   │   ├── TestFramework.h
│   │   ├── CircleRasterizerTests.cpp
│   │   ├── CircleFitterTests.cpp
│   │   └── EllipseFitterTests.cpp
│   └── docs/
│       ├── PROJECT_ANALYSIS.md
│       ├── ARCHITECTURE.md
│       ├── ALGORITHM_EXPLANATION.md
│       ├── TESTING.md
│       └── USER_GUIDE.md
```

---

## 7. Build Limitations & Environment Findings

Inspection of the current Windows environment revealed the following verified facts:
1. **Original Toolset Missing**: `Assignment.vcxproj` targets Visual Studio 2013 (`PlatformToolset v120`), which is not installed on this machine.
2. **No C++ Compiler or Windows SDK Installed**: System search confirmed that `cl.exe`, `g++.exe`, `clang++.exe`, `cmake.exe`, `vswhere.exe`, and `C:\Program Files (x86)\Windows Kits` are not currently present. Only `.NET Framework v4.0.30319 MSBuild.exe` exists without C++ build tools.
3. **32-Bit GLUT Binary Constraint**: Binary inspection verified `glut32.dll` has PE machine type `0x14c` (`IMAGE_FILE_MACHINE_I386`, 32-bit x86) and `glut32.lib` is a COFF import library (`!<arch>`). Any build linking the supplied `glut32.lib`/`glut32.dll` **must target 32-bit x86 (`Win32`)** — an x64 build cannot link or load 32-bit `glut32.dll`.
4. **Required Toolchain Options**:
   - **Option A (Recommended)**: Install Visual Studio 2022 Build Tools (`Microsoft.VisualStudio.2022.BuildTools`) with the C++ Desktop workload (`MSVC v143 x86/x64` + `Windows 10/11 SDK`), keeping the project in `Win32` configuration so `glut32.lib` and `glut32.dll` work natively.
   - **Option B**: Install a 32-bit (`i686`) MinGW-w64 GCC toolchain (including `opengl32`, `glu32`, and `winmm` import libraries) and link `glut32.dll` directly in 32-bit mode (`-m32`).
5. **Compatibility Note on `glut.h`**: Under modern MSVC (`v143`) or MinGW, `glut.h`'s legacy `exit(int)` declaration (`line 146`) must be checked against `<stdlib.h>`/`<cstdlib>` linkage (`_CRTIMP` / `__declspec(dllimport)` mismatch), and `glut32.dll` must sit alongside the compiled `.exe` at runtime.
