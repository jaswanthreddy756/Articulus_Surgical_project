# Testing & Verification Report

## 1. Testing Environment

- **Operating System:** Microsoft Windows (x64 host running native 32-bit `Win32` binaries)
- **Compiler & Toolset:** MSVC `v143` (`cl.exe` Version `19.44.35230 for x86`), Visual Studio 2022 Build Tools `17.14.46`
- **Windows SDK:** `10.0.26100.0`
- **Build System:** MSBuild `17.14.60.43110`
- **Configurations Tested:** `Debug|Win32` and `Release|Win32` (`/W4`)
- **Test Harness:** `AssignmentTests.exe` (100% independent of OpenGL/GLUT)

---

## 2. Automated Test Suite Summary

| Suite | File | Test Count | Debug Result | Release Result |
| :--- | :--- | :---: | :---: | :---: |
| Core Geometry, Grid & MathUtils | `tests/Phase4Tests.cpp` | 35 | 35 / 35 PASS | 35 / 35 PASS |
| Problem 1: Circle Rasterization | `tests/CircleRasterizerTests.cpp` | 10 | 10 / 10 PASS | 10 / 10 PASS |
| Problem 2: Best-Fit Circle | `tests/CircleFitterTests.cpp` | 10 | 10 / 10 PASS | 10 / 10 PASS |
| Extra Credit: Best-Fit Ellipse | `tests/EllipseFitterTests.cpp` | 11 | 11 / 11 PASS | 11 / 11 PASS |
| Cross-Module Integration | `tests/IntegrationTests.cpp` | 3 | 3 / 3 PASS | 3 / 3 PASS |
| **Total** | **`AssignmentTests.exe`** | **69** | **69 / 69 PASS** | **69 / 69 PASS** |

---

## 3. Core Geometry, Grid & Linear Algebra Results (35 Tests)

- `Point2D` arithmetic, dot, 2D cross, norm, Euclidean distance (`3-4-5`), centroid, and RMS calculations.
- `Circle` and rotated `Ellipse` parameterization and radial distance sign/magnitude.
- `Grid` 20×20 = 400 initial gray point verification, square-cell layout centering, upper-left Y-down orientation, continuous logical <-> canvas round-trip, exact/off-grid/clamped Euclidean nearest-point lookup, radius-limited hit testing, toggle/clear state.
- `MathUtils` Householder QR (`3x3` exact and `4x2` overdetermined least squares), `invertMatrix` ($A A^{-1} = I$), symmetric Jacobi eigensolver ($A v = \lambda v$, $V^T V = I$).
- Edge cases: `NaN`/`Inf` rejection, invalid Circle/Ellipse dimensions, rank-deficient/underdetermined QR rejection, singular linear system and non-symmetric Jacobi rejection, empty centroid/RMS handling.

---

## 4. Problem 1: Circle Rasterization Results (10 Tests)

- Small (`r = 12`), very small (`r = 1.5` mapping to single point `(9, 9)` with un-snapped center `(102.3, 101.8)`), medium non-grid-aligned (`(103.4, 97.2), r = 45`), and large (`r = 85`) circles.
- Grid-aligned analytical check (`(100, 100), r = 30`, spacing `10`): verified exact Voronoi extrema `innerRadius = 20*sqrt(2)` and `outerRadius = 10*sqrt(13)`.
- Boundary & partly outside grid circles: verified boundary grid point capture and inner/outer radial bounds.
- Zero/tiny radius (`r = 0.0`, `r = 1e-10`) and zero-selected-points cases: verified `valid == false` with no invalid inner/outer circles created.
- Duplicate elimination and repeated draw/reset cycle verified.

---

## 5. Problem 2: Best-Fit Circle Synthetic Results (10 Tests)

| Test Case | Expected Center & Radius | Calculated Center & Radius | Center Error | Radius Error | RMS Residual | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| A. Perfect circle (24 pts) | `(250.0000, 275.0000)`, `R=110.0000` | `(250.0000, 275.0000)`, `R=110.0000` | `0.0000` | `0.0000` | `0.0000` | PASS |
| B. Incomplete 110° arc (12 pts) | `(180.0000, 220.0000)`, `R=95.0000` | `(180.0000, 220.0000)`, `R=95.0000` | `0.0000` | `0.0000` | `0.0000` | PASS |
| C. Noisy circle (±1.2 px, 40 pts) | `(310.0000, 290.0000)`, `R=125.0000` | `(309.9843, 290.0027)`, `R=124.9921` | `0.0159` | `0.0079` | `0.8360` | PASS |
| D. Small-radius circle | `(42.5000, 67.2500)`, `R=3.5000` | `(42.5000, 67.2500)`, `R=3.5000` | `0.0000` | `0.0000` | `0.0000` | PASS |
| E. Large-radius partial arc | `(-400.0000, 1100.0000)`, `R=1500.0000` | `(-400.0000, 1100.0000)`, `R=1500.0000` | `0.0000` | `0.0000` | `0.0000` | PASS |
| F. Non-origin noisy arc | `(412.7500, 338.6000)`, `R=88.4000` | `(412.7770, 338.5719)`, `R=88.4298` | `0.0390` | `0.0298` | `0.2397` | PASS |
| G. 3 non-collinear points | `(100.0000, 100.0000)`, `R=50.0000` | `(100.0000, 100.0000)`, `R=50.0000` | `0.0000` | `0.0000` | `0.0000` | PASS |
| H. Collinear (horiz & diag) | Rejected | Rejected (`Selected points are collinear`) | — | — | — | PASS |
| I. Nearly collinear (`1e-6`) | Rejected | Rejected (`Points are nearly collinear`) | — | — | — | PASS |
| J. Insufficient / duplicate-only | Rejected (`0, 1, 2, 2+2 dup`) | Rejected cleanly | — | — | — | PASS |

---

## 6. Extra Credit: Best-Fit Ellipse Synthetic Results (11 Tests)

| Test Case | Expected Center | Calc Center | Center Err | Exp / Calc Major | Exp / Calc Minor | Exp / Calc Rot | Rot Err | RMS | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| A. Axis-aligned | `(250.000, 260.000)` | `(250.000, 260.000)` | `0.000` | `240.000 / 240.000` | `130.000 / 130.000` | `0.000° / -0.000°` | `0.000°` | `0.000` | PASS |
| B. Rotated 37° | `(300.000, 280.000)` | `(300.000, 280.000)` | `0.000` | `280.000 / 280.000` | `110.000 / 110.000` | `37.000° / 37.000°` | `0.000°` | `0.000` | PASS |
| C. Noisy ±1.0 px | `(275.000, 295.000)` | `(274.991, 295.016)` | `0.018` | `270.000 / 269.952` | `150.000 / 150.012` | `-52.000° / -51.994°` | `0.006°` | `0.697` | PASS |
| D. Incomplete 140° arc | `(220.000, 240.000)` | `(220.000, 240.000)` | `0.000` | `260.000 / 260.000` | `140.000 / 140.000` | `24.000° / 24.000°` | `0.000°` | `0.000` | PASS |
| E. Non-origin center | `(465.400, 382.700)` | `(465.400, 382.700)` | `0.000` | `196.000 / 196.000` | `92.000 / 92.000` | `-28.500° / -28.500°` | `0.000°` | `0.000` | PASS |
| F. Elongated (8:1) | `(310.000, 290.000)` | `(310.000, 290.000)` | `0.000` | `320.000 / 320.000` | `40.000 / 40.000` | `63.000° / 63.000°` | `0.000°` | `0.000` | PASS |
| G. Near-circular | `(250.000, 250.000)` | `(250.000, 250.000)` | `0.000` | `200.000 / 200.000` | `197.000 / 197.000` | `41.000° / 41.000°` | `0.000°` | `0.000` | PASS |
| H. Insufficient (<5) | Rejected | Rejected | — | — | — | — | — | — | PASS |
| I. Collinear (6 pts) | Rejected | Rejected | — | — | — | — | — | — | PASS |
| J. Duplicate (<5 uniq) | Rejected | Rejected | — | — | — | — | — | — | PASS |
| K. NaN/Lines/Hyperbola | Rejected | Rejected | — | — | — | — | — | — | PASS |

---

## 7. Integration & GUI Runtime Verification

- **Cross-Module Integration (`IntegrationTests.cpp`, 3 tests):** Verified rasterizing `(305.5, 294.2), r=148` onto the 20×20 grid and recovering both `CircleFitter` and `EllipseFitter` solutions from the discrete grid selections, plus clean rejection after `Grid::clearSelection()`.
- **GUI Runtime Verification (`Release\Assignment.exe`):**
  - Verified `glut32.dll`, `OPENGL32.dll`, `GLU32.dll` load in `Win32` (`x86`) processes.
  - Verified Mode 1 click, drag preview, release rasterization, thick blue original circle, thin red inner/outer circles, and automatic reset on second circle.
  - Verified Mode 2 point toggling, deselection, `G` circle fit, `E` ellipse fit, coexistence on same point set, `C` clear/reset, collinear/insufficient error messages, `'1'`/`'2'` mode switching with clean state reset, and `ESC` clean exit (`ExitCode = 0`).
