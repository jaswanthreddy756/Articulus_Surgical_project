#ifndef CORE_POINT2D_H
#define CORE_POINT2D_H

#include <cmath>

namespace geometry {

//! Represents an immutable-friendly 2D point or vector in double precision.
//! In canvas space, X increases rightward and Y increases downward (upper-left origin).
class Point2D
{
public:
    Point2D() : _x(0.0), _y(0.0) {}
    Point2D(double x, double y) : _x(x), _y(y) {}

    double x() const { return _x; }
    double y() const { return _y; }

    void setX(double x) { _x = x; }
    void setY(double y) { _y = y; }
    void set(double x, double y) { _x = x; _y = y; }

    bool isFinite() const
    {
        return std::isfinite(_x) && std::isfinite(_y);
    }

    Point2D operator+(const Point2D& rhs) const
    {
        return Point2D(_x + rhs._x, _y + rhs._y);
    }

    Point2D operator-(const Point2D& rhs) const
    {
        return Point2D(_x - rhs._x, _y - rhs._y);
    }

    Point2D operator*(double scalar) const
    {
        return Point2D(_x * scalar, _y * scalar);
    }

    Point2D operator/(double scalar) const
    {
        return Point2D(_x / scalar, _y / scalar);
    }

    Point2D& operator+=(const Point2D& rhs)
    {
        _x += rhs._x;
        _y += rhs._y;
        return *this;
    }

    Point2D& operator-=(const Point2D& rhs)
    {
        _x -= rhs._x;
        _y -= rhs._y;
        return *this;
    }

    Point2D& operator*=(double scalar)
    {
        _x *= scalar;
        _y *= scalar;
        return *this;
    }

    double dot(const Point2D& rhs) const
    {
        return _x * rhs._x + _y * rhs._y;
    }

    //! 2D scalar cross product (z-component of 3D cross product).
    double cross(const Point2D& rhs) const
    {
        return _x * rhs._y - _y * rhs._x;
    }

    double normSquared() const
    {
        return _x * _x + _y * _y;
    }

    double norm() const
    {
        return std::hypot(_x, _y);
    }

    double distanceSquaredTo(const Point2D& other) const
    {
        const double dx = _x - other._x;
        const double dy = _y - other._y;
        return dx * dx + dy * dy;
    }

    double distanceTo(const Point2D& other) const
    {
        return std::hypot(_x - other._x, _y - other._y);
    }

    bool equals(const Point2D& other, double tolerance = 1e-9) const
    {
        return std::abs(_x - other._x) <= tolerance &&
               std::abs(_y - other._y) <= tolerance;
    }

private:
    double _x;
    double _y;
};

inline Point2D operator*(double scalar, const Point2D& pt)
{
    return pt * scalar;
}

} // namespace geometry

#endif // CORE_POINT2D_H
