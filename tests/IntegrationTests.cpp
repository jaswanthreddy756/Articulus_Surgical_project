#include "TestFramework.h"
#include "../src/algorithms/CircleFitter.h"
#include "../src/algorithms/CircleRasterizer.h"
#include "../src/algorithms/EllipseFitter.h"
#include "../src/core/Circle.h"
#include "../src/core/Grid.h"
#include "../src/core/Point2D.h"

#include <cmath>
#include <vector>

using algorithms::CircleFitResult;
using algorithms::CircleFitter;
using algorithms::CircleRasterizer;
using algorithms::EllipseFitResult;
using algorithms::EllipseFitter;
using algorithms::RasterizationResult;
using geometry::Circle;
using geometry::Grid;
using geometry::Point2D;

void runIntegrationTests(testfw::TestReport& report)
{
    Grid grid(20, 20);
    // Spacing = 570 / 19 = 30.0 px, origin = (20, 20)
    grid.configureCanvasLayout(20.0, 20.0, 570.0, 570.0, true);

    // 1. End-to-end pipeline: Rasterize circle -> select grid points -> fit circle & ellipse
    {
        const Circle sourceCircle(Point2D(305.5, 294.2), 148.0);
        const RasterizationResult rast = CircleRasterizer::rasterize(sourceCircle, grid);

        for (size_t i = 0; i < rast.selectedIndices.size(); ++i) {
            grid.setSelected(rast.selectedIndices[i], true);
        }
        const std::vector<Point2D> selectedPts = grid.selectedCanvasPoints();

        const CircleFitResult cFit = CircleFitter::fit(selectedPts);
        const EllipseFitResult eFit = EllipseFitter::fit(selectedPts);

        const double cErr = cFit.circle.center().distanceTo(sourceCircle.center());
        const double rErr = std::abs(cFit.circle.radius() - sourceCircle.radius());
        const double eCenterErr = eFit.ellipse.center().distanceTo(sourceCircle.center());

        report.record("Integration: Rasterize -> CircleFitter round-trip recovery",
            rast.valid && cFit.valid &&
            grid.selectedCount() == static_cast<int>(rast.selectedIndices.size()) &&
            cErr < 5.0 && rErr < 5.0 && cFit.rmsResidual < 12.0);

        report.record("Integration: Rasterize -> EllipseFitter recovers near-circular ellipse",
            eFit.valid &&
            eCenterErr < 6.0 &&
            std::abs(eFit.ellipse.semiMajor() - sourceCircle.radius()) < 8.0 &&
            std::abs(eFit.ellipse.semiMinor() - sourceCircle.radius()) < 8.0);
    }

    // 2. Grid clear -> reject empty fits cleanly
    {
        grid.clearSelection();
        const std::vector<Point2D> emptyPts = grid.selectedCanvasPoints();
        const CircleFitResult cEmpty = CircleFitter::fit(emptyPts);
        const EllipseFitResult eEmpty = EllipseFitter::fit(emptyPts);
        report.record("Integration: Grid clear invalidates subsequent fits safely",
            grid.selectedCount() == 0 && !cEmpty.valid && !eEmpty.valid);
    }
}
