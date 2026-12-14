#include "TestFramework.h"
#include "../src/algorithms/EllipseFitter.h"
#include "../src/core/Ellipse.h"
#include "../src/core/Point2D.h"
#include "../src/utilities/MathUtils.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <vector>

using algorithms::EllipseFitResult;
using algorithms::EllipseFitter;
using geometry::Ellipse;
using geometry::Point2D;

namespace {

std::vector<Point2D> sampleSyntheticEllipse(
    const Point2D& center,
    double semiMajor,
    double semiMinor,
    double rotationRad,
    int count,
    double startParam,
    double endParam,
    double noiseAmplitude = 0.0)
{
    std::vector<Point2D> pts;
    pts.reserve(static_cast<size_t>(count));
    const Ellipse groundTruth(center, semiMajor, semiMinor, rotationRad);
    const double cosR = std::cos(rotationRad);
    const double sinR = std::sin(rotationRad);

    for (int i = 0; i < count; ++i) {
        const double frac = (count > 1)
            ? static_cast<double>(i) / static_cast<double>(count - 1)
            : 0.0;
        const double t = startParam + frac * (endParam - startParam);
        Point2D pt = groundTruth.pointAtParameter(t);

        if (noiseAmplitude > 0.0) {
            // Deterministic outward-normal perturbation
            const double nxLocal = semiMinor * std::cos(t);
            const double nyLocal = semiMajor * std::sin(t);
            const double norm = std::hypot(nxLocal, nyLocal);
            const double ux = (nxLocal * cosR - nyLocal * sinR) / norm;
            const double uy = (nxLocal * sinR + nyLocal * cosR) / norm;
            const double delta = noiseAmplitude * std::sin(static_cast<double>(i) * 2.399963229728653);
            pt.set(pt.x() + delta * ux, pt.y() + delta * uy);
        }

        pts.push_back(pt);
    }
    return pts;
}

//! Computes shortest orientation error (radians) accounting for pi periodicity
//! and optional pi/2 swap when semiMajor ~= semiMinor.
double orientationErrorRad(
    double expectedRad,
    double calculatedRad,
    double expectedMajor,
    double expectedMinor)
{
    auto wrapPiDiff = [](double a, double b) -> double {
        double d = std::fmod(std::abs(a - b), math::kPi);
        if (d > 0.5 * math::kPi) {
            d = math::kPi - d;
        }
        return d;
    };

    double err = wrapPiDiff(expectedRad, calculatedRad);
    // If nearly circular (within 2% eccentricity), check pi/2 swapped axis convention too
    if (std::abs(expectedMajor - expectedMinor) <= 0.02 * expectedMajor) {
        const double swappedErr = wrapPiDiff(expectedRad + 0.5 * math::kPi, calculatedRad);
        err = (std::min)(err, swappedErr);
    }
    return err;
}

std::string formatEllipseReport(
    const Point2D& expCenter,
    double expMajorLen,
    double expMinorLen,
    double expRotRad,
    const EllipseFitResult& res)
{
    const double cErr = res.ellipse.center().distanceTo(expCenter);
    const double majErr = std::abs(res.ellipse.majorAxisLength() - expMajorLen);
    const double minErr = std::abs(res.ellipse.minorAxisLength() - expMinorLen);
    const double rotErrDeg = math::radiansToDegrees(
        orientationErrorRad(expRotRad, res.ellipse.rotationRad(), 0.5 * expMajorLen, 0.5 * expMinorLen));

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3)
        << "ExpC=(" << expCenter.x() << "," << expCenter.y() << ") "
        << "CalcC=(" << res.ellipse.cx() << "," << res.ellipse.cy() << ") CErr=" << cErr
        << " | ExpMaj=" << expMajorLen << " CalcMaj=" << res.ellipse.majorAxisLength() << " MajErr=" << majErr
        << " | ExpMin=" << expMinorLen << " CalcMin=" << res.ellipse.minorAxisLength() << " MinErr=" << minErr
        << " | ExpRot=" << math::radiansToDegrees(expRotRad)
        << " CalcRot=" << math::radiansToDegrees(res.ellipse.rotationRad())
        << " RotErr=" << rotErrDeg << "deg"
        << " | RMS=" << res.rmsResidual;
    return oss.str();
}

} // namespace

void runEllipseFitterTests(testfw::TestReport& report)
{
    // A. Perfect axis-aligned ellipse
    {
        const Point2D expC(250.0, 260.0);
        const double expA = 120.0;
        const double expB = 65.0;
        const double expRot = 0.0;
        const std::vector<Point2D> pts =
            sampleSyntheticEllipse(expC, expA, expB, expRot, 24, 0.0, math::kTwoPi * (23.0 / 24.0));
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErr = orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB);
        report.record("A. Perfect axis-aligned ellipse",
            res.valid && cErr < 1e-8 && majErr < 1e-8 && minErr < 1e-8 && rotErr < 1e-8 && res.rmsResidual < 1e-8,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // B. Rotated ellipse (37 degrees)
    {
        const Point2D expC(300.0, 280.0);
        const double expA = 140.0;
        const double expB = 55.0;
        const double expRot = math::degreesToRadians(37.0);
        const std::vector<Point2D> pts =
            sampleSyntheticEllipse(expC, expA, expB, expRot, 28, 0.0, math::kTwoPi * (27.0 / 28.0));
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErrDeg = math::radiansToDegrees(orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB));
        report.record("B. Rotated ellipse (37 deg)",
            res.valid && cErr < 1e-8 && majErr < 1e-8 && minErr < 1e-8 && rotErrDeg < 1e-6 && res.rmsResidual < 1e-8,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // C. Noisy ellipse (-52 degrees, +-1.0 px normal noise, 40 points)
    {
        const Point2D expC(275.0, 295.0);
        const double expA = 135.0;
        const double expB = 75.0;
        const double expRot = math::degreesToRadians(-52.0);
        const std::vector<Point2D> pts = sampleSyntheticEllipse(
            expC, expA, expB, expRot, 40, 0.0, math::kTwoPi * (39.0 / 40.0), 1.0);
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErrDeg = math::radiansToDegrees(orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB));
        report.record("C. Noisy rotated ellipse (+-1.0 px noise)",
            res.valid && cErr < 1.0 && majErr < 1.5 && minErr < 1.5 && rotErrDeg < 1.5 && res.rmsResidual < 1.0,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // D. Incomplete elliptical arc (140-degree arc, 14 points)
    {
        const Point2D expC(220.0, 240.0);
        const double expA = 130.0;
        const double expB = 70.0;
        const double expRot = math::degreesToRadians(24.0);
        const std::vector<Point2D> pts = sampleSyntheticEllipse(
            expC, expA, expB, expRot, 14, math::degreesToRadians(10.0), math::degreesToRadians(150.0));
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErrDeg = math::radiansToDegrees(orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB));
        report.record("D. Incomplete elliptical arc (140 deg)",
            res.valid && cErr < 1e-5 && majErr < 1e-5 && minErr < 1e-5 && rotErrDeg < 1e-4 && res.rmsResidual < 1e-6,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // E. Non-origin ellipse center with negative angle
    {
        const Point2D expC(465.4, 382.7);
        const double expA = 98.0;
        const double expB = 46.0;
        const double expRot = math::degreesToRadians(-28.5);
        const std::vector<Point2D> pts =
            sampleSyntheticEllipse(expC, expA, expB, expRot, 20, 0.0, math::kTwoPi * (19.0 / 20.0));
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErrDeg = math::radiansToDegrees(orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB));
        report.record("E. Non-origin ellipse center",
            res.valid && cErr < 1e-8 && majErr < 1e-8 && minErr < 1e-8 && rotErrDeg < 1e-6,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // F. Highly elongated ellipse (aspect ratio 8:1)
    {
        const Point2D expC(310.0, 290.0);
        const double expA = 160.0;
        const double expB = 20.0;
        const double expRot = math::degreesToRadians(63.0);
        const std::vector<Point2D> pts =
            sampleSyntheticEllipse(expC, expA, expB, expRot, 24, 0.0, math::kTwoPi * (23.0 / 24.0));
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErrDeg = math::radiansToDegrees(orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB));
        report.record("F. Highly elongated ellipse (8:1)",
            res.valid && cErr < 1e-7 && majErr < 1e-7 && minErr < 1e-7 && rotErrDeg < 1e-5,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // G. Nearly circular ellipse (a = 100.0, b = 98.5, rotated 41 deg)
    {
        const Point2D expC(250.0, 250.0);
        const double expA = 100.0;
        const double expB = 98.5;
        const double expRot = math::degreesToRadians(41.0);
        const std::vector<Point2D> pts =
            sampleSyntheticEllipse(expC, expA, expB, expRot, 30, 0.0, math::kTwoPi * (29.0 / 30.0));
        const EllipseFitResult res = EllipseFitter::fit(pts);
        const double cErr = res.ellipse.center().distanceTo(expC);
        const double majErr = std::abs(res.ellipse.majorAxisLength() - 2.0 * expA);
        const double minErr = std::abs(res.ellipse.minorAxisLength() - 2.0 * expB);
        const double rotErrDeg = math::radiansToDegrees(orientationErrorRad(expRot, res.ellipse.rotationRad(), expA, expB));
        report.record("G. Nearly circular ellipse (a=100, b=98.5)",
            res.valid && cErr < 1e-6 && majErr < 1e-5 && minErr < 1e-5 && rotErrDeg < 1e-3,
            formatEllipseReport(expC, 2.0 * expA, 2.0 * expB, expRot, res));
    }

    // H. Insufficient points (0, 1, 3, 4)
    {
        std::vector<Point2D> p0;
        std::vector<Point2D> p1 = { Point2D(50.0, 50.0) };
        std::vector<Point2D> p4 = sampleSyntheticEllipse(Point2D(100.0, 100.0), 50.0, 30.0, 0.0, 4, 0.0, 4.0);
        const EllipseFitResult r0 = EllipseFitter::fit(p0);
        const EllipseFitResult r1 = EllipseFitter::fit(p1);
        const EllipseFitResult r4 = EllipseFitter::fit(p4);
        report.record("H. Insufficient points (<5) rejected",
            !r0.valid && !r1.valid && !r4.valid,
            "4pt=\"" + r4.statusMessage + "\"");
    }

    // I. Collinear points (6 collinear points)
    {
        std::vector<Point2D> col;
        for (int i = 0; i < 6; ++i) {
            col.push_back(Point2D(20.0 + 30.0 * i, 40.0 + 15.0 * i));
        }
        const EllipseFitResult res = EllipseFitter::fit(col);
        report.record("I. Collinear points rejected",
            !res.valid,
            "Status=\"" + res.statusMessage + "\"");
    }

    // J. Duplicate points reducing unique count below 5
    {
        std::vector<Point2D> dup = {
            Point2D(100.0, 50.0), Point2D(150.0, 80.0), Point2D(100.0, 110.0), Point2D(50.0, 80.0),
            Point2D(100.0, 50.0), Point2D(150.0, 80.0)
        };
        const EllipseFitResult res = EllipseFitter::fit(dup);
        report.record("J. Duplicate points (<5 unique) rejected",
            !res.valid,
            "Status=\"" + res.statusMessage + "\"");
    }

    // K. Invalid / degenerate input (NaN, parallel lines, hyperbola points)
    {
        std::vector<Point2D> nanPts = sampleSyntheticEllipse(Point2D(100.0, 100.0), 50.0, 30.0, 0.0, 6, 0.0, 5.0);
        nanPts[2].setX(std::numeric_limits<double>::quiet_NaN());
        const EllipseFitResult rNan = EllipseFitter::fit(nanPts);

        // Two parallel lines (y = 0 and y = 100): exact conic is y*(y-100) = 0 (rank-deficient / parabolic)
        std::vector<Point2D> parallelLines = {
            Point2D(0.0, 0.0), Point2D(50.0, 0.0), Point2D(100.0, 0.0),
            Point2D(0.0, 100.0), Point2D(50.0, 100.0), Point2D(100.0, 100.0)
        };
        const EllipseFitResult rLines = EllipseFitter::fit(parallelLines);

        // Exact 5 points on hyperbola x*y = 100
        std::vector<Point2D> hyp5 = {
            Point2D(1.0, 100.0), Point2D(2.0, 50.0), Point2D(4.0, 25.0),
            Point2D(5.0, 20.0), Point2D(10.0, 10.0)
        };
        const EllipseFitResult rHyp = EllipseFitter::fit(hyp5);

        report.record("K. Invalid & degenerate conic inputs rejected",
            !rNan.valid && !rLines.valid && !rHyp.valid,
            "lines=\"" + rLines.statusMessage + "\" | hyp=\"" + rHyp.statusMessage + "\"");
    }
}
