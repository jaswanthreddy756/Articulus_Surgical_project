#ifndef ALGORITHMS_ELLIPSEFITTER_H
#define ALGORITHMS_ELLIPSEFITTER_H

#include "../core/Ellipse.h"
#include "../core/Point2D.h"
#include <string>
#include <vector>

namespace algorithms {

//! Configuration options and numerical thresholds for EllipseFitter.
struct EllipseFitOptions
{
    double duplicateTolerance;
    double collinearAspectTolerance;
    double minAllowedSemiAxis;
    double maxAllowedSemiAxis;
    bool enableGeometricRefinement;
    int maxIterations;
    double convergenceTolerance;

    EllipseFitOptions()
        : duplicateTolerance(1e-9)
        , collinearAspectTolerance(1e-4)
        , minAllowedSemiAxis(1e-4)
        , maxAllowedSemiAxis(50000.0)
        , enableGeometricRefinement(true)
        , maxIterations(40)
        , convergenceTolerance(1e-10)
    {}
};

//! Output and diagnostics from direct least-squares + geometric ellipse fitting.
struct EllipseFitResult
{
    bool valid;
    geometry::Ellipse ellipse;
    geometry::Ellipse initialAlgebraicEllipse;
    double rmsResidual;
    double maxAbsResidual;
    int inputPointCount;
    int uniquePointCount;
    int iterationsUsed;
    bool refinedGeometrically;
    std::string statusMessage;

    EllipseFitResult()
        : valid(false)
        , rmsResidual(0.0)
        , maxAbsResidual(0.0)
        , inputPointCount(0)
        , uniquePointCount(0)
        , iterationsUsed(0)
        , refinedGeometrically(false)
    {}
};

//! Performs centroid-normalized Halir-Flusser / Fitzgibbon direct least-squares
//! ellipse fitting enforcing 4AC - B^2 > 0, followed by Levenberg-Marquardt
//! geometric orthogonal-distance refinement.
class EllipseFitter
{
public:
    static EllipseFitResult fit(
        const std::vector<geometry::Point2D>& points,
        const EllipseFitOptions& options = EllipseFitOptions());

    //! Computes exact unsigned Euclidean orthogonal distance from point p to ellipse.
    static double orthogonalDistanceToEllipse(
        const geometry::Point2D& p,
        const geometry::Ellipse& ellipse);
};

} // namespace algorithms

#endif // ALGORITHMS_ELLIPSEFITTER_H
