#ifndef CORE_ELLIPSE_H
#define CORE_ELLIPSE_H

#include "Point2D.h"
#include <cmath>

namespace geometry {

//! Represents a 2D rotated ellipse defined by center, semi-major axis a,
//! semi-minor axis b, and rotation angle theta (radians) of the major axis.
class Ellipse
{
public:
    Ellipse()
        : _center(0.0, 0.0)
        , _semiMajor(0.0)
        , _semiMinor(0.0)
        , _rotationRad(0.0)
    {}

    Ellipse(const Point2D& center, double semiMajor, double semiMinor, double rotationRad)
        : _center(center)
        , _semiMajor(semiMajor)
        , _semiMinor(semiMinor)
        , _rotationRad(rotationRad)
    {}

    const Point2D& center() const { return _center; }
    double cx() const { return _center.x(); }
    double cy() const { return _center.y(); }
    double semiMajor() const { return _semiMajor; }
    double semiMinor() const { return _semiMinor; }
    double majorAxisLength() const { return 2.0 * _semiMajor; }
    double minorAxisLength() const { return 2.0 * _semiMinor; }
    double rotationRad() const { return _rotationRad; }

    void setCenter(const Point2D& center) { _center = center; }
    void setAxes(double semiMajor, double semiMinor)
    {
        _semiMajor = semiMajor;
        _semiMinor = semiMinor;
    }
    void setRotationRad(double rotationRad) { _rotationRad = rotationRad; }

    //! Valid ellipse has finite parameters, positive semi-axes, and semiMajor >= semiMinor.
    bool isValid(double minAxis = 1e-12) const
    {
        return _center.isFinite()
            && std::isfinite(_semiMajor)
            && std::isfinite(_semiMinor)
            && std::isfinite(_rotationRad)
            && (_semiMajor > minAxis)
            && (_semiMinor > minAxis)
            && (_semiMajor + 1e-12 >= _semiMinor);
    }

    //! Evaluates parametric point on ellipse at parameter t in [0, 2*pi).
    Point2D pointAtParameter(double t) const
    {
        const double cosT = std::cos(t);
        const double sinT = std::sin(t);
        const double cosR = std::cos(_rotationRad);
        const double sinR = std::sin(_rotationRad);

        const double localX = _semiMajor * cosT;
        const double localY = _semiMinor * sinT;

        return Point2D(
            _center.x() + localX * cosR - localY * sinR,
            _center.y() + localX * sinR + localY * cosR
        );
    }

    //! Evaluates normalized algebraic equation: (u/a)^2 + (v/b)^2 - 1.
    double normalizedAlgebraicValue(const Point2D& pt) const
    {
        if (!isValid()) {
            return 0.0;
        }
        const double dx = pt.x() - _center.x();
        const double dy = pt.y() - _center.y();
        const double cosR = std::cos(_rotationRad);
        const double sinR = std::sin(_rotationRad);
        const double u = dx * cosR + dy * sinR;
        const double v = -dx * sinR + dy * cosR;
        const double nu = u / _semiMajor;
        const double nv = v / _semiMinor;
        return nu * nu + nv * nv - 1.0;
    }

private:
    Point2D _center;
    double _semiMajor;
    double _semiMinor;
    double _rotationRad;
};

} // namespace geometry

#endif // CORE_ELLIPSE_H
