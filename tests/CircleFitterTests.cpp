#include "TestFramework.h"
#include "../src/algorithms/CircleFitter.h"
#include "../src/core/Circle.h"
#include "../src/core/Point2D.h"
#include "../src/utilities/MathUtils.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using algorithms::CircleFitOptions;
using algorithms::CircleFitResult;
using algorithms::CircleFitter;
using geometry::Circle;
using geometry::Point2D;

namespace {

std::vector<Point2D> sampleSyntheticCircle(
    const Point2D& center,
    double radius,
    int count,
    double startAngleRad,
    double endAngleRad,
    double noiseAmplitude = 0.0)
{
    std::vector<Point2D> pts;
    pts.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        const double t = (count > 1)
            ? static_cast<double>(i) / static_cast<double>(count - 1)
            : 0.0;
        const double angle = startAngleRad + t * (endAngleRad - startAngleRad);
        // Deterministic pseudo-random radial perturbation with near-zero mean
        const double noise = (noiseAmplitude > 0.0)
            ? noiseAmplitude * std::sin(static_cast<double>(i) * 2.399963229728653)
            : 0.0;
        const double r = radius + noise;
        pts.push_back(Point2D(
            center.x() + r * std::cos(angle),
            center.y() + r * std::sin(angle)));
    }
    return pts;
}

std::string formatSyntheticReport(
    const Point2D& expectedCenter,
    double expectedRadius,
    const CircleFitResult& res)
{
    const double centerErr = res.circle.center().distanceTo(expectedCenter);
    const double radiusErr = std::abs(res.circle.radius() - expectedRadius);
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4)
        << "Expected=(" << expectedCenter.x() << "," << expectedCenter.y() << ") R=" << expectedRadius
        << " | Calc=(" << res.circle.cx() << "," << res.circle.cy() << ") R=" << res.circle.radius()
        << " | CenterErr=" << centerErr
        << " | RadiusErr=" << radiusErr
        << " | RMS=" << res.rmsResidual;
    return oss.str();
}

} // namespace

void runCircleFitterTests(testfw::TestReport& report)
{
    // A. Perfect circle with multiple points (24 points around full circle)
    {
        const Point2D expectedCenter(250.0, 275.0);
        const double expectedR = 110.0;
        const std::vector<Point2D> pts =
            sampleSyntheticCircle(expectedCenter, expectedR, 24, 0.0, math::kTwoPi * (23.0 / 24.0));
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("A. Perfect circle (24 points)",
            res.valid && cErr < 1e-9 && rErr < 1e-9 && res.rmsResidual < 1e-9,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // B. Incomplete circular arc (110-degree arc, 12 points)
    {
        const Point2D expectedCenter(180.0, 220.0);
        const double expectedR = 95.0;
        const std::vector<Point2D> pts = sampleSyntheticCircle(
            expectedCenter,
            expectedR,
            12,
            math::degreesToRadians(15.0),
            math::degreesToRadians(125.0));
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("B. Incomplete circular arc (110 deg, 12 points)",
            res.valid && cErr < 1e-8 && rErr < 1e-8 && res.rmsResidual < 1e-8,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // C. Noisy circular points (radial noise +-1.2 px, 40 points)
    {
        const Point2D expectedCenter(310.0, 290.0);
        const double expectedR = 125.0;
        const std::vector<Point2D> pts = sampleSyntheticCircle(
            expectedCenter,
            expectedR,
            40,
            0.0,
            math::kTwoPi * (39.0 / 40.0),
            1.2);
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("C. Noisy circular points (+-1.2 px radial noise)",
            res.valid && cErr < 0.6 && rErr < 0.5 && res.rmsResidual < 1.2,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // D. Small-radius circle (r = 3.5 px)
    {
        const Point2D expectedCenter(42.5, 67.25);
        const double expectedR = 3.5;
        const std::vector<Point2D> pts =
            sampleSyntheticCircle(expectedCenter, expectedR, 10, 0.0, math::kTwoPi * 0.9);
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("D. Small-radius circle (R=3.5)",
            res.valid && cErr < 1e-9 && rErr < 1e-9 && res.rmsResidual < 1e-9,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // E. Large-radius circle (r = 1500.0 px, partial arc)
    {
        const Point2D expectedCenter(-400.0, 1100.0);
        const double expectedR = 1500.0;
        const std::vector<Point2D> pts = sampleSyntheticCircle(
            expectedCenter,
            expectedR,
            16,
            math::degreesToRadians(-55.0),
            math::degreesToRadians(-25.0));
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("E. Large-radius circle (R=1500, partial arc)",
            res.valid && cErr < 1e-6 && rErr < 1e-6 && res.rmsResidual < 1e-6,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // F. Non-origin circle center with partial noisy arc
    {
        const Point2D expectedCenter(412.75, 338.60);
        const double expectedR = 88.40;
        const std::vector<Point2D> pts = sampleSyntheticCircle(
            expectedCenter,
            expectedR,
            18,
            math::degreesToRadians(40.0),
            math::degreesToRadians(230.0),
            0.35);
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("F. Non-origin center noisy partial arc",
            res.valid && cErr < 0.5 && rErr < 0.5 && res.rmsResidual < 0.4,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // G. Three non-collinear points (exact circumcircle)
    // Center (100, 100), R = 50 -> (150, 100), (100, 150), (60, 70)? No: 3-4-5: (130, 140), (70, 140), (100, 50)
    {
        const Point2D expectedCenter(100.0, 100.0);
        const double expectedR = 50.0;
        std::vector<Point2D> pts;
        pts.push_back(Point2D(130.0, 140.0));
        pts.push_back(Point2D(70.0, 140.0));
        pts.push_back(Point2D(100.0, 50.0));
        const CircleFitResult res = CircleFitter::fit(pts);
        const double cErr = res.circle.center().distanceTo(expectedCenter);
        const double rErr = std::abs(res.circle.radius() - expectedR);
        report.record("G. Three non-collinear points (exact circumcircle)",
            res.valid && cErr < 1e-9 && rErr < 1e-9 && res.rmsResidual < 1e-9,
            formatSyntheticReport(expectedCenter, expectedR, res));
    }

    // H. Collinear points (horizontal, vertical, diagonal)
    {
        std::vector<Point2D> horiz = { Point2D(10.0, 50.0), Point2D(40.0, 50.0), Point2D(70.0, 50.0), Point2D(100.0, 50.0) };
        std::vector<Point2D> diag  = { Point2D(0.0, 0.0), Point2D(30.0, 60.0), Point2D(60.0, 120.0) };
        const CircleFitResult rH = CircleFitter::fit(horiz);
        const CircleFitResult rD = CircleFitter::fit(diag);
        report.record("H. Collinear points rejected",
            !rH.valid && !rD.valid,
            "StatusH=\"" + rH.statusMessage + "\" | StatusD=\"" + rD.statusMessage + "\"");
    }

    // I. Nearly collinear points (tiny transverse offset 1e-6)
    {
        std::vector<Point2D> nearCollinear;
        nearCollinear.push_back(Point2D(0.0, 0.0));
        nearCollinear.push_back(Point2D(100.0, 1e-6));
        nearCollinear.push_back(Point2D(200.0, 0.0));
        nearCollinear.push_back(Point2D(300.0, -1e-6));
        const CircleFitResult res = CircleFitter::fit(nearCollinear);
        report.record("I. Nearly collinear points rejected",
            !res.valid,
            "Status=\"" + res.statusMessage + "\"");
    }

    // J. Insufficient points (0, 1, 2 points, and duplicate copies of 2 points)
    {
        std::vector<Point2D> p0;
        std::vector<Point2D> p1 = { Point2D(50.0, 50.0) };
        std::vector<Point2D> p2 = { Point2D(50.0, 50.0), Point2D(100.0, 80.0) };
        std::vector<Point2D> pDup = { Point2D(50.0, 50.0), Point2D(100.0, 80.0), Point2D(50.0, 50.0), Point2D(100.0, 80.0) };

        const CircleFitResult r0 = CircleFitter::fit(p0);
        const CircleFitResult r1 = CircleFitter::fit(p1);
        const CircleFitResult r2 = CircleFitter::fit(p2);
        const CircleFitResult rDup = CircleFitter::fit(pDup);

        report.record("J. Insufficient & duplicate-only points rejected",
            !r0.valid && !r1.valid && !r2.valid && !rDup.valid,
            "0pt=\"" + r0.statusMessage + "\" | dup=\"" + rDup.statusMessage + "\"");
    }
}
