# Software Architecture

## 1. Design Philosophy

The codebase separates **domain geometry**, **numerical linear algebra**, **computational geometry algorithms**, **OpenGL rendering**, and **interactive application state** into cohesive, decoupled layers. All mathematical algorithms reside in standard C++ with zero OpenGL/GLUT dependencies, enabling deterministic headless testing.

---

## 2. Original Skeleton Integration

- **`Canvas` (`Canvas.h`, `Canvas.cpp`):** Preserved abstract singleton base class bridging C-style GLUT callbacks (`glutDisplayFunc`, `glutReshapeFunc`, `glutKeyboardFunc`, `glutMouseFunc`, plus minimal `glutMotionFunc` extension) to virtual C++ handlers. Retains the upper-left canvas origin convention (`X` right, `Y` down), converting to OpenGL bottom-left coordinates via `cy = _height - cy`.
- **`MyCanvas` (`MyCanvas.h`, `MyCanvas.cpp`):** Concrete `Canvas` subclass that hosts a `std::unique_ptr<applications::IApplication>` and `graphics::Renderer`, detects viewport dimension changes cleanly inside `display()`, and supports runtime mode switching (`setMode(AppMode)`), creating a brand-new controller instance so no stale state leaks across modes.

---

## 3. Core Geometry & Grid (`src/core/`)

- **`Point2D`:** Double-precision 2D point/vector value class with arithmetic, dot/2D-cross products, Euclidean norm (`std::hypot`), distance, finiteness checks, and tolerance equality.
- **`Circle`:** Double-precision continuous center + radius, validity check, parametric evaluation `pointAtAngle(theta)`, and signed/unsigned radial distance.
- **`Ellipse`:** Double-precision continuous center, `semiMajor`, `semiMinor`, `rotationRad`, axis-ordering validation (`semiMajor >= semiMinor > 0`), and rotated parametric evaluation.
- **`Grid`:** Manages the 20×20 discrete logical grid (`400` points) independently of continuous pixel coordinates:
  - `configureCanvasLayout(...)` computes uniform square spacing $s_x = s_y$ centered in the grid viewport while keeping upper-left origin (`row=0` top, `col=0` left).
  - `gridToCanvas`, `logicalToCanvas`, and `canvasToLogical` provide bidirectional conversion.
  - `findNearestPoint` exploits Cartesian separability to find the global Euclidean nearest grid point in $O(1)$ time with deterministic `(row, col)` tie-breaking.

---

## 4. Numerical Utilities (`src/utilities/MathUtils`)

- Row-major dense `Matrix` class (`double` precision).
- `solveLeastSquaresQR`: Householder orthogonal reflection QR solver for overdetermined/square systems with rank-deficiency and diagonal conditioning checks.
- `solveLinearSystem` / `invertMatrix`: Gaussian / Gauss-Jordan elimination with scaled partial pivoting.
- `solveSymmetricEigenJacobi`: Cyclic Jacobi eigensolver for real symmetric matrices, returning sorted eigenvalues and orthonormal eigenvectors.
- Shared point-cloud conditioning: `deduplicatePoints` and `normalizeAndCheckPointCloud` (centroid translation, RMS spread normalization, and 2×2 covariance PCA collinearity detection).

---

## 5. Algorithms (`src/algorithms/`)

- **`CircleRasterizer`:** Stateless, OpenGL-free rasterizer implementing adaptive angular sampling, Euclidean nearest-neighbor Voronoi mapping, $O(1)$ duplicate elimination, and inner/outer bounding circle computation.
- **`CircleFitter`:** Stateless, OpenGL-free fitter implementing centroid-normalized algebraic circle fitting via Householder QR followed by Levenberg-Marquardt geometric refinement and degeneracy validation.
- **`EllipseFitter`:** Stateless, OpenGL-free fitter implementing Halíř–Flusser / Fitzgibbon constrained direct least-squares ellipse fitting ($4AC - B^2 > 0$) via symmetric congruence eigendecomposition, followed by Levenberg-Marquardt orthogonal-distance refinement.

---

## 6. Graphics & Applications (`src/graphics/`, `src/applications/`)

- **`graphics::Renderer`:** Translates canvas coordinates (`y` down) into OpenGL orthographic space (`toGlY(y) = _height - y`), drawing batched grid points, smooth multi-segment circles and ellipses, crosshairs, panels, and pixel-width-wrapped GLUT bitmap text (`drawWrappedText`).
- **`applications::IApplication`:** Abstract controller interface (`windowTitle`, `onResize`, `onRender`, `onMouseButton`, `onMouseMove`, `onKeyboard`).
- **`applications::RasterizationApp` (Mode 1):** Manages click-drag-release interaction, live circle preview, rasterization execution, reset behavior, and telemetry HUD.
- **`applications::BestFitApp` (Mode 2):** Manages single-point grid toggling, fit invalidation on selection edits, `'G'` circle fitting, `'E'` ellipse fitting, `'C'` clearing, and dual Circle/Ellipse telemetry HUD.

---

## 7. Data & Event Flow

```text
GLUT Event (Mouse / Motion / Keyboard / Reshape)
   │
   ▼
Canvas -> MyCanvas
   │
   ▼
IApplication (RasterizationApp or BestFitApp)
   ├── Updates Grid selection / drag state
   ├── Invokes CircleRasterizer / CircleFitter / EllipseFitter (double precision)
   └── Stores validated result + status
   │
   ▼
MyCanvas::display() -> clear() -> IApplication::onRender(Renderer) -> swapBuffers()
```
