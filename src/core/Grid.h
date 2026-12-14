#ifndef CORE_GRID_H
#define CORE_GRID_H

#include "Point2D.h"
#include <vector>

namespace geometry {

//! Discrete 2D grid coordinate (row in [0, rows-1], col in [0, cols-1]).
struct GridIndex
{
    int row;
    int col;

    GridIndex() : row(0), col(0) {}
    GridIndex(int r, int c) : row(r), col(c) {}

    bool operator==(const GridIndex& other) const
    {
        return row == other.row && col == other.col;
    }

    bool operator!=(const GridIndex& other) const
    {
        return !(*this == other);
    }

    bool operator<(const GridIndex& other) const
    {
        return (row < other.row) || (row == other.row && col < other.col);
    }
};

//! Manages a discrete 20x20 logical grid (400 points) decoupled from continuous
//! canvas pixel coordinates (upper-left origin: X right, Y down).
class Grid
{
public:
    static const int kDefaultRows = 20;
    static const int kDefaultCols = 20;

    Grid(int rows = kDefaultRows, int cols = kDefaultCols);

    //! Resizes the logical grid dimensions and clears all selections.
    bool configureDimensions(int rows, int cols);

    //! Maps the logical grid onto a canvas region (upper-left origin).
    //! When preserveSquareCells is true, equal horizontal and vertical spacing
    //! is computed and the grid is centered within the available bounds.
    bool configureCanvasLayout(
        double regionLeft,
        double regionTop,
        double regionWidth,
        double regionHeight,
        bool preserveSquareCells = true);

    int rows() const { return _rows; }
    int cols() const { return _cols; }
    int totalPoints() const { return _rows * _cols; }

    double originX() const { return _originX; }
    double originY() const { return _originY; }
    double spacingX() const { return _spacingX; }
    double spacingY() const { return _spacingY; }
    double gridWidth() const { return (_cols > 1) ? (_cols - 1) * _spacingX : 0.0; }
    double gridHeight() const { return (_rows > 1) ? (_rows - 1) * _spacingY : 0.0; }

    bool isLayoutValid() const;
    bool isValidIndex(int row, int col) const;
    bool isValidIndex(const GridIndex& idx) const;

    //! Converts discrete logical grid indices (row, col) to canvas coordinates.
    Point2D gridToCanvas(int row, int col) const;
    Point2D gridToCanvas(const GridIndex& idx) const;

    //! Converts continuous logical grid coordinates (x = col, y = row) to canvas coordinates.
    Point2D logicalToCanvas(double logicalCol, double logicalRow) const;

    //! Converts continuous canvas coordinates to continuous logical coordinates (x = col, y = row).
    Point2D canvasToLogical(const Point2D& canvasPt) const;

    //! Finds the nearest grid point to a canvas coordinate using Euclidean distance.
    bool findNearestPoint(
        const Point2D& canvasPt,
        GridIndex& outIndex,
        double* outDistance = nullptr) const;

    //! Finds the nearest grid point only if its Euclidean distance is <= maxDistance.
    bool findNearestPointWithinRadius(
        const Point2D& canvasPt,
        double maxDistance,
        GridIndex& outIndex,
        double* outDistance = nullptr) const;

    bool isSelected(int row, int col) const;
    bool isSelected(const GridIndex& idx) const;
    bool setSelected(int row, int col, bool selected);
    bool setSelected(const GridIndex& idx, bool selected);
    bool togglePoint(int row, int col);
    bool togglePoint(const GridIndex& idx);
    void clearSelection();

    int selectedCount() const;
    std::vector<GridIndex> selectedIndices() const;
    std::vector<Point2D> selectedCanvasPoints() const;
    std::vector<Point2D> allCanvasPoints() const;

private:
    int flatIndex(int row, int col) const;

    int _rows;
    int _cols;
    double _originX;
    double _originY;
    double _spacingX;
    double _spacingY;
    std::vector<bool> _selected;
};

} // namespace geometry

#endif // CORE_GRID_H
