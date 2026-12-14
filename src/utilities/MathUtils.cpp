#include "MathUtils.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>

namespace math {

bool isFinite(double value)
{
    return std::isfinite(value);
}

bool nearlyEqual(double a, double b, double tolerance)
{
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return false;
    }
    const double diff = std::abs(a - b);
    const double scale = (std::max)(1.0, (std::max)(std::abs(a), std::abs(b)));
    return diff <= tolerance * scale;
}

bool isZero(double value, double tolerance)
{
    return std::isfinite(value) && (std::abs(value) <= tolerance);
}

double clamp(double value, double minVal, double maxVal)
{
    return (std::max)(minVal, (std::min)(maxVal, value));
}

double degreesToRadians(double degrees)
{
    return degrees * (kPi / 180.0);
}

double radiansToDegrees(double radians)
{
    return radians * (180.0 / kPi);
}

double normalizeAngleZeroToTwoPi(double radians)
{
    double angle = std::fmod(radians, kTwoPi);
    if (angle < 0.0) {
        angle += kTwoPi;
    }
    return angle;
}

double normalizeAngleHalfPi(double radians)
{
    double angle = std::fmod(radians, kPi);
    if (angle <= -0.5 * kPi) {
        angle += kPi;
    } else if (angle > 0.5 * kPi) {
        angle -= kPi;
    }
    return angle;
}

bool computeCentroid(const std::vector<geometry::Point2D>& points, geometry::Point2D& outCentroid)
{
    if (points.empty()) {
        return false;
    }
    double sumX = 0.0;
    double sumY = 0.0;
    for (size_t i = 0; i < points.size(); ++i) {
        if (!points[i].isFinite()) {
            return false;
        }
        sumX += points[i].x();
        sumY += points[i].y();
    }
    const double invN = 1.0 / static_cast<double>(points.size());
    outCentroid.set(sumX * invN, sumY * invN);
    return true;
}

double computeRMS(const std::vector<double>& values)
{
    if (values.empty()) {
        return 0.0;
    }
    double sumSq = 0.0;
    for (size_t i = 0; i < values.size(); ++i) {
        sumSq += values[i] * values[i];
    }
    return std::sqrt(sumSq / static_cast<double>(values.size()));
}

std::vector<geometry::Point2D> deduplicatePoints(
    const std::vector<geometry::Point2D>& points,
    double tolerance)
{
    std::vector<geometry::Point2D> unique;
    unique.reserve(points.size());
    for (size_t i = 0; i < points.size(); ++i) {
        bool isDup = false;
        for (size_t j = 0; j < unique.size(); ++j) {
            if (points[i].distanceTo(unique[j]) <= tolerance) {
                isDup = true;
                break;
            }
        }
        if (!isDup) {
            unique.push_back(points[i]);
        }
    }
    return unique;
}

NormalizedPointCloud normalizeAndCheckPointCloud(
    const std::vector<geometry::Point2D>& uniquePoints,
    double nearCollinearAspectTol)
{
    NormalizedPointCloud cloud;
    if (uniquePoints.empty()) {
        cloud.message = "Point set is empty.";
        return cloud;
    }

    if (!computeCentroid(uniquePoints, cloud.centroid)) {
        cloud.message = "Failed to compute centroid.";
        return cloud;
    }

    const size_t n = uniquePoints.size();
    std::vector<geometry::Point2D> centered(n);
    double meanSq = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double u = uniquePoints[i].x() - cloud.centroid.x();
        const double v = uniquePoints[i].y() - cloud.centroid.y();
        centered[i].set(u, v);
        meanSq += u * u + v * v;
    }

    cloud.rmsScale = std::sqrt(meanSq / static_cast<double>(n));
    if (!std::isfinite(cloud.rmsScale) || cloud.rmsScale <= kEpsilon) {
        cloud.message = "Points are coincident; geometry is undefined.";
        return cloud;
    }

    cloud.normalizedPoints.resize(n);
    double sxx = 0.0;
    double syy = 0.0;
    double sxy = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double nu = centered[i].x() / cloud.rmsScale;
        const double nv = centered[i].y() / cloud.rmsScale;
        cloud.normalizedPoints[i].set(nu, nv);
        sxx += nu * nu;
        syy += nv * nv;
        sxy += nu * nv;
    }

    Matrix cov(2, 2);
    const double invN = 1.0 / static_cast<double>(n);
    cov(0, 0) = sxx * invN;
    cov(0, 1) = sxy * invN;
    cov(1, 0) = sxy * invN;
    cov(1, 1) = syy * invN;

    const EigenResult eig = solveSymmetricEigenJacobi(cov);
    if (!eig.success || eig.eigenvalues.size() != 2) {
        cloud.message = "Failed to analyze point spread conditioning.";
        return cloud;
    }

    const double lambdaMin = (std::max)(0.0, eig.eigenvalues[0]);
    const double lambdaMax = eig.eigenvalues[1];
    if (lambdaMax <= kEpsilon) {
        cloud.message = "Degenerate point distribution.";
        return cloud;
    }

    cloud.aspectRatio = std::sqrt(lambdaMin / lambdaMax);
    if (cloud.aspectRatio <= 1e-10) {
        cloud.message = "Selected points are collinear; geometry is undefined.";
        return cloud;
    }
    if (cloud.aspectRatio < nearCollinearAspectTol) {
        cloud.message = "Points are nearly collinear; fit is ill-conditioned.";
        return cloud;
    }

    cloud.valid = true;
    cloud.message = "OK";
    return cloud;
}

// -----------------------------------------------------------------------------
// Matrix implementation
// -----------------------------------------------------------------------------

Matrix::Matrix()
    : _rows(0)
    , _cols(0)
{}

Matrix::Matrix(int rows, int cols, double initialValue)
    : _rows(rows > 0 ? rows : 0)
    , _cols(cols > 0 ? cols : 0)
    , _data(static_cast<size_t>(_rows * _cols), initialValue)
{}

Matrix Matrix::identity(int n)
{
    Matrix id(n, n, 0.0);
    for (int i = 0; i < n; ++i) {
        id(i, i) = 1.0;
    }
    return id;
}

bool Matrix::isFinite() const
{
    for (size_t i = 0; i < _data.size(); ++i) {
        if (!std::isfinite(_data[i])) {
            return false;
        }
    }
    return true;
}

double Matrix::operator()(int row, int col) const
{
    assert(row >= 0 && row < _rows && col >= 0 && col < _cols);
    return _data[static_cast<size_t>(row * _cols + col)];
}

double& Matrix::operator()(int row, int col)
{
    assert(row >= 0 && row < _rows && col >= 0 && col < _cols);
    return _data[static_cast<size_t>(row * _cols + col)];
}

Matrix Matrix::transpose() const
{
    Matrix result(_cols, _rows, 0.0);
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            result(c, r) = (*this)(r, c);
        }
    }
    return result;
}

Matrix Matrix::multiply(const Matrix& rhs) const
{
    assert(_cols == rhs._rows);
    Matrix result(_rows, rhs._cols, 0.0);
    for (int r = 0; r < _rows; ++r) {
        for (int k = 0; k < _cols; ++k) {
            const double aik = (*this)(r, k);
            for (int c = 0; c < rhs._cols; ++c) {
                result(r, c) += aik * rhs(k, c);
            }
        }
    }
    return result;
}

std::vector<double> Matrix::multiplyVector(const std::vector<double>& vec) const
{
    assert(_cols == static_cast<int>(vec.size()));
    std::vector<double> result(static_cast<size_t>(_rows), 0.0);
    for (int r = 0; r < _rows; ++r) {
        double sum = 0.0;
        for (int c = 0; c < _cols; ++c) {
            sum += (*this)(r, c) * vec[static_cast<size_t>(c)];
        }
        result[static_cast<size_t>(r)] = sum;
    }
    return result;
}

double Matrix::frobeniusNorm() const
{
    double sumSq = 0.0;
    for (size_t i = 0; i < _data.size(); ++i) {
        sumSq += _data[i] * _data[i];
    }
    return std::sqrt(sumSq);
}

double Matrix::maxAbsElement() const
{
    double maxVal = 0.0;
    for (size_t i = 0; i < _data.size(); ++i) {
        const double absVal = std::abs(_data[i]);
        if (absVal > maxVal) {
            maxVal = absVal;
        }
    }
    return maxVal;
}

// -----------------------------------------------------------------------------
// Householder QR Least-Squares Solver
// -----------------------------------------------------------------------------

QRResult solveLeastSquaresQR(
    const Matrix& A,
    const std::vector<double>& b,
    double rankTolerance)
{
    QRResult result;

    const int m = A.rows();
    const int n = A.cols();
    if (m <= 0 || n <= 0) {
        result.message = "Empty matrix supplied to QR solver.";
        return result;
    }
    if (m < n) {
        result.message = "Underdetermined system (rows < cols) cannot yield a unique QR least-squares fit.";
        return result;
    }
    if (static_cast<int>(b.size()) != m) {
        result.message = "Vector size mismatch in QR solver.";
        return result;
    }
    if (!A.isFinite()) {
        result.message = "Matrix contains non-finite values.";
        return result;
    }
    for (int i = 0; i < m; ++i) {
        if (!std::isfinite(b[static_cast<size_t>(i)])) {
            result.message = "Right-hand side vector contains non-finite values.";
            return result;
        }
    }

    Matrix R = A;
    std::vector<double> qtb = b;
    const double matScale = (std::max)(1.0, A.frobeniusNorm());

    // Reduce R to upper triangular form via Householder reflections
    for (int k = 0; k < n; ++k) {
        double colNormSq = 0.0;
        for (int i = k; i < m; ++i) {
            const double val = R(i, k);
            colNormSq += val * val;
        }
        const double colNorm = std::sqrt(colNormSq);
        if (colNorm <= rankTolerance * matScale) {
            result.rank = k;
            result.message = "Matrix is rank-deficient or nearly singular.";
            return result;
        }

        const double alpha = (R(k, k) >= 0.0) ? -colNorm : colNorm;
        const double v0 = R(k, k) - alpha;

        std::vector<double> v(static_cast<size_t>(m - k), 0.0);
        v[0] = 1.0;
        double vNormSq = 1.0;
        for (int i = k + 1; i < m; ++i) {
            const double vi = R(i, k) / v0;
            v[static_cast<size_t>(i - k)] = vi;
            vNormSq += vi * vi;
        }
        const double beta = 2.0 / vNormSq;

        // Apply H_k = I - beta * v * v^T to remaining columns k..n-1
        R(k, k) = alpha;
        for (int i = k + 1; i < m; ++i) {
            R(i, k) = 0.0;
        }
        for (int j = k + 1; j < n; ++j) {
            double dot = 0.0;
            for (int i = k; i < m; ++i) {
                dot += v[static_cast<size_t>(i - k)] * R(i, j);
            }
            const double scale = beta * dot;
            for (int i = k; i < m; ++i) {
                R(i, j) -= scale * v[static_cast<size_t>(i - k)];
            }
        }

        // Apply H_k to qtb
        double dotB = 0.0;
        for (int i = k; i < m; ++i) {
            dotB += v[static_cast<size_t>(i - k)] * qtb[static_cast<size_t>(i)];
        }
        const double scaleB = beta * dotB;
        for (int i = k; i < m; ++i) {
            qtb[static_cast<size_t>(i)] -= scaleB * v[static_cast<size_t>(i - k)];
        }
    }

    // Check diagonal conditioning of R
    double maxDiag = 0.0;
    double minDiag = (std::numeric_limits<double>::max)();
    for (int k = 0; k < n; ++k) {
        const double absDiag = std::abs(R(k, k));
        if (absDiag > maxDiag) {
            maxDiag = absDiag;
        }
        if (absDiag < minDiag) {
            minDiag = absDiag;
        }
    }

    if (minDiag <= rankTolerance * maxDiag || minDiag <= kEpsilon) {
        result.message = "Ill-conditioned R factor detected in QR solver.";
        return result;
    }

    // Back-substitution on R(0:n-1, 0:n-1) * x = qtb(0:n-1)
    std::vector<double> x(static_cast<size_t>(n), 0.0);
    for (int i = n - 1; i >= 0; --i) {
        double rhs = qtb[static_cast<size_t>(i)];
        for (int j = i + 1; j < n; ++j) {
            rhs -= R(i, j) * x[static_cast<size_t>(j)];
        }
        x[static_cast<size_t>(i)] = rhs / R(i, i);
        if (!std::isfinite(x[static_cast<size_t>(i)])) {
            result.message = "Non-finite value produced during back-substitution.";
            return result;
        }
    }

    // Compute exact residual norm ||A*x - b||_2
    double resSq = 0.0;
    const std::vector<double> ax = A.multiplyVector(x);
    for (int i = 0; i < m; ++i) {
        const double diff = ax[static_cast<size_t>(i)] - b[static_cast<size_t>(i)];
        resSq += diff * diff;
    }

    result.success = true;
    result.solution = x;
    result.residualNorm = std::sqrt(resSq);
    result.conditionEstimate = maxDiag / minDiag;
    result.rank = n;
    result.message = "OK";
    return result;
}

// -----------------------------------------------------------------------------
// Gaussian Elimination with Partial Pivoting
// -----------------------------------------------------------------------------

LinearSolveResult solveLinearSystem(
    const Matrix& A,
    const std::vector<double>& b,
    double pivotTolerance)
{
    LinearSolveResult result;
    if (!A.isSquare()) {
        result.message = "Matrix must be square.";
        return result;
    }
    const int n = A.rows();
    if (static_cast<int>(b.size()) != n) {
        result.message = "Vector size mismatch.";
        return result;
    }
    if (!A.isFinite()) {
        result.message = "Matrix contains non-finite values.";
        return result;
    }

    Matrix M = A;
    std::vector<double> rhs = b;
    const double scale = (std::max)(1.0, A.maxAbsElement());

    for (int k = 0; k < n; ++k) {
        int pivotRow = k;
        double maxVal = std::abs(M(k, k));
        for (int i = k + 1; i < n; ++i) {
            const double absVal = std::abs(M(i, k));
            if (absVal > maxVal) {
                maxVal = absVal;
                pivotRow = i;
            }
        }
        if (maxVal <= pivotTolerance * scale) {
            result.message = "Singular or nearly singular matrix.";
            return result;
        }
        if (pivotRow != k) {
            for (int j = k; j < n; ++j) {
                std::swap(M(k, j), M(pivotRow, j));
            }
            std::swap(rhs[static_cast<size_t>(k)], rhs[static_cast<size_t>(pivotRow)]);
        }

        const double pivot = M(k, k);
        for (int i = k + 1; i < n; ++i) {
            const double factor = M(i, k) / pivot;
            M(i, k) = 0.0;
            for (int j = k + 1; j < n; ++j) {
                M(i, j) -= factor * M(k, j);
            }
            rhs[static_cast<size_t>(i)] -= factor * rhs[static_cast<size_t>(k)];
        }
    }

    std::vector<double> x(static_cast<size_t>(n), 0.0);
    for (int i = n - 1; i >= 0; --i) {
        double sum = rhs[static_cast<size_t>(i)];
        for (int j = i + 1; j < n; ++j) {
            sum -= M(i, j) * x[static_cast<size_t>(j)];
        }
        x[static_cast<size_t>(i)] = sum / M(i, i);
        if (!std::isfinite(x[static_cast<size_t>(i)])) {
            result.message = "Non-finite solution.";
            return result;
        }
    }

    result.success = true;
    result.solution = x;
    result.message = "OK";
    return result;
}

bool invertMatrix(const Matrix& A, Matrix& outInverse, double pivotTolerance)
{
    if (!A.isSquare() || !A.isFinite()) {
        return false;
    }
    const int n = A.rows();
    Matrix M = A;
    Matrix inv = Matrix::identity(n);
    const double scale = (std::max)(1.0, A.maxAbsElement());

    for (int k = 0; k < n; ++k) {
        int pivotRow = k;
        double maxVal = std::abs(M(k, k));
        for (int i = k + 1; i < n; ++i) {
            const double absVal = std::abs(M(i, k));
            if (absVal > maxVal) {
                maxVal = absVal;
                pivotRow = i;
            }
        }
        if (maxVal <= pivotTolerance * scale) {
            return false;
        }
        if (pivotRow != k) {
            for (int j = 0; j < n; ++j) {
                std::swap(M(k, j), M(pivotRow, j));
                std::swap(inv(k, j), inv(pivotRow, j));
            }
        }

        const double invPivot = 1.0 / M(k, k);
        for (int j = 0; j < n; ++j) {
            M(k, j) *= invPivot;
            inv(k, j) *= invPivot;
        }
        for (int i = 0; i < n; ++i) {
            if (i == k) {
                continue;
            }
            const double factor = M(i, k);
            for (int j = 0; j < n; ++j) {
                M(i, j) -= factor * M(k, j);
                inv(i, j) -= factor * inv(k, j);
            }
        }
    }

    outInverse = inv;
    return outInverse.isFinite();
}

// -----------------------------------------------------------------------------
// Symmetric Jacobi Eigensolver
// -----------------------------------------------------------------------------

EigenResult solveSymmetricEigenJacobi(
    const Matrix& A,
    int maxSweeps,
    double tolerance)
{
    EigenResult result;
    if (!A.isSquare() || !A.isFinite()) {
        result.message = "Jacobi eigensolver requires a finite square matrix.";
        return result;
    }
    const int n = A.rows();
    const double scale = (std::max)(1.0, A.frobeniusNorm());

    // Verify symmetry within tolerance and construct exact symmetric working copy
    Matrix D(n, n, 0.0);
    for (int i = 0; i < n; ++i) {
        D(i, i) = A(i, i);
        for (int j = i + 1; j < n; ++j) {
            if (std::abs(A(i, j) - A(j, i)) > 1e-8 * scale) {
                result.message = "Input matrix is not symmetric.";
                return result;
            }
            const double sym = 0.5 * (A(i, j) + A(j, i));
            D(i, j) = sym;
            D(j, i) = sym;
        }
    }

    Matrix V = Matrix::identity(n);
    bool converged = false;

    for (int sweep = 0; sweep < maxSweeps; ++sweep) {
        double maxOffDiag = 0.0;
        for (int p = 0; p < n; ++p) {
            for (int q = p + 1; q < n; ++q) {
                const double absVal = std::abs(D(p, q));
                if (absVal > maxOffDiag) {
                    maxOffDiag = absVal;
                }
            }
        }
        if (maxOffDiag <= tolerance * scale) {
            converged = true;
            result.sweepsUsed = sweep;
            break;
        }

        for (int p = 0; p < n; ++p) {
            for (int q = p + 1; q < n; ++q) {
                const double apq = D(p, q);
                if (std::abs(apq) <= tolerance * scale) {
                    continue;
                }

                const double app = D(p, p);
                const double aqq = D(q, q);
                const double tau = (aqq - app) / (2.0 * apq);
                const double t = (tau >= 0.0)
                    ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                    : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
                const double c = 1.0 / std::sqrt(1.0 + t * t);
                const double s = t * c;

                D(p, p) = app - t * apq;
                D(q, q) = aqq + t * apq;
                D(p, q) = 0.0;
                D(q, p) = 0.0;

                for (int r = 0; r < n; ++r) {
                    if (r == p || r == q) {
                        continue;
                    }
                    const double drp = D(r, p);
                    const double drq = D(r, q);
                    const double newDrp = c * drp - s * drq;
                    const double newDrq = s * drp + c * drq;
                    D(r, p) = newDrp;
                    D(p, r) = newDrp;
                    D(r, q) = newDrq;
                    D(q, r) = newDrq;
                }

                for (int r = 0; r < n; ++r) {
                    const double vrp = V(r, p);
                    const double vrq = V(r, q);
                    V(r, p) = c * vrp - s * vrq;
                    V(r, q) = s * vrp + c * vrq;
                }
            }
        }
    }

    if (!converged) {
        result.sweepsUsed = maxSweeps;
        result.message = "Jacobi eigensolver did not converge within maxSweeps.";
        return result;
    }

    // Extract and sort eigenvalues ascending along with matching eigenvector columns
    std::vector<int> order(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
        order[static_cast<size_t>(i)] = i;
    }
    std::sort(order.begin(), order.end(), [&D](int a, int b) {
        return D(a, a) < D(b, b);
    });

    std::vector<double> sortedVals(static_cast<size_t>(n));
    Matrix sortedVecs(n, n, 0.0);
    for (int c = 0; c < n; ++c) {
        const int srcCol = order[static_cast<size_t>(c)];
        sortedVals[static_cast<size_t>(c)] = D(srcCol, srcCol);
        for (int r = 0; r < n; ++r) {
            sortedVecs(r, c) = V(r, srcCol);
        }
    }

    result.success = true;
    result.eigenvalues = sortedVals;
    result.eigenvectors = sortedVecs;
    result.message = "OK";
    return result;
}

} // namespace math
