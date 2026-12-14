#include "TestFramework.h"
#include "../src/algorithms/CircleRasterizer.h"
#include "../src/core/Circle.h"
#include "../src/core/Grid.h"
#include "../src/utilities/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

using algorithms::CircleRasterizer;
using algorithms::RasterizationResult;
using geometry::Circle;
using geometry::Grid;
using geometry::GridIndex;
using geometry::Point2D;

namespace {

bool verifyNearestAndBounds(const RasterizationResult& res, const Grid& grid)
{
    if (!res.valid || res.selectedIndices.empty() ||
        res.selectedIndices.size() != res.selectedPoints.size()) {
        return false;
    }

    // 1. Verify no duplicate GridIndex entries
    std::set<GridIndex> uniqueSet(res.selectedIndices.begin(), res.selectedIndices.end());
    if (uniqueSet.size() != res.selectedIndices.size()) {
        return false;
    }

    // 2. Verify innerRadius == min radial distance and outerRadius == max radial distance
    double minDist = (std::numeric_limits<double>::max)();
    double maxDist = 0.0;
    for (size_t i = 0; i < res.selectedPoints.size(); ++i) {
        const Point2D expectedPt = grid.gridToCanvas(res.selectedIndices[i]);
        if (!expectedPt.equals(res.selectedPoints[i], 1e-12)) {
            return false;
        }
        const double d = res.originalCircle.center().distanceTo(res.selectedPoints[i]);
        if (d < minDist) {
            minDist = d;
        }
        if (d > maxDist) {
            maxDist = d;
        }
    }

    if (!testfw::nearVal(res.innerRadius, minDist, 1e-12) ||
        !testfw::nearVal(res.outerRadius, maxDist, 1e-12)) {
        return false;
    }

    // 3. Verify original center was preserved without snapping
    if (res.hasInnerCircle && !res.innerCircle.center().equals(res.originalCircle.center(), 1e-12)) {
        return false;
    }
    if (res.hasOuterCircle && !res.outerCircle.center().equals(res.originalCircle.center(), 1e-12)) {
        return false;
    }

    return res.innerRadius <= res.outerRadius + 1e-12;
}

} // namespace

void runCircleRasterizerTests(testfw::TestReport& report)
{
    Grid grid(20, 20);
    // Spacing = 190 / 19 = 10.0 px, origin = (10, 10), extent = [10, 200] x [10, 200]
    grid.configureCanvasLayout(10.0, 10.0, 190.0, 190.0, true);

    // 1. Small circle (radius = 12 px, center at (105, 105) non-grid-aligned)
    {
        const Circle c(Point2D(105.0, 105.0), 12.0);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        report.record("Small circle rasterization & bounds",
            verifyNearestAndBounds(res, grid) &&
            res.selectedIndices.size() >= 4 &&
            res.innerRadius <= c.radius() + 1e-9 &&
            res.outerRadius >= c.radius() - 1e-9);
    }

    // 2. Very small circle (radius = 1.5 px, center at (102.3, 101.8) -> snaps to 1 nearest grid point (100,100))
    {
        const Circle c(Point2D(102.3, 101.8), 1.5);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        const double expectedDist = c.center().distanceTo(Point2D(100.0, 100.0));
        report.record("Very small circle maps to single nearest point with non-snapped center",
            verifyNearestAndBounds(res, grid) &&
            res.selectedIndices.size() == 1 &&
            res.selectedIndices[0] == GridIndex(9, 9) &&
            testfw::nearVal(res.innerRadius, expectedDist, 1e-12) &&
            testfw::nearVal(res.outerRadius, expectedDist, 1e-12));
    }

    // 3. Medium circle (center (103.4, 97.2), radius = 45.0 px)
    {
        const Circle c(Point2D(103.4, 97.2), 45.0);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        report.record("Medium circle non-grid-aligned center",
            verifyNearestAndBounds(res, grid) &&
            res.selectedIndices.size() >= 16 &&
            res.innerRadius < c.radius() &&
            res.outerRadius > c.radius());
    }

    // 4. Large circle spanning grid (center (105.0, 105.0), radius = 85.0 px)
    {
        const Circle c(Point2D(105.0, 105.0), 85.0);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        report.record("Large circle adaptive sampling and duplicate elimination",
            verifyNearestAndBounds(res, grid) &&
            res.sampleCount > CircleRasterizer::kMinSamples &&
            res.selectedIndices.size() >= 36 &&
            res.selectedIndices.size() < static_cast<size_t>(res.sampleCount));
    }

    // 5. Different centers (grid-aligned center (100, 100), radius = 30.0 = 3 grid units)
    // Voronoi cells intersected: min dist is (2,2) -> 20*sqrt(2), max dist is (3,2) -> 10*sqrt(13)
    // because sqrt(2.5^2 + 1.5^2) = sqrt(8.5) < 3.0 enters (3,2)'s Voronoi cell.
    {
        const Circle c(Point2D(100.0, 100.0), 30.0);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        report.record("Grid-aligned center inner/outer radii match exact Euclidean extrema",
            verifyNearestAndBounds(res, grid) &&
            testfw::nearVal(res.innerRadius, 20.0 * std::sqrt(2.0), 1e-11) &&
            testfw::nearVal(res.outerRadius, 10.0 * std::sqrt(13.0), 1e-11));
    }

    // 6. Circle near boundary (center (22.4, 24.7), radius = 15.0)
    {
        const Circle c(Point2D(22.4, 24.7), 15.0);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        report.record("Circle near top-left boundary",
            verifyNearestAndBounds(res, grid) && !res.selectedIndices.empty());
    }

    // 7. Circle partly outside the canvas/grid (center (192.0, 105.0), radius = 40.0)
    {
        const Circle c(Point2D(192.0, 105.0), 40.0);
        const RasterizationResult res = CircleRasterizer::rasterize(c, grid);
        bool hasRightEdgePoint = false;
        for (size_t i = 0; i < res.selectedIndices.size(); ++i) {
            if (res.selectedIndices[i].col == 19) {
                hasRightEdgePoint = true;
            }
        }
        report.record("Circle partly outside grid selects boundary nearest neighbors",
            verifyNearestAndBounds(res, grid) && hasRightEdgePoint);
    }

    // 8. Zero-radius circle rejected cleanly without invalid inner/outer circles
    {
        const Circle cZero(Point2D(105.0, 105.0), 0.0);
        const Circle cTiny(Point2D(105.0, 105.0), 1e-10);
        const RasterizationResult rZero = CircleRasterizer::rasterize(cZero, grid);
        const RasterizationResult rTiny = CircleRasterizer::rasterize(cTiny, grid);
        report.record("Zero-radius and degenerate tiny circle rejected safely",
            !rZero.valid && !rZero.hasInnerCircle && !rZero.hasOuterCircle && rZero.selectedIndices.empty() &&
            !rTiny.valid && !rTiny.hasInnerCircle && !rTiny.hasOuterCircle && rTiny.selectedIndices.empty());
    }

    // 9. No grid points selected (circle outside grid with maxSnapDistance limit)
    {
        const Circle cFar(Point2D(500.0, 500.0), 25.0);
        const RasterizationResult rNone = CircleRasterizer::rasterize(cFar, grid, 7.5);
        report.record("No grid points selected handled without invalid circles",
            !rNone.valid && !rNone.hasInnerCircle && !rNone.hasOuterCircle && rNone.selectedIndices.empty());
    }

    // 10. Repeated drawing and reset behavior on Grid
    {
        const Circle c1(Point2D(65.0, 65.0), 25.0);
        const RasterizationResult r1 = CircleRasterizer::rasterize(c1, grid);
        for (size_t i = 0; i < r1.selectedIndices.size(); ++i) {
            grid.setSelected(r1.selectedIndices[i], true);
        }
        const int count1 = grid.selectedCount();

        grid.clearSelection();
        const int countAfterReset = grid.selectedCount();

        const Circle c2(Point2D(145.0, 145.0), 32.0);
        const RasterizationResult r2 = CircleRasterizer::rasterize(c2, grid);
        for (size_t i = 0; i < r2.selectedIndices.size(); ++i) {
            grid.setSelected(r2.selectedIndices[i], true);
        }
        const int count2 = grid.selectedCount();

        report.record("Repeated drawing and grid reset",
            count1 == static_cast<int>(r1.selectedIndices.size()) &&
            countAfterReset == 0 &&
            count2 == static_cast<int>(r2.selectedIndices.size()) &&
            count1 > 0 && count2 > 0);
    }
}
