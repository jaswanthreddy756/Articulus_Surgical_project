# User Guide

## 1. Starting the Application

Launch `Assignment.exe` from the `Release\` or `Debug\` directory (ensuring `glut32.dll` is in the same directory or on `PATH`):

```powershell
# Default launch (starts in Mode 1: Circle Rasterization)
.\Assignment.exe

# Direct launch into Mode 1
.\Assignment.exe --mode=1

# Direct launch into Mode 2 (Best-Fit Circle & Ellipse)
.\Assignment.exe --mode=2
```

### Switching Modes at Runtime
- Press `1` to switch to **Problem 1: Circle Rasterization**.
- Press `2` to switch to **Problem 2 & Extra Credit: Best-Fit Circle & Ellipse**.
- Or **right-click** anywhere in the window to open the GLUT context menu and pick a mode or exit.
- Switching modes initializes a fresh grid state so prior geometry never carries over.

---

## 2. Using Problem 1 — Circle Rasterization

1. The window displays 400 equally spaced gray grid points (`20×20`) on a white background.
2. **Press and hold** the left mouse button anywhere on the canvas to anchor the exact continuous circle center (shown as a dark blue crosshair; it does not snap to grid points).
3. **Drag** the mouse outward to preview the circle smoothly in thick blue while watching the live center and radius in the right panel.
4. **Release** the left mouse button to rasterize:
   - Nearest-neighbor grid points turn **blue**.
   - The original user circle remains **thick blue**.
   - The inner and outer radial bounding circles are drawn in **thin red**.
   - The right panel reports `Original Center`, `Original Radius`, `Selected Grid Points`, `Inner Radius`, `Outer Radius`, and `Status`.
5. To draw a new circle, simply click and drag again (all previous selections and circles reset automatically), or press `R` / `C` to clear manually.

---

## 3. Using Problem 2 — Best-Fit Circle

1. Switch to Mode 2 (press `2` or launch with `--mode=2`).
2. **Left-click** individual grid points to toggle them between **gray** (unselected) and **blue** (selected).
3. Modifying the selection clears any outdated fitted curve until you recompute.
4. Press `G` to compute and display the **green** best-fit circle and its contrasting center marker, along with `Center X/Y`, `Radius`, `Mean Residual`, `RMS Residual`, and `Max Residual`.
5. Press `C` at any time to clear all selected points and remove fitted geometry.

---

## 4. Using Extra Credit — Best-Fit Ellipse

1. In Mode 2, select at least **5 non-collinear** grid points (forming an elliptical or elongated arc/loop).
2. Press `E` to compute and display the **purple** best-fit ellipse and its contrasting center marker, along with `Center X`, `Center Y`, `Major Axis`, `Minor Axis`, `Rotation Angle` (degrees), `RMS Residual`, and `Max Residual`.
3. You may press `G` and `E` on the same selected point set to compare the fitted circle and fitted ellipse simultaneously.
4. Press `C` to clear points and both curves, or `ESC` to exit.

---

## 5. Common Errors & Troubleshooting

| Message / Symptom | Cause & Solution |
| :--- | :--- |
| `"Zero-radius circle: drag to define a positive radius."` | Clicked and released without dragging in Mode 1. Click, drag outward, then release. |
| `"Need at least 3 distinct points..."` | Fewer than 3 unique points selected before pressing `G`. Select at least 3 non-collinear points. |
| `"Need at least 5 distinct points for ellipse..."` | Fewer than 5 unique points selected before pressing `E`. Select at least 5 non-collinear points. |
| `"Selected points are collinear..."` | Selected points lie on a single straight line. Add at least one off-line point. |
| `"Exact conic through points is hyperbolic or parabolic..."` | Selected 5 points lie on a hyperbola/parabola/parallel lines rather than an ellipse. Select points curving around a closed loop. |
| Missing `glut32.dll` at launch | Copy `glut32.dll` into the same directory as `Assignment.exe`. |
