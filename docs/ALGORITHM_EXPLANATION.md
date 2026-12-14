# Mathematical & Algorithmic Explanation

---

## Problem 1: Circle Rasterization (`CircleRasterizer`)

### 1. Coordinate Systems
- **Continuous Canvas Space:** Pixel coordinates $(x, y) \in \mathbb{R}^2$ with origin at the upper-left corner, $X$ right, $Y$ down. The user-defined circle center $(c_x, c_y)$ is captured directly in continuous canvas space and is **never snapped** to a grid point.
- **Discrete Logical Grid Space:** Indices $(r, c) \in \{0,\dots,19\}^2$ mapped to canvas coordinates via:
  $$P_{r,c} = (x_0 + c \cdot s_x,\; y_0 + r \cdot s_y)$$
  with uniform square spacing $s_x = s_y = s$.

### 2. Parametric Sampling & Adaptive Density
The circumference of circle $(c_x, c_y, r)$ is parameterized by $\theta \in [0, 2\pi)$:
$$x(\theta) = c_x + r\cos\theta, \qquad y(\theta) = c_y + r\sin\theta$$
To ensure every grid Voronoi cell intersected by the circle is visited without skipping diagonal corners, the sample count $N$ enforces arc step $\Delta L = r\,\Delta\theta \le s / 8$:
$$N = \operatorname{clamp}\left(\left\lceil \frac{2\pi r}{s / 8} \right\rceil,\; 180,\; 14400\right)$$

### 3. Euclidean Nearest-Neighbor Mapping & Duplicate Elimination
Each sample $S_k = (x(\theta_k), y(\theta_k))$ maps to the grid point minimizing squared Euclidean distance:
$$(r^*, c^*) = \arg\min_{r, c} \left[(x(\theta_k) - (x_0 + c s_x))^2 + (y(\theta_k) - (y_0 + r s_y))^2\right]$$
Because the grid is Cartesian-separable, checking the clamped `floor`/`ceil` grid indices around the continuous logical coordinates $(c_{\text{cont}}, r_{\text{cont}})$ yields the exact global minimum in **$O(1)$** per sample. A 400-element boolean mask eliminates duplicate selections in **$O(1)$** per sample.

### 4. Inner and Outer Bounding Circles
Over all unique selected grid points $\mathcal{S} = \{P_1, \dots, P_M\}$ (requiring $M \ge 1$ and $r > 10^{-6}$):
$$d_i = \sqrt{(P_{i,x} - c_x)^2 + (P_{i,y} - c_y)^2}$$
$$r_{\text{inner}} = \min_{i=1\dots M} d_i, \qquad r_{\text{outer}} = \max_{i=1\dots M} d_i$$
Both inner and outer circles use the exact un-snapped center $(c_x, c_y)$.

- **Time Complexity:** $O(N + R\cdot C)$ per rasterization ($N \le 14400$, $R\cdot C = 400$).
- **Space Complexity:** $O(R\cdot C)$ for the visited mask and selected-point list.
- **Limitations:** Pure Voronoi nearest-neighbor mapping clamps circumference points extending outside the grid onto border grid points unless `maxSnapDistance > 0` is supplied; zero-radius clicks ($r \le 10^{-6}$) produce no selection.

---

## Problem 2: Best-Fit Circle (`CircleFitter`)

### 1. Conditioning & Collinearity Detection
1. Remove duplicate points within `1e-9` and verify $N \ge 3$.
2. Compute centroid $(\bar{x}, \bar{y}) = \frac{1}{N}\sum_{i=1}^N (x_i, y_i)$ and RMS spread $S = \sqrt{\frac{1}{N}\sum_{i=1}^N \left[(x_i - \bar{x})^2 + (y_i - \bar{y})^2\right]}$.
3. Normalize: $\tilde{u}_i = (x_i - \bar{x})/S$, $\tilde{v}_i = (y_i - \bar{y})/S$.
4. Diagonalize the $2 \times 2$ normalized covariance matrix via `solveSymmetricEigenJacobi`. If aspect ratio $\sqrt{\lambda_{\min}/\lambda_{\max}} < 10^{-4}$, reject as collinear or nearly collinear.

### 2. Algebraic Least Squares via Householder QR
Expanding $(\tilde{u}_i - \tilde{a})^2 + (\tilde{v}_i - \tilde{b})^2 = \tilde{r}^2$ yields:
$$\tilde{u}_i (2\tilde{a}) + \tilde{v}_i (2\tilde{b}) + (\tilde{r}^2 - \tilde{a}^2 - \tilde{b}^2) = \tilde{u}_i^2 + \tilde{v}_i^2$$
We solve the overdetermined $N \times 3$ system $A\beta \approx y$ using **Householder QR decomposition** ($Q^T A = R$, back-substitution on $R\beta = Q^T y$), avoiding normal-equation condition-number squaring. Initial estimates are:
$$\tilde{a}_0 = \frac{\beta_0}{2}, \quad \tilde{b}_0 = \frac{\beta_1}{2}, \quad \tilde{r}_0 = \sqrt{\beta_2 + \tilde{a}_0^2 + \tilde{b}_0^2}$$

### 3. Levenberg-Marquardt Geometric Refinement
For $N > 3$, we refine $(\tilde{a}, \tilde{b}, \tilde{r})$ by minimizing true geometric radial error $\sum_{i=1}^N e_i^2$ where $e_i = d_i - \tilde{r}$ and $d_i = \sqrt{(\tilde{u}_i - \tilde{a})^2 + (\tilde{v}_i - \tilde{b})^2}$. Using analytical Jacobian rows:
$$J_i = \left[-\frac{\tilde{u}_i - \tilde{a}}{d_i},\; -\frac{\tilde{v}_i - \tilde{b}}{d_i},\; -1\right]$$
each iteration solves the damped system $\begin{bmatrix} J \\ \sqrt{\lambda} I_3 \end{bmatrix}\Delta = \begin{bmatrix} -e \\ 0 \end{bmatrix}$ via Householder QR, adapts damping $\lambda$, and maps back:
$$a = \bar{x} + S\tilde{a}, \qquad b = \bar{y} + S\tilde{b}, \qquad r = S\tilde{r}$$

### 4. Residuals & Complexity
Reports mean absolute residual $\frac{1}{N}\sum |e_i|$, RMS residual $\sqrt{\frac{1}{N}\sum e_i^2}$, and $\max_i |e_i|$.
- **Time Complexity:** $O(N)$ per QR/LM iteration (with $m = N \le 400$ and fixed $3$ parameters, bounded by $\le 50$ iterations).
- **Space Complexity:** $O(N)$.
- **Limitations:** Very short arcs with near-collinear aspect ratio ($< 10^{-4}$) or fitted radius $> 50000$ px are rejected to prevent ill-conditioned radius blow-up.

---

## Extra Credit: Best-Fit Ellipse (`EllipseFitter`)

### 1. Constrained Direct Least Squares (Halíř–Flusser / Fitzgibbon)
In normalized centered coordinates $(\tilde{u}_i, \tilde{v}_i)$ (requiring $N \ge 5$ unique non-collinear points), the general conic is:
$$A\tilde{u}^2 + B\tilde{u}\tilde{v} + C\tilde{v}^2 + D\tilde{u} + E\tilde{v} + F = 0$$
with quadratic block $\mathbf{a}_1 = [A, B, C]^T$, linear block $\mathbf{a}_2 = [D, E, F]^T$, and design matrices $D_1 = [\tilde{u}^2, \tilde{u}\tilde{v}, \tilde{v}^2]$, $D_2 = [\tilde{u}, \tilde{v}, 1]$.
Eliminating $\mathbf{a}_2 = -S_3^{-1} S_2^T \mathbf{a}_1$ (where $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$) reduces the fit to minimizing $\mathbf{a}_1^T M_0 \mathbf{a}_1$ subject to the ellipse constraint:
$$\mathbf{a}_1^T C_1 \mathbf{a}_1 = 4AC - B^2 = 1, \qquad M_0 = S_1 - S_2 S_3^{-1} S_2^T, \qquad C_1 = \begin{bmatrix} 0 & 0 & 2 \\ 0 & -1 & 0 \\ 2 & 0 & 0 \end{bmatrix}$$
Using `solveSymmetricEigenJacobi(M0)`:
- If $M_0$ has a single zero eigenvalue ($\mu_0 \le 10^{-12}\mu_2 < \mu_1$), its nullvector $\mathbf{q}_0$ is tested for $4AC - B^2 > 0$ (exact noise-free ellipse vs. parabolic/hyperbolic rejection).
- When $M_0 \succ 0$, substituting $\mathbf{y} = M_0^{1/2}\mathbf{a}_1$ yields the **symmetric** standard eigenproblem:
  $$\left(M_0^{-1/2} C_1 M_0^{-1/2}\right)\mathbf{y} = \frac{1}{\lambda}\mathbf{y}$$
  solved via `solveSymmetricEigenJacobi`; the eigenvector $\mathbf{y}_{\max}$ of the largest positive eigenvalue gives $\mathbf{a}_1 = M_0^{-1/2}\mathbf{y}_{\max}$.

### 2. Parameter Extraction & Inverse Scaling
With $A > 0$ and $\delta = 4AC - B^2 > 0$:
$$\tilde{c}_x = \frac{BE - 2CD}{\delta}, \qquad \tilde{c}_y = \frac{BD - 2AE}{\delta}, \qquad F_c = A\tilde{c}_x^2 + B\tilde{c}_x\tilde{c}_y + C\tilde{c}_y^2 + D\tilde{c}_x + E\tilde{c}_y + F$$
Real ellipses require $-F_c > 0$. From quadratic eigenvalues $\lambda_1 \le \lambda_2 = \frac{A+C \mp \sqrt{(A-C)^2 + B^2}}{2}$:
$$\tilde{a} = \sqrt{\frac{-F_c}{\lambda_1}}, \qquad \tilde{b} = \sqrt{\frac{-F_c}{\lambda_2}}, \qquad \theta = \frac{1}{2}\operatorname{atan2}(-B,\; C - A) \in \left(-\frac{\pi}{2}, \frac{\pi}{2}\right]$$
Mapped back to canvas coordinates: $(c_x, c_y) = (\bar{x} + S\tilde{c}_x,\, \bar{y} + S\tilde{c}_y)$, $a = S\tilde{a}$, $b = S\tilde{b}$ (major length $2a$, minor length $2b$).

### 3. Orthogonal-Distance Levenberg-Marquardt Refinement
For $N > 5$, Levenberg-Marquardt refines $(c_x, c_y, a, b, \theta)$ by minimizing true Euclidean orthogonal distances to the ellipse boundary (computed via Eberly's first-quadrant monotone bisection), using QR-solved damped steps and rejecting invalid or diverging updates.

- **Time Complexity:** $O(N)$ per iteration (3×3 Jacobi eigensolves are constant $O(1)$, followed by $\le 40$ LM iterations of cost $O(N)$).
- **Space Complexity:** $O(N)$.
- **Limitations:** Requires $\ge 5$ non-collinear points; very short noisy arcs with hyperbola-like curvature or semi-axes exceeding `50000` px are rejected.
