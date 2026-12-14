#include "CircleRasterizer.h"
#include "../utilities/MathUtils.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace algorithms {

const double CircleRasterizer::kMinValidRadius = 1e-6;

int CircleRasterizer::computeSampleCount(double radius, double minGridSpacing)
{
    if (!std::isfinite(radius) || !std::isfinite(minGridSpacing) ||
        radius <= 0.0 || minGridSpacing <= 0.0) {
        return kMinSamples;
    }

    // Target arc-length step <= spacing / 8 so circumference sampling densely
    // traverses every Voronoi cell along the circle without skipping grid points.
    const double targetArcStep = minGridSpacing * 0.125;
    const double circumference = math::kTwoPi * radius;
    const int estimated = static_cast<int>(std::ceil(circumference / targetArcStep));
    return (std::max)(kMinSamples, (std::min)(kMaxSamples, estimated));
}

RasterizationResult CircleRasterizer::rasterize(
    const geometry::Circle& circle,
    const geometry::Grid& grid,
    double maxSnapDistance)
{
    RasterizationResult result;
    result.originalCircle = circle;

    if (!grid.isLayoutValid()) {
        result.statusMessage = "Invalid grid layout.";
        return result;
    }

    if (!circle.center().isFinite() || !std::isfinite(circle.radius())) {
        result.statusMessage = "Invalid circle parameters (non-finite).";
        return result;
    }

    if (circle.radius() <= kMinValidRadius) {
        result.statusMessage = "Zero-radius circle: drag to define a positive radius.";
        return result;
    }

    const double minSpacing = (std::min)(grid.spacingX(), grid.spacingY());
    const int numSamples = computeSampleCount(circle.radius(), minSpacing);
    result.sampleCount = numSamples;

    const int totalGridPoints = grid.totalPoints();
    const int cols = grid.cols();
    std::vector<bool> visited(static_cast<size_t>(totalGridPoints), false);

    const bool enforceMaxSnap = (std::isfinite(maxSnapDistance) && maxSnapDistance > 0.0);
    const double deltaTheta = math::kTwoPi / static_cast<double>(numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const double theta = static_cast<double>(i) * deltaTheta;
        const geometry::Point2D samplePt = circle.pointAtAngle(theta);

        geometry::GridIndex nearestIdx;
        double dist = 0.0;
        const bool found = enforceMaxSnap
            ? grid.findNearestPointWithinRadius(samplePt, maxSnapDistance, nearestIdx, &dist)
            : grid.findNearestPoint(samplePt, nearestIdx, &dist);

        if (!found) {
            continue;
        }

        const size_t flat = static_cast<size_t>(nearestIdx.row * cols + nearestIdx.col);
        if (!visited[flat]) {
            visited[flat] = true;
        }
    }

    // Collect deduplicated grid points in deterministic row-major grid order
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < cols; ++c) {
            const size_t flat = static_cast<size_t>(r * cols + c);
            if (visited[flat]) {
                const geometry::GridIndex idx(r, c);
                result.selectedIndices.push_back(idx);
                result.selectedPoints.push_back(grid.gridToCanvas(idx));
            }
        }
    }

    if (result.selectedPoints.empty()) {
        result.statusMessage = "No grid points selected for this circle.";
        return result;
    }

    // Compute exact minimum and maximum radial distances from the un-snapped original center
    double minDist = (std::numeric_limits<double>::max)();
    double maxDist = 0.0;
    for (size_t i = 0; i < result.selectedPoints.size(); ++i) {
        const double d = circle.center().distanceTo(result.selectedPoints[i]);
        if (d < minDist) {
            minDist = d;
        }
        if (d > maxDist) {
            maxDist = d;
        }
    }

    result.valid = true;
    result.innerRadius = minDist;
    result.outerRadius = maxDist;
    result.innerCircle = geometry::Circle(circle.center(), minDist);
    result.outerCircle = geometry::Circle(circle.center(), maxDist);
    result.hasInnerCircle = result.innerCircle.isValid(kMinValidRadius);
    result.hasOuterCircle = result.outerCircle.isValid(kMinValidRadius);
    result.statusMessage = "Rasterization complete.";
    return result;
}

} // namespace algorithms
