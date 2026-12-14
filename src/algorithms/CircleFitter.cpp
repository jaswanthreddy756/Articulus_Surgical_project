#include "CircleFitter.h"
#include "../utilities/MathUtils.h"
#include <algorithm>
#include <cmath>

namespace algorithms {

namespace {

void computeResidualStats(
    const std::vector<geometry::Point2D>& points,
    const geometry::Circle& circle,
    double& outMeanAbs,
    double& outRms,
    double& outMaxAbs)
{
    if (points.empty()) {
        outMeanAbs = 0.0;
        outRms = 0.0;
        outMaxAbs = 0.0;
        return;
    }

    double sumAbs = 0.0;
    double sumSq = 0.0;
    double maxAbs = 0.0;
    for (size_t i = 0; i < points.size(); ++i) {
        const double r = std::abs(circle.signedRadialDistance(points[i]));
        sumAbs += r;
        sumSq += r * r;
        if (r > maxAbs) {
            maxAbs = r;
        }
    }

    const double invN = 1.0 / static_cast<double>(points.size());
    outMeanAbs = sumAbs * invN;
    outRms = std::sqrt(sumSq * invN);
    outMaxAbs = maxAbs;
}

double computeObjectiveSumSq(
    const std::vector<geometry::Point2D>& normPts,
    double cx,
    double cy,
    double r,
    std::vector<double>& outResiduals)
{
    const size_t n = normPts.size();
    outResiduals.resize(n);
    double sumSq = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double dx = normPts[i].x() - cx;
        const double dy = normPts[i].y() - cy;
        const double dist = std::hypot(dx, dy);
        const double err = dist - r;
        outResiduals[i] = err;
        sumSq += err * err;
    }
    return sumSq;
}

} // namespace

CircleFitResult CircleFitter::fit(
    const std::vector<geometry::Point2D>& points,
    const CircleFitOptions& options)
{
    CircleFitResult result;
    result.inputPointCount = static_cast<int>(points.size());

    // Step 1: Input validation & deduplication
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

    if (uniquePts.size() < 3) {
        result.statusMessage = "Need at least 3 distinct points (have " +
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

    // Step 3: Algebraic least-squares system in normalized centered coordinates:
    //   (nu - a)^2 + (nv - b)^2 = r^2
    //   nu^2 + nv^2 = (2a)*nu + (2b)*nv + (r^2 - a^2 - b^2)
    // Solve A * beta = y via Householder QR.
    const int m = static_cast<int>(n);
    math::Matrix A(m, 3);
    std::vector<double> y(n);
    for (int i = 0; i < m; ++i) {
        const double nu = normPts[static_cast<size_t>(i)].x();
        const double nv = normPts[static_cast<size_t>(i)].y();
        A(i, 0) = nu;
        A(i, 1) = nv;
        A(i, 2) = 1.0;
        y[static_cast<size_t>(i)] = nu * nu + nv * nv;
    }

    const math::QRResult qrRes = math::solveLeastSquaresQR(A, y, 1e-11);
    if (!qrRes.success || qrRes.solution.size() != 3) {
        result.statusMessage = "Algebraic QR solver failed (" + qrRes.message + ").";
        return result;
    }

    // Step 4: Recover initial normalized parameters
    double cxNorm = 0.5 * qrRes.solution[0];
    double cyNorm = 0.5 * qrRes.solution[1];
    const double rSqNorm = qrRes.solution[2] + cxNorm * cxNorm + cyNorm * cyNorm;
    if (!std::isfinite(rSqNorm) || rSqNorm <= 0.0) {
        result.statusMessage = "Algebraic fit yielded non-positive radius squared.";
        return result;
    }
    double rNorm = std::sqrt(rSqNorm);

    const geometry::Circle algebraicCircle(
        centroid.x() + scale * cxNorm,
        centroid.y() + scale * cyNorm,
        scale * rNorm);
    result.initialAlgebraicCircle = algebraicCircle;

    if (!algebraicCircle.isValid(options.minAllowedRadius) ||
        algebraicCircle.radius() > options.maxAllowedRadius) {
        result.statusMessage = "Fitted radius out of valid range (ill-conditioned input).";
        return result;
    }

    // Step 5: Geometric refinement via Levenberg-Marquardt (QR-solved damped Gauss-Newton)
    // Minimizing sum_i (sqrt((nu_i - cx)^2 + (nv_i - cy)^2) - r)^2
    if (options.enableGeometricRefinement && n > 3) {
        std::vector<double> residuals;
        double currentObj = computeObjectiveSumSq(normPts, cxNorm, cyNorm, rNorm, residuals);
        double lambda = 1e-3;
        int iters = 0;

        for (int iter = 0; iter < options.maxIterations; ++iter) {
            ++iters;
            math::Matrix Jaug(m + 3, 3, 0.0);
            std::vector<double> rhsAug(static_cast<size_t>(m + 3), 0.0);
            bool singularPoint = false;

            for (int i = 0; i < m; ++i) {
                const double dx = normPts[static_cast<size_t>(i)].x() - cxNorm;
                const double dy = normPts[static_cast<size_t>(i)].y() - cyNorm;
                const double dist = std::hypot(dx, dy);
                if (dist <= 1e-12) {
                    singularPoint = true;
                    break;
                }
                Jaug(i, 0) = -dx / dist;
                Jaug(i, 1) = -dy / dist;
                Jaug(i, 2) = -1.0;
                rhsAug[static_cast<size_t>(i)] = -residuals[static_cast<size_t>(i)];
            }
            if (singularPoint) {
                break;
            }

            const double sqrtLambda = std::sqrt(lambda);
            Jaug(m + 0, 0) = sqrtLambda;
            Jaug(m + 1, 1) = sqrtLambda;
            Jaug(m + 2, 2) = sqrtLambda;

            const math::QRResult stepQR = math::solveLeastSquaresQR(Jaug, rhsAug, 1e-12);
            if (!stepQR.success || stepQR.solution.size() != 3) {
                lambda *= 10.0;
                if (lambda > 1e8) {
                    break;
                }
                continue;
            }

            const double candCx = cxNorm + stepQR.solution[0];
            const double candCy = cyNorm + stepQR.solution[1];
            const double candR = rNorm + stepQR.solution[2];
            const double stepNorm = std::sqrt(
                stepQR.solution[0] * stepQR.solution[0] +
                stepQR.solution[1] * stepQR.solution[1] +
                stepQR.solution[2] * stepQR.solution[2]);

            if (!std::isfinite(candCx) || !std::isfinite(candCy) ||
                !std::isfinite(candR) || candR <= 1e-9) {
                lambda *= 10.0;
                if (lambda > 1e8) {
                    break;
                }
                continue;
            }

            std::vector<double> candResiduals;
            const double candObj = computeObjectiveSumSq(normPts, candCx, candCy, candR, candResiduals);
            if (candObj < currentObj) {
                const double relChange = (currentObj - candObj) / (std::max)(1.0, currentObj);
                cxNorm = candCx;
                cyNorm = candCy;
                rNorm = candR;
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

    // Recover final circle in original coordinate space
    const geometry::Circle finalCircle(
        centroid.x() + scale * cxNorm,
        centroid.y() + scale * cyNorm,
        scale * rNorm);

    // Step 7: Final validation
    if (!finalCircle.isValid(options.minAllowedRadius)) {
        result.statusMessage = "Fitted circle has invalid or non-positive radius.";
        return result;
    }
    if (finalCircle.radius() > options.maxAllowedRadius) {
        result.statusMessage = "Fitted circle radius exceeds numerical stability limit.";
        return result;
    }

    // Step 6: Compute radial residuals against original input points
    double meanAbs = 0.0;
    double rms = 0.0;
    double maxAbs = 0.0;
    computeResidualStats(points, finalCircle, meanAbs, rms, maxAbs);

    if (!std::isfinite(meanAbs) || !std::isfinite(rms) || !std::isfinite(maxAbs)) {
        result.statusMessage = "Non-finite residual detected.";
        return result;
    }

    result.valid = true;
    result.circle = finalCircle;
    result.meanAbsResidual = meanAbs;
    result.rmsResidual = rms;
    result.maxAbsResidual = maxAbs;
    result.statusMessage = "Valid circle fit (" + std::to_string(uniquePts.size()) + " pts)";
    return result;
}

} // namespace algorithms
