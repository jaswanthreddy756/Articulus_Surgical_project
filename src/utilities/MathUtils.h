#ifndef UTILITIES_MATHUTILS_H
#define UTILITIES_MATHUTILS_H

#include "../core/Point2D.h"
#include <string>
#include <vector>

namespace math {

//! Fundamental double-precision constants and tolerances.
static const double kPi = 3.14159265358979323846;
static const double kTwoPi = 2.0 * kPi;
static const double kEpsilon = 1e-12;
static const double kDefaultTolerance = 1e-9;

bool isFinite(double value);
bool nearlyEqual(double a, double b, double tolerance = kDefaultTolerance);
bool isZero(double value, double tolerance = kEpsilon);
double clamp(double value, double minVal, double maxVal);
double degreesToRadians(double degrees);
double radiansToDegrees(double radians);
double normalizeAngleZeroToTwoPi(double radians);
double normalizeAngleHalfPi(double radians);

//! Geometric point-set statistics and conditioning helpers.
bool computeCentroid(const std::vector<geometry::Point2D>& points, geometry::Point2D& outCentroid);
double computeRMS(const std::vector<double>& values);

//! Removes duplicate points whose Euclidean separation is <= tolerance.
std::vector<geometry::Point2D> deduplicatePoints(
    const std::vector<geometry::Point2D>& points,
    double tolerance = kDefaultTolerance);

struct NormalizedPointCloud
{
    bool valid;
    geometry::Point2D centroid;
    double rmsScale;
    double aspectRatio; // sqrt(lambda_min / lambda_max) of 2x2 covariance
    std::vector<geometry::Point2D> normalizedPoints;
    std::string message;

    NormalizedPointCloud()
        : valid(false)
        , rmsScale(0.0)
        , aspectRatio(0.0)
    {}
};

//! Translates unique points to their centroid, scales by RMS spread, and checks
//! for collinear or nearly-collinear point distributions via 2x2 covariance PCA.
NormalizedPointCloud normalizeAndCheckPointCloud(
    const std::vector<geometry::Point2D>& uniquePoints,
    double nearCollinearAspectTol = 1e-4);

//! Row-major dense matrix in double precision for numerical linear algebra.
class Matrix
{
public:
    Matrix();
    Matrix(int rows, int cols, double initialValue = 0.0);

    static Matrix identity(int n);

    int rows() const { return _rows; }
    int cols() const { return _cols; }
    bool isEmpty() const { return _rows == 0 || _cols == 0; }
    bool isSquare() const { return _rows > 0 && _rows == _cols; }
    bool isFinite() const;

    double operator()(int row, int col) const;
    double& operator()(int row, int col);

    Matrix transpose() const;
    Matrix multiply(const Matrix& rhs) const;
    std::vector<double> multiplyVector(const std::vector<double>& vec) const;

    double frobeniusNorm() const;
    double maxAbsElement() const;

private:
    int _rows;
    int _cols;
    std::vector<double> _data;
};

struct QRResult
{
    bool success;
    std::vector<double> solution;
    double residualNorm;
    double conditionEstimate;
    int rank;
    std::string message;

    QRResult()
        : success(false)
        , residualNorm(0.0)
        , conditionEstimate(0.0)
        , rank(0)
    {}
};

struct LinearSolveResult
{
    bool success;
    std::vector<double> solution;
    std::string message;

    LinearSolveResult() : success(false) {}
};

struct EigenResult
{
    bool success;
    std::vector<double> eigenvalues; // Sorted ascending
    Matrix eigenvectors;             // Columns correspond to eigenvalues
    int sweepsUsed;
    std::string message;

    EigenResult() : success(false), sweepsUsed(0) {}
};

//! Solves min ||A * x - b||_2 via Householder QR decomposition.
//! Supports overdetermined (m >= n) and square (m == n) systems with rank/conditioning checks.
QRResult solveLeastSquaresQR(
    const Matrix& A,
    const std::vector<double>& b,
    double rankTolerance = 1e-10);

//! Solves A * x = b for a square n x n matrix using Gaussian elimination with partial pivoting.
LinearSolveResult solveLinearSystem(
    const Matrix& A,
    const std::vector<double>& b,
    double pivotTolerance = 1e-12);

//! Computes inverse of a square n x n matrix via Gauss-Jordan with partial pivoting.
bool invertMatrix(const Matrix& A, Matrix& outInverse, double pivotTolerance = 1e-12);

//! Computes all eigenvalues (sorted ascending) and orthonormal eigenvectors of a real
//! symmetric matrix using cyclic Jacobi rotations.
EigenResult solveSymmetricEigenJacobi(
    const Matrix& A,
    int maxSweeps = 100,
    double tolerance = 1e-12);

} // namespace math

#endif // UTILITIES_MATHUTILS_H
