#include "EllipseFitter.h"
#include "../utilities/MathUtils.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace algorithms {

namespace {

//! Exact orthogonal distance from 2D point (u, v) in first quadrant (u >= 0, v >= 0)
//! to axis-aligned ellipse (x/a)^2 + (y/b)^2 = 1 with a >= b > 0 (Eberly method).
double distancePointEllipseFirstQuadrant(double a, double b, double u, double v)
{
    if (v == 0.0) {
        return std::abs(u - a);
    }
    if (u == 0.0) {
        return std::abs(v - b);
    }

    const double a2 = a * a;
    const double b2 = b * b;
    const double z0 = u / a;
    const double z1 = v / b;
    const double g = z0 * z0 + z1 * z1 - 1.0;

    if (std::abs(g) <= 1e-14) {
        return 0.0;
    }

    // Solve F(s) = (a*u / (s + a^2))^2 + (b*v / (s + b^2))^2 - 1 = 0 for s > -b^2
    const double r0 = (a2 / b2);
    const double n0 = r0 * z0;
    const double n1 = z1;

    double s0 = z1 - 1.0;
    double s1 = (g < 0.0) ? 0.0 : (std::hypot(n0, n1) - 1.0);
    double s = 0.0;

    // Normalize into dimensionless parameter t = s / b^2:
    // ((r0 * z0) / (t + r0))^2 + (z1 / (t + 1))^2 - 1 = 0, t > -1
    for (int iter = 0; iter < 80; ++iter) {
        s = 0.5 * (s0 + s1);
        if (s == s0 || s == s1) {
            break;
        }
        const double ratio0 = n0 / (s + r0);
        const double ratio1 = n1 / (s + 1.0);
        const double val = ratio0 * ratio0 + ratio1 * ratio1 - 1.0;
        if (std::abs(val) <= 1e-14) {
            break;
        }
        if (val > 0.0) {
            s0 = s;
        } else {
            s1 = s;
        }
    }

    const double xClosest = (r0 * u) / (s + r0);
    const double yClosest = v / (s + 1.0);
    return std::hypot(xClosest - u, yClosest - v);
}

//! Signed orthogonal residual (positive outside, negative inside).
double signedOrthogonalDistance(
    const geometry::Point2D& p,
    double cx,
    double cy,
    double a,
    double b,
    double theta)
{
    const double dx = p.x() - cx;
    const double dy = p.y() - cy;
    const double cosR = std::cos(theta);
    const double sinR = std::sin(theta);

    const double localU = dx * cosR + dy * sinR;
    const double localV = -dx * sinR + dy * cosR;

    const double mag = distancePointEllipseFirstQuadrant(a, b, std::abs(localU), std::abs(localV));
    const double insideVal = (localU * localU) / (a * a) + (localV * localV) / (b * b) - 1.0;
    return (insideVal >= 0.0) ? mag : -mag;
}

bool extractEllipseFromNormalizedConic(
    const double coeffs[6],
    geometry::Point2D& outNormCenter,
    double& outNormA,
    double& outNormB,
    double& outTheta,
    std::string& outError)
{
    double A = coeffs[0];
    double B = coeffs[1];
    double C = coeffs[2];
    double D = coeffs[3];
    double E = coeffs[4];
    double F = coeffs[5];

    const double disc = 4.0 * A * C - B * B;
    if (!std::isfinite(disc) || disc <= 1e-12) {
        outError = "Conic does not satisfy ellipse constraint (4AC - B^2 > 0).";
        return false;
    }

    if (A < 0.0) {
        A = -A; B = -B; C = -C;
        D = -D; E = -E; F = -F;
    }

    const double cx = (B * E - 2.0 * C * D) / disc;
    const double cy = (B * D - 2.0 * A * E) / disc;
    if (!std::isfinite(cx) || !std::isfinite(cy)) {
        outError = "Non-finite ellipse center extracted.";
        return false;
    }

    const double fc = A * cx * cx + B * cx * cy + C * cy * cy + D * cx + E * cy + F;
    const double rhs = -fc;
    if (!std::isfinite(rhs) || rhs <= 1e-14) {
        outError = "Conic represents an imaginary or degenerate point ellipse.";
        return false;
    }

    const double trace = A + C;
    const double diff = A - C;
    const double rad = std::hypot(diff, B);
    const double lambdaMin = 0.5 * (trace - rad);
    const double lambdaMax = 0.5 * (trace + rad);

    if (!std::isfinite(lambdaMin) || !std::isfinite(lambdaMax) ||
        lambdaMin <= 1e-14 || lambdaMax <= 1e-14) {
        outError = "Non-positive quadratic eigenvalues in ellipse extraction.";
        return false;
    }

    const double semiMajor = std::sqrt(rhs / lambdaMin);
    const double semiMinor = std::sqrt(rhs / lambdaMax);
    if (!std::isfinite(semiMajor) || !std::isfinite(semiMinor) ||
        semiMajor <= 0.0 || semiMinor <= 0.0) {
        outError = "Invalid semi-axis lengths calculated.";
        return false;
    }

    double theta = 0.0;
    const double quadScale = std::abs(A) + std::abs(C);
    if (std::abs(B) > 1e-12 * quadScale || std::abs(diff) > 1e-12 * quadScale) {
        theta = 0.5 * std::atan2(-B, C - A);
    }
    theta = math::normalizeAngleHalfPi(theta);

    outNormCenter.set(cx, cy);
    outNormA = semiMajor;
    outNormB = semiMinor;
    outTheta = theta;
    return true;
}

double computeOrthogonalResiduals(
    const std::vector<geometry::Point2D>& pts,
    double cx,
    double cy,
    double a,
    double b,
    double theta,
    std::vector<double>& outSignedResiduals)
{
    const size_t n = pts.size();
    outSignedResiduals.resize(n);
    double sumSq = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double r = signedOrthogonalDistance(pts[i], cx, cy, a, b, theta);
        outSignedResiduals[i] = r;
        sumSq += r * r;
    }
    return sumSq;
}

} // namespace

double EllipseFitter::orthogonalDistanceToEllipse(
    const geometry::Point2D& p,
    const geometry::Ellipse& ellipse)
{
    if (!p.isFinite() || !ellipse.isValid()) {
        return 0.0;
    }
    return std::abs(signedOrthogonalDistance(
        p,
        ellipse.cx(),
        ellipse.cy(),
        ellipse.semiMajor(),
        ellipse.semiMinor(),
        ellipse.rotationRad()));
}

EllipseFitResult EllipseFitter::fit(
    const std::vector<geometry::Point2D>& points,
    const EllipseFitOptions& options)
{
    EllipseFitResult result;
    result.inputPointCount = static_cast<int>(points.size());

    // Step 1: Validate and deduplicate input points
    if (points.empty()) {
        result.statusMessage = "No points selected.";
        return result;
    }

    for (size_t i = 0; i < points.size(); ++i) {
        if (!points[i].isFinite()) {
            result.statusMessage = "Input contains non-finite coordinates.";
            return result;
        }
    }

    const std::vector<geometry::Point2D> uniquePts =
        math::deduplicatePoints(points, options.duplicateTolerance);
    result.uniquePointCount = static_cast<int>(uniquePts.size());

    if (uniquePts.size() < 5) {
        result.statusMessage = "Need at least 5 distinct points for ellipse (have " +
            std::to_string(uniquePts.size()) + ").";
        return result;
    }

    // Step 2: Centroid translation, RMS scale normalization, and collinearity check
    const math::NormalizedPointCloud cloud =
        math::normalizeAndCheckPointCloud(uniquePts, options.collinearAspectTolerance);
    if (!cloud.valid) {
        result.statusMessage = cloud.message;
        return result;
    }

    const geometry::Point2D& centroid = cloud.centroid;
    const double scale = cloud.rmsScale;
    const std::vector<geometry::Point2D>& normPts = cloud.normalizedPoints;
    const size_t n = normPts.size();

    // Step 3: Numerically stable Halir-Flusser / Fitzgibbon Direct Least-Squares Ellipse Fit
    // D1 (n x 3) = [u^2, u*v, v^2], D2 (n x 3) = [u, v, 1]
    math::Matrix S1(3, 3, 0.0);
    math::Matrix S2(3, 3, 0.0);
    math::Matrix S3(3, 3, 0.0);

    for (size_t i = 0; i < n; ++i) {
        const double u = normPts[i].x();
        const double v = normPts[i].y();
        const double q[3] = { u * u, u * v, v * v };
        const double l[3] = { u, v, 1.0 };

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1(r, c) += q[r] * q[c];
                S2(r, c) += q[r] * l[c];
                S3(r, c) += l[r] * l[c];
            }
        }
    }

    math::Matrix S3Inv;
    if (!math::invertMatrix(S3, S3Inv, 1e-12)) {
        result.statusMessage = "Linear scatter matrix S3 is singular.";
        return result;
    }

    // T = -S3^-1 * S2^T so a2 = T * a1
    const math::Matrix T = S3Inv.multiply(S2.transpose());
    math::Matrix negT(3, 3, 0.0);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            negT(r, c) = -T(r, c);
        }
    }

    // Reduced symmetric scatter matrix M0 = S1 + S2 * (-T)
    math::Matrix M0 = S1.multiply(math::Matrix::identity(3));
    const math::Matrix S2negT = S2.multiply(negT);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            M0(r, c) = 0.5 * ((S1(r, c) + S2negT(r, c)) + (S1(c, r) + S2negT(c, r)));
        }
    }

    // Check eigenvalues of symmetric positive semi-definite M0
    const math::EigenResult m0Eig = math::solveSymmetricEigenJacobi(M0);
    if (!m0Eig.success || m0Eig.eigenvalues.size() != 3) {
        result.statusMessage = "Failed to decompose reduced scatter matrix M0.";
        return result;
    }

    const double mu0 = m0Eig.eigenvalues[0];
    const double mu1 = m0Eig.eigenvalues[1];
    const double mu2 = m0Eig.eigenvalues[2];
    if (mu2 <= 1e-14) {
        result.statusMessage = "Degenerate scatter matrix M0 (all zero eigenvalues).";
        return result;
    }

    std::vector<double> a1(3, 0.0);
    const double nullTol = 1e-12 * mu2;

    if (mu0 <= nullTol) {
        // Noise-free exact conic lies in M0's nullspace.
        // Reject if nullspace is >= 2-dimensional (e.g. parallel/intersecting lines).
        if (mu1 <= nullTol) {
            result.statusMessage = "Degenerate point configuration (rank-deficient conic space).";
            return result;
        }
        const double q0 = m0Eig.eigenvectors(0, 0);
        const double q1 = m0Eig.eigenvectors(1, 0);
        const double q2 = m0Eig.eigenvectors(2, 0);
        const double constraint = 4.0 * q0 * q2 - q1 * q1;
        if (constraint <= 1e-12 * (q0 * q0 + q1 * q1 + q2 * q2)) {
            result.statusMessage = "Exact conic through points is hyperbolic or parabolic, not an ellipse.";
            return result;
        }
        a1[0] = q0;
        a1[1] = q1;
        a1[2] = q2;
    } else {
        // M0 is strictly positive definite. Transform M0*a1 = lambda*C1*a1 into
        // symmetric eigenproblem H*y = (1/lambda)*y with H = M0^(-1/2) * C1 * M0^(-1/2).
        math::Matrix M0InvHalf(3, 3, 0.0);
        for (int k = 0; k < 3; ++k) {
            const double invSqrtMu = 1.0 / std::sqrt(m0Eig.eigenvalues[static_cast<size_t>(k)]);
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    M0InvHalf(r, c) +=
                        m0Eig.eigenvectors(r, k) * invSqrtMu * m0Eig.eigenvectors(c, k);
                }
            }
        }

        math::Matrix C1(3, 3, 0.0);
        C1(0, 2) = 2.0;
        C1(1, 1) = -1.0;
        C1(2, 0) = 2.0;

        const math::Matrix H = M0InvHalf.multiply(C1).multiply(M0InvHalf);
        const math::EigenResult hEig = math::solveSymmetricEigenJacobi(H);
        if (!hEig.success || hEig.eigenvalues.size() != 3) {
            result.statusMessage = "Failed to solve symmetric ellipse-constraint eigenproblem.";
            return result;
        }

        // Largest positive eigenvalue (sorted ascending -> index 2) minimizes algebraic error
        if (hEig.eigenvalues[2] <= 1e-14) {
            result.statusMessage = "No valid elliptic eigenvector exists.";
            return result;
        }

        std::vector<double> yMax(3);
        for (int r = 0; r < 3; ++r) {
            yMax[static_cast<size_t>(r)] = hEig.eigenvectors(r, 2);
        }
        a1 = M0InvHalf.multiplyVector(yMax);
    }

    const std::vector<double> a2 = negT.multiplyVector(a1);
    const double conicCoeffs[6] = { a1[0], a1[1], a1[2], a2[0], a2[1], a2[2] };

    // Step 4: Extract ellipse parameters in normalized space
    geometry::Point2D cxCyNorm;
    double aNorm = 0.0;
    double bNorm = 0.0;
    double theta = 0.0;
    std::string extractErr;
    if (!extractEllipseFromNormalizedConic(conicCoeffs, cxCyNorm, aNorm, bNorm, theta, extractErr)) {
        result.statusMessage = extractErr;
        return result;
    }

    const geometry::Ellipse initialEllipse(
        geometry::Point2D(centroid.x() + scale * cxCyNorm.x(), centroid.y() + scale * cxCyNorm.y()),
        scale * aNorm,
        scale * bNorm,
        theta);
    result.initialAlgebraicEllipse = initialEllipse;

    if (!initialEllipse.isValid(options.minAllowedSemiAxis) ||
        initialEllipse.semiMajor() > options.maxAllowedSemiAxis ||
        initialEllipse.semiMinor() < options.minAllowedSemiAxis) {
        result.statusMessage = "Fitted ellipse axes out of valid range (degenerate points).";
        return result;
    }

    // Step 5: Geometric refinement via Levenberg-Marquardt minimizing orthogonal distances
    double cxOpt = cxCyNorm.x();
    double cyOpt = cxCyNorm.y();
    double aOpt = aNorm;
    double bOpt = bNorm;
    double thOpt = theta;

    if (options.enableGeometricRefinement && n > 5) {
        std::vector<double> residuals;
        double currentObj = computeOrthogonalResiduals(normPts, cxOpt, cyOpt, aOpt, bOpt, thOpt, residuals);

        if (currentObj > 1e-22) {
            double lambda = 1e-3;
            const double fdStep = 1e-6;
            const int m = static_cast<int>(n);
            int iters = 0;

            for (int iter = 0; iter < options.maxIterations; ++iter) {
                ++iters;
                math::Matrix Jaug(m + 5, 5, 0.0);
                std::vector<double> rhsAug(static_cast<size_t>(m + 5), 0.0);

                const double params[5] = { cxOpt, cyOpt, aOpt, bOpt, thOpt };
                for (int pIdx = 0; pIdx < 5; ++pIdx) {
                    const double h = (pIdx == 2 || pIdx == 3)
                        ? (std::max)(1e-7, fdStep * params[pIdx])
                        : fdStep;

                    double pPlus[5] = { params[0], params[1], params[2], params[3], params[4] };
                    double pMinus[5] = { params[0], params[1], params[2], params[3], params[4] };
                    pPlus[pIdx] += h;
                    pMinus[pIdx] -= h;

                    if (pMinus[2] <= 1e-6 || pMinus[3] <= 1e-6) {
                        continue;
                    }

                    // Ensure a >= b for first-quadrant evaluation
                    const double aP = (std::max)(pPlus[2], pPlus[3]);
                    const double bP = (std::min)(pPlus[2], pPlus[3]);
                    const double tP = (pPlus[2] >= pPlus[3]) ? pPlus[4] : (pPlus[4] + 0.5 * math::kPi);

                    const double aM = (std::max)(pMinus[2], pMinus[3]);
                    const double bM = (std::min)(pMinus[2], pMinus[3]);
                    const double tM = (pMinus[2] >= pMinus[3]) ? pMinus[4] : (pMinus[4] + 0.5 * math::kPi);

                    const double invTwoH = 0.5 / h;
                    for (int i = 0; i < m; ++i) {
                        const double dPlus = signedOrthogonalDistance(normPts[static_cast<size_t>(i)], pPlus[0], pPlus[1], aP, bP, tP);
                        const double dMinus = signedOrthogonalDistance(normPts[static_cast<size_t>(i)], pMinus[0], pMinus[1], aM, bM, tM);
                        Jaug(i, pIdx) = (dPlus - dMinus) * invTwoH;
                    }
                }

                for (int i = 0; i < m; ++i) {
                    rhsAug[static_cast<size_t>(i)] = -residuals[static_cast<size_t>(i)];
                }

                const double sqrtLambda = std::sqrt(lambda);
                for (int pIdx = 0; pIdx < 5; ++pIdx) {
                    Jaug(m + pIdx, pIdx) = sqrtLambda;
                }

                const math::QRResult stepQR = math::solveLeastSquaresQR(Jaug, rhsAug, 1e-12);
                if (!stepQR.success || stepQR.solution.size() != 5) {
                    lambda *= 10.0;
                    if (lambda > 1e8) {
                        break;
                    }
                    continue;
                }

                double candCx = cxOpt + stepQR.solution[0];
                double candCy = cyOpt + stepQR.solution[1];
                double candA = aOpt + stepQR.solution[2];
                double candB = bOpt + stepQR.solution[3];
                double candTh = thOpt + stepQR.solution[4];

                const double stepNorm = std::sqrt(
                    stepQR.solution[0] * stepQR.solution[0] +
                    stepQR.solution[1] * stepQR.solution[1] +
                    stepQR.solution[2] * stepQR.solution[2] +
                    stepQR.solution[3] * stepQR.solution[3] +
                    stepQR.solution[4] * stepQR.solution[4]);

                if (!std::isfinite(candCx) || !std::isfinite(candCy) ||
                    !std::isfinite(candA) || !std::isfinite(candB) || !std::isfinite(candTh) ||
                    candA <= 1e-6 || candB <= 1e-6 ||
                    (scale * (std::max)(candA, candB)) > options.maxAllowedSemiAxis) {
                    lambda *= 10.0;
                    if (lambda > 1e8) {
                        break;
                    }
                    continue;
                }

                if (candB > candA) {
                    std::swap(candA, candB);
                    candTh += 0.5 * math::kPi;
                }
                candTh = math::normalizeAngleHalfPi(candTh);

                std::vector<double> candResiduals;
                const double candObj = computeOrthogonalResiduals(
                    normPts, candCx, candCy, candA, candB, candTh, candResiduals);

                if (candObj < currentObj) {
                    const double relChange = (currentObj - candObj) / (std::max)(1.0, currentObj);
                    cxOpt = candCx;
                    cyOpt = candCy;
                    aOpt = candA;
                    bOpt = candB;
                    thOpt = candTh;
                    currentObj = candObj;
                    residuals.swap(candResiduals);
                    lambda = (std::max)(1e-9, lambda * 0.3);
                    result.refinedGeometrically = true;

                    if (stepNorm <= options.convergenceTolerance ||
                        relChange <= options.convergenceTolerance) {
                        break;
                    }
                } else {
                    lambda *= 5.0;
                    if (lambda > 1e8 || stepNorm <= options.convergenceTolerance) {
                        break;
                    }
                }
            }
            result.iterationsUsed = iters;
        }
    }

    // Recover final ellipse in original coordinate space
    if (bOpt > aOpt) {
        std::swap(aOpt, bOpt);
        thOpt += 0.5 * math::kPi;
    }
    thOpt = math::normalizeAngleHalfPi(thOpt);

    const geometry::Ellipse finalEllipse(
        geometry::Point2D(centroid.x() + scale * cxOpt, centroid.y() + scale * cyOpt),
        scale * aOpt,
        scale * bOpt,
        thOpt);

    if (!finalEllipse.isValid(options.minAllowedSemiAxis) ||
        finalEllipse.semiMajor() > options.maxAllowedSemiAxis ||
        finalEllipse.semiMinor() < options.minAllowedSemiAxis) {
        result.statusMessage = "Fitted ellipse parameters out of valid range.";
        return result;
    }

    // Compute orthogonal residuals on all original input points
    double sumSq = 0.0;
    double maxAbs = 0.0;
    for (size_t i = 0; i < points.size(); ++i) {
        const double dist = orthogonalDistanceToEllipse(points[i], finalEllipse);
        sumSq += dist * dist;
        if (dist > maxAbs) {
            maxAbs = dist;
        }
    }
    const double rms = std::sqrt(sumSq / static_cast<double>(points.size()));

    if (!std::isfinite(rms) || !std::isfinite(maxAbs)) {
        result.statusMessage = "Non-finite residual detected.";
        return result;
    }

    result.valid = true;
    result.ellipse = finalEllipse;
    result.rmsResidual = rms;
    result.maxAbsResidual = maxAbs;
    result.statusMessage = "Valid ellipse fit (" + std::to_string(uniquePts.size()) + " pts)";
    return result;
}

} // namespace algorithms
