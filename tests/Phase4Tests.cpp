#include "TestFramework.h"
#include "../src/core/Point2D.h"
#include "../src/core/Circle.h"
#include "../src/core/Ellipse.h"
#include "../src/core/Grid.h"
#include "../src/utilities/MathUtils.h"

#include <cmath>
#include <limits>
#include <vector>

using geometry::Circle;
using geometry::Ellipse;
using geometry::Grid;
using geometry::GridIndex;
using geometry::Point2D;

static void testPointCoordinates(testfw::TestReport& report)
{
    const Point2D a(3.0, 4.0);
    const Point2D b(1.0, -2.0);

    const Point2D sum = a + b;
    const Point2D diff = a - b;
    const Point2D scaled = a * 2.5;
    const Point2D scaledLeft = 0.5 * a;

    report.record("Point2D addition", testfw::nearVal(sum.x(), 4.0) && testfw::nearVal(sum.y(), 2.0));
    report.record("Point2D subtraction", testfw::nearVal(diff.x(), 2.0) && testfw::nearVal(diff.y(), 6.0));
    report.record("Point2D scalar multiplication",
        testfw::nearVal(scaled.x(), 7.5) && testfw::nearVal(scaled.y(), 10.0) &&
        testfw::nearVal(scaledLeft.x(), 1.5) && testfw::nearVal(scaledLeft.y(), 2.0));
    report.record("Point2D dot and 2D cross",
        testfw::nearVal(a.dot(b), -5.0) && testfw::nearVal(a.cross(b), -10.0));
    report.record("Point2D norm", testfw::nearVal(a.norm(), 5.0) && testfw::nearVal(a.normSquared(), 25.0));

    const Circle c(Point2D(10.0, 20.0), 5.0);
    const Point2D p0 = c.pointAtAngle(0.0);
    const Point2D p90 = c.pointAtAngle(0.5 * math::kPi);
    report.record("Circle parameterization",
        p0.equals(Point2D(15.0, 20.0), 1e-12) && p90.equals(Point2D(10.0, 25.0), 1e-12));

    const Ellipse e(Point2D(100.0, 50.0), 20.0, 10.0, 0.5 * math::kPi);
    const Point2D ep0 = e.pointAtParameter(0.0); // rotated +90 deg -> (100, 70)
    const Point2D ep90 = e.pointAtParameter(0.5 * math::kPi); // (90, 50)
    report.record("Ellipse rotated parameterization",
        ep0.equals(Point2D(100.0, 70.0), 1e-11) && ep90.equals(Point2D(90.0, 50.0), 1e-11));
}

static void testDistanceCalculations(testfw::TestReport& report)
{
    const Point2D p1(1.0, 2.0);
    const Point2D p2(4.0, 6.0);
    report.record("Euclidean distance 3-4-5",
        testfw::nearVal(p1.distanceTo(p2), 5.0) && testfw::nearVal(p1.distanceSquaredTo(p2), 25.0));

    const Circle c(0.0, 0.0, 10.0);
    report.record("Circle signed and unsigned radial distance",
        testfw::nearVal(c.signedRadialDistance(Point2D(13.0, 0.0)), 3.0) &&
        testfw::nearVal(c.signedRadialDistance(Point2D(0.0, 7.0)), -3.0) &&
        testfw::nearVal(c.distanceToPoint(Point2D(0.0, 7.0)), 3.0));

    std::vector<Point2D> pts;
    pts.push_back(Point2D(0.0, 0.0));
    pts.push_back(Point2D(10.0, 0.0));
    pts.push_back(Point2D(10.0, 20.0));
    pts.push_back(Point2D(0.0, 20.0));
    Point2D centroid;
    const bool okCentroid = math::computeCentroid(pts, centroid);
    report.record("Centroid computation", okCentroid && centroid.equals(Point2D(5.0, 10.0), 1e-12));

    std::vector<double> vals;
    vals.push_back(3.0);
    vals.push_back(-3.0);
    vals.push_back(3.0);
    vals.push_back(-3.0);
    report.record("RMS calculation", testfw::nearVal(math::computeRMS(vals), 3.0));
}

static void testGridInitialization(testfw::TestReport& report)
{
    Grid grid;
    report.record("Default grid is 20x20 = 400 points",
        grid.rows() == 20 && grid.cols() == 20 && grid.totalPoints() == 400);
    report.record("Initial selection count is zero",
        grid.selectedCount() == 0 && grid.allCanvasPoints().size() == 400);

    bool allUnselected = true;
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.isSelected(r, c)) {
                allUnselected = false;
            }
        }
    }
    report.record("All 400 points start unselected (gray)", allUnselected);

    Grid invalidTest;
    report.record("Invalid grid dimension (<2) rejected",
        !invalidTest.configureDimensions(1, 20) && !invalidTest.configureDimensions(20, 0));
}

static void testGridCoordinateMapping(testfw::TestReport& report)
{
    Grid grid(20, 20);
    // Non-square region 600x400 at (50, 20): square cells should pick min(600, 400) = 400
    // spacing = 400 / 19, centered horizontally: originX = 50 + (600 - 400)/2 = 150, originY = 20
    const bool layoutOk = grid.configureCanvasLayout(50.0, 20.0, 600.0, 400.0, true);
    const double expectedSpacing = 400.0 / 19.0;
    report.record("Equal square grid spacing and centering",
        layoutOk &&
        testfw::nearVal(grid.spacingX(), expectedSpacing, 1e-12) &&
        testfw::nearVal(grid.spacingY(), expectedSpacing, 1e-12) &&
        testfw::nearVal(grid.originX(), 150.0, 1e-12) &&
        testfw::nearVal(grid.originY(), 20.0, 1e-12));

    // Upper-left origin check: (row=0, col=0) is top-left, (row=19, col=19) is bottom-right
    const Point2D topLeft = grid.gridToCanvas(0, 0);
    const Point2D bottomRight = grid.gridToCanvas(19, 19);
    report.record("Upper-left origin Y-down grid orientation",
        topLeft.equals(Point2D(150.0, 20.0), 1e-12) &&
        bottomRight.equals(Point2D(550.0, 420.0), 1e-12));

    // Round-trip continuous logical <-> canvas mapping
    const Point2D canvasSample = grid.logicalToCanvas(7.35, 12.8);
    const Point2D logicalBack = grid.canvasToLogical(canvasSample);
    report.record("Logical <-> Canvas continuous round-trip",
        logicalBack.equals(Point2D(7.35, 12.8), 1e-12));
}

static void testNearestPointIdentification(testfw::TestReport& report)
{
    Grid grid(20, 20);
    grid.configureCanvasLayout(10.0, 10.0, 190.0, 190.0, true);
    // Spacing is exactly 10.0; origin is (10.0, 10.0), last point is (200.0, 200.0).

    GridIndex idx;
    double dist = -1.0;

    // Exact hit at row=5, col=8 -> (90, 60)
    bool found = grid.findNearestPoint(Point2D(90.0, 60.0), idx, &dist);
    report.record("Exact grid point hit",
        found && idx == GridIndex(5, 8) && testfw::nearVal(dist, 0.0, 1e-12));

    // Off-grid point near (col=3, row=14) = (40, 150): query (43.2, 146.9)
    found = grid.findNearestPoint(Point2D(43.2, 146.9), idx, &dist);
    const double expectedDist = std::hypot(3.2, -3.1);
    report.record("Off-grid Euclidean nearest neighbor",
        found && idx == GridIndex(14, 3) && testfw::nearVal(dist, expectedDist, 1e-12));

    // Outside canvas corners clamp to boundary points
    found = grid.findNearestPoint(Point2D(-50.0, -30.0), idx, &dist);
    report.record("Outside top-left clamps to (0,0)",
        found && idx == GridIndex(0, 0) && testfw::nearVal(dist, std::hypot(60.0, 40.0), 1e-12));

    found = grid.findNearestPoint(Point2D(999.0, 888.0), idx, &dist);
    report.record("Outside bottom-right clamps to (19,19)",
        found && idx == GridIndex(19, 19));

    // Radius-constrained lookup
    report.record("Nearest within radius succeeds and rejects when outside",
        grid.findNearestPointWithinRadius(Point2D(92.0, 62.0), 3.0, idx) &&
        idx == GridIndex(5, 8) &&
        !grid.findNearestPointWithinRadius(Point2D(94.0, 64.0), 3.0, idx));

    // Toggle and clear selection
    grid.togglePoint(5, 8);
    grid.togglePoint(10, 12);
    const bool afterTwo = (grid.selectedCount() == 2 && grid.isSelected(5, 8) && grid.isSelected(10, 12));
    grid.togglePoint(5, 8);
    const bool afterUntoggle = (grid.selectedCount() == 1 && !grid.isSelected(5, 8));
    grid.clearSelection();
    report.record("Grid selection toggle and clear",
        afterTwo && afterUntoggle && grid.selectedCount() == 0);
}

static void testQRSolverAndLinearAlgebra(testfw::TestReport& report)
{
    // 1. Exact square 3x3 system
    math::Matrix A(3, 3);
    A(0, 0) = 2.0;  A(0, 1) = 1.0;  A(0, 2) = -1.0;
    A(1, 0) = -3.0; A(1, 1) = -1.0; A(1, 2) = 2.0;
    A(2, 0) = -2.0; A(2, 1) = 1.0;  A(2, 2) = 2.0;
    std::vector<double> b = { 8.0, -11.0, -3.0 }; // exact solution: (2, 3, -1)

    const math::QRResult qrExact = math::solveLeastSquaresQR(A, b);
    report.record("Householder QR exact 3x3 system",
        qrExact.success &&
        testfw::nearVal(qrExact.solution[0], 2.0, 1e-11) &&
        testfw::nearVal(qrExact.solution[1], 3.0, 1e-11) &&
        testfw::nearVal(qrExact.solution[2], -1.0, 1e-11) &&
        testfw::nearVal(qrExact.residualNorm, 0.0, 1e-11));

    // 2. Overdetermined least-squares line fit: y = 2x + 3 with symmetric perturbations
    // Points: (0, 3+d), (1, 5-d), (2, 7-d), (3, 9+d) -> exact LS line is still y = 2x + 3!
    // Wait: (0,4), (1,4), (2,6), (3,10) -> let's compute exact normal-equation answer:
    // A = [1 0; 1 1; 1 2; 1 3], b = [3; 5; 7; 9] + [1; -1; -1; 1]*0.5 = [3.5, 4.5, 6.5, 9.5]
    // sum(1)=4, sum(x)=6, sum(x^2)=14 -> [4 6; 6 14][c; m] = [24; 46] -> m = (4*46 - 6*24)/(56-36)=40/20=2, c=(24-12)/4=3
    math::Matrix Aover(4, 2);
    Aover(0, 0) = 1.0; Aover(0, 1) = 0.0;
    Aover(1, 0) = 1.0; Aover(1, 1) = 1.0;
    Aover(2, 0) = 1.0; Aover(2, 1) = 2.0;
    Aover(3, 0) = 1.0; Aover(3, 1) = 3.0;
    std::vector<double> bOver = { 3.5, 4.5, 6.5, 9.5 };

    const math::QRResult qrOver = math::solveLeastSquaresQR(Aover, bOver);
    report.record("Householder QR overdetermined 4x2 least squares",
        qrOver.success &&
        testfw::nearVal(qrOver.solution[0], 3.0, 1e-11) &&
        testfw::nearVal(qrOver.solution[1], 2.0, 1e-11) &&
        testfw::nearVal(qrOver.residualNorm, 1.0, 1e-11));

    // 3. Matrix inversion check: A * A^-1 == I
    math::Matrix Ainv;
    const bool invOk = math::invertMatrix(A, Ainv);
    const math::Matrix prod = A.multiply(Ainv);
    bool isIdentity = invOk;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double expected = (r == c) ? 1.0 : 0.0;
            if (!testfw::nearVal(prod(r, c), expected, 1e-11)) {
                isIdentity = false;
            }
        }
    }
    report.record("Matrix inversion accuracy (A * A^-1 = I)", isIdentity);

    // 4. Symmetric Jacobi eigensolver verification: A * v_i = lambda_i * v_i and V^T * V = I
    math::Matrix S(3, 3);
    S(0, 0) = 4.0; S(0, 1) = 1.0; S(0, 2) = -2.0;
    S(1, 0) = 1.0; S(1, 1) = 2.0; S(1, 2) = 0.0;
    S(2, 0) = -2.0; S(2, 1) = 0.0; S(2, 2) = 3.0;
    const math::EigenResult eig = math::solveSymmetricEigenJacobi(S);
    bool eigenValid = eig.success && eig.eigenvalues.size() == 3;
    if (eigenValid) {
        // Ascending eigenvalues check and A*v = lambda*v
        for (int k = 0; k < 3; ++k) {
            if (k > 0 && eig.eigenvalues[static_cast<size_t>(k - 1)] > eig.eigenvalues[static_cast<size_t>(k)] + 1e-12) {
                eigenValid = false;
            }
            std::vector<double> v(3);
            for (int r = 0; r < 3; ++r) {
                v[static_cast<size_t>(r)] = eig.eigenvectors(r, k);
            }
            const std::vector<double> sv = S.multiplyVector(v);
            for (int r = 0; r < 3; ++r) {
                if (!testfw::nearVal(sv[static_cast<size_t>(r)], eig.eigenvalues[static_cast<size_t>(k)] * v[static_cast<size_t>(r)], 1e-10)) {
                    eigenValid = false;
                }
            }
        }
        const math::Matrix vtv = eig.eigenvectors.transpose().multiply(eig.eigenvectors);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const double expected = (r == c) ? 1.0 : 0.0;
                if (!testfw::nearVal(vtv(r, c), expected, 1e-10)) {
                    eigenValid = false;
                }
            }
        }
    }
    report.record("Symmetric Jacobi eigensolver (A*v = lambda*v, V^T*V = I)", eigenValid);
}

static void testNumericalEdgeCases(testfw::TestReport& report)
{
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    // Non-finite point / circle / ellipse checks
    const Point2D nanPt(nanVal, 1.0);
    const Circle zeroRadiusCircle(Point2D(10.0, 10.0), 0.0);
    const Circle negRadiusCircle(Point2D(10.0, 10.0), -5.0);
    const Ellipse badEllipse(Point2D(0.0, 0.0), 5.0, 10.0, 0.0); // major < minor
    report.record("Invalid Circle and Ellipse rejection",
        !nanPt.isFinite() && !zeroRadiusCircle.isValid() && !negRadiusCircle.isValid() && !badEllipse.isValid());

    // Grid nearest-point rejects NaN/Inf
    Grid grid(20, 20);
    GridIndex dummy;
    report.record("Grid rejects NaN/Inf queries and invalid layouts",
        !grid.findNearestPoint(Point2D(nanVal, 50.0), dummy) &&
        !grid.findNearestPoint(Point2D(50.0, infVal), dummy) &&
        !grid.configureCanvasLayout(0.0, 0.0, -10.0, 100.0));

    // Rank-deficient (collinear columns) QR rejection
    math::Matrix Arank(3, 2);
    Arank(0, 0) = 1.0; Arank(0, 1) = 2.0;
    Arank(1, 0) = 2.0; Arank(1, 1) = 4.0;
    Arank(2, 0) = 3.0; Arank(2, 1) = 6.0;
    std::vector<double> bRank = { 1.0, 2.0, 3.0 };
    const math::QRResult qrRank = math::solveLeastSquaresQR(Arank, bRank);
    report.record("QR rejects rank-deficient matrix", !qrRank.success);

    // Underdetermined QR rejection
    math::Matrix Aunder(2, 3, 1.0);
    std::vector<double> bUnder = { 1.0, 2.0 };
    report.record("QR rejects underdetermined system (rows < cols)",
        !math::solveLeastSquaresQR(Aunder, bUnder).success);

    // Non-finite QR input rejection
    math::Matrix Anan(2, 2, 1.0);
    Anan(1, 1) = nanVal;
    report.record("QR rejects NaN matrix elements",
        !math::solveLeastSquaresQR(Anan, bUnder).success);

    // Singular linear system & non-symmetric Jacobi rejection
    math::Matrix singular(2, 2);
    singular(0, 0) = 1.0; singular(0, 1) = 2.0;
    singular(1, 0) = 2.0; singular(1, 1) = 4.0;
    const math::LinearSolveResult linRes = math::solveLinearSystem(singular, bUnder);

    math::Matrix nonSym(2, 2);
    nonSym(0, 0) = 1.0; nonSym(0, 1) = 5.0;
    nonSym(1, 0) = 0.0; nonSym(1, 1) = 2.0;
    const math::EigenResult eigRes = math::solveSymmetricEigenJacobi(nonSym);

    report.record("Singular linear solve and non-symmetric Jacobi rejected",
        !linRes.success && !eigRes.success);

    // Empty centroid & RMS
    Point2D emptyCentroid;
    const std::vector<Point2D> emptyPts;
    const std::vector<double> emptyVals;
    report.record("Empty centroid and RMS edge cases",
        !math::computeCentroid(emptyPts, emptyCentroid) && testfw::nearVal(math::computeRMS(emptyVals), 0.0));
}

void runPhase4Tests(testfw::TestReport& report)
{
    testPointCoordinates(report);
    testDistanceCalculations(report);
    testGridInitialization(report);
    testGridCoordinateMapping(report);
    testNearestPointIdentification(report);
    testQRSolverAndLinearAlgebra(report);
    testNumericalEdgeCases(report);
}
