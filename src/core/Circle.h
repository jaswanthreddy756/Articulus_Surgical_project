#ifndef CORE_CIRCLE_H
#define CORE_CIRCLE_H

#include "Point2D.h"
#include <cmath>

namespace geometry {

//! Represents a 2D circle defined by a continuous center and radius in double precision.
class Circle
{
public:
    Circle() : _center(0.0, 0.0), _radius(0.0) {}
    Circle(const Point2D& center, double radius)
        : _center(center), _radius(radius) {}
    Circle(double cx, double cy, double radius)
        : _center(cx, cy), _radius(radius) {}

    const Point2D& center() const { return _center; }
    double cx() const { return _center.x(); }
    double cy() const { return _center.y(); }
    double radius() const { return _radius; }

    void setCenter(const Point2D& center) { _center = center; }
    void setRadius(double radius) { _radius = radius; }

    //! Valid circle has finite center, finite positive radius.
    bool isValid(double minRadius = 1e-12) const
    {
        return _center.isFinite() && std::isfinite(_radius) && (_radius > minRadius);
    }

    //! Evaluates point on circumference at parameter theta (radians).
    Point2D pointAtAngle(double theta) const
    {
        return Point2D(
            _center.x() + _radius * std::cos(theta),
            _center.y() + _radius * std::sin(theta)
        );
    }

    //! Signed radial distance from point to circumference: ||p - center|| - radius.
    double signedRadialDistance(const Point2D& pt) const
    {
        return _center.distanceTo(pt) - _radius;
    }

    //! Unsigned Euclidean distance from point to circumference: | ||p - center|| - radius |.
    double distanceToPoint(const Point2D& pt) const
    {
        return std::abs(signedRadialDistance(pt));
    }

private:
    Point2D _center;
    double _radius;
};

} // namespace geometry

#endif // CORE_CIRCLE_H
