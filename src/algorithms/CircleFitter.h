#ifndef ALGORITHMS_CIRCLEFITTER_H
#define ALGORITHMS_CIRCLEFITTER_H

#include "../core/Circle.h"
#include "../core/Point2D.h"
#include <string>
#include <vector>

namespace algorithms {

//! Configuration options and numerical thresholds for CircleFitter.
struct CircleFitOptions
{
    double duplicateTolerance;
    double collinearAspectTolerance; // min sqrt(lambda_min / lambda_max)
    double maxAllowedRadius;
    double minAllowedRadius;
    bool enableGeometricRefinement;
    int maxIterations;
    double convergenceTolerance;

    CircleFitOptions()
        : duplicateTolerance(1e-9)
        , collinearAspectTolerance(1e-4)
        , maxAllowedRadius(50000.0)
        , minAllowedRadius(1e-6)
        , enableGeometricRefinement(true)
        , maxIterations(50)
        , convergenceTolerance(1e-11)
    {}
};

//! Output and diagnostics from least-squares circle fitting.
struct CircleFitResult
{
    bool valid;
    geometry::Circle circle;
    geometry::Circle initialAlgebraicCircle;
    double meanAbsResidual;
    double rmsResidual;
    double maxAbsResidual;
    int inputPointCount;
    int uniquePointCount;
    int iterationsUsed;
    bool refinedGeometrically;
    std::string statusMessage;

    CircleFitResult()
        : valid(false)
        , meanAbsResidual(0.0)
        , rmsResidual(0.0)
        , maxAbsResidual(0.0)
        , inputPointCount(0)
        , uniquePointCount(0)
        , iterationsUsed(0)
        , refinedGeometrically(false)
    {}
};

//! Performs centered, scale-normalized algebraic least-squares circle fitting
//! via Householder QR decomposition, followed by Levenberg-Marquardt geometric
//! refinement minimizing radial distances.
class CircleFitter
{
public:
    static CircleFitResult fit(
        const std::vector<geometry::Point2D>& points,
        const CircleFitOptions& options = CircleFitOptions());
};

} // namespace algorithms

#endif // ALGORITHMS_CIRCLEFITTER_H
