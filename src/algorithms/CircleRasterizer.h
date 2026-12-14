#ifndef ALGORITHMS_CIRCLERASTERIZER_H
#define ALGORITHMS_CIRCLERASTERIZER_H

#include "../core/Circle.h"
#include "../core/Grid.h"
#include "../core/Point2D.h"
#include <string>
#include <vector>

namespace algorithms {

//! Result of nearest-neighbor circle rasterization on a 2D logical grid.
struct RasterizationResult
{
    bool valid;
    geometry::Circle originalCircle;
    std::vector<geometry::GridIndex> selectedIndices;
    std::vector<geometry::Point2D> selectedPoints;
    bool hasInnerCircle;
    bool hasOuterCircle;
    geometry::Circle innerCircle;
    geometry::Circle outerCircle;
    double innerRadius;
    double outerRadius;
    int sampleCount;
    std::string statusMessage;

    RasterizationResult()
        : valid(false)
        , hasInnerCircle(false)
        , hasOuterCircle(false)
        , innerRadius(0.0)
        , outerRadius(0.0)
        , sampleCount(0)
    {}
};

//! Performs adaptive parametric sampling and Euclidean nearest-neighbor
//! circle rasterization onto a Grid without snapping the circle center.
class CircleRasterizer
{
public:
    static const double kMinValidRadius;
    static const int kMinSamples = 180;
    static const int kMaxSamples = 14400;

    //! Rasterizes the continuous circle onto the grid.
    //! If maxSnapDistance > 0, circumference samples farther than maxSnapDistance
    //! from every grid point are not snapped (can yield 0 selected points).
    //! If maxSnapDistance <= 0 (default), pure Euclidean nearest-neighbor Voronoi
    //! mapping is applied for all sampled points.
    static RasterizationResult rasterize(
        const geometry::Circle& circle,
        const geometry::Grid& grid,
        double maxSnapDistance = -1.0);

    //! Computes adaptive angular sample count based on circle radius and grid spacing.
    static int computeSampleCount(double radius, double minGridSpacing);
};

} // namespace algorithms

#endif // ALGORITHMS_CIRCLERASTERIZER_H
