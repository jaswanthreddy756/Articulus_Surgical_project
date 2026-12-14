#include "Grid.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace geometry {

Grid::Grid(int rows, int cols)
    : _rows(0)
    , _cols(0)
    , _originX(0.0)
    , _originY(0.0)
    , _spacingX(0.0)
    , _spacingY(0.0)
{
    if (!configureDimensions(rows, cols)) {
        configureDimensions(kDefaultRows, kDefaultCols);
    }
    configureCanvasLayout(20.0, 20.0, 360.0, 360.0, true);
}

bool Grid::configureDimensions(int rows, int cols)
{
    if (rows < 2 || cols < 2) {
        return false;
    }
    _rows = rows;
    _cols = cols;
    _selected.assign(static_cast<size_t>(_rows * _cols), false);
    return true;
}

bool Grid::configureCanvasLayout(
    double regionLeft,
    double regionTop,
    double regionWidth,
    double regionHeight,
    bool preserveSquareCells)
{
    if (!std::isfinite(regionLeft) || !std::isfinite(regionTop) ||
        !std::isfinite(regionWidth) || !std::isfinite(regionHeight)) {
        return false;
    }
    if (regionWidth <= 0.0 || regionHeight <= 0.0 || _rows < 2 || _cols < 2) {
        return false;
    }

    const double rawSpacingX = regionWidth / static_cast<double>(_cols - 1);
    const double rawSpacingY = regionHeight / static_cast<double>(_rows - 1);

    if (preserveSquareCells) {
        const double uniformSpacing = (std::min)(rawSpacingX, rawSpacingY);
        _spacingX = uniformSpacing;
        _spacingY = uniformSpacing;
        const double usedWidth = uniformSpacing * static_cast<double>(_cols - 1);
        const double usedHeight = uniformSpacing * static_cast<double>(_rows - 1);
        _originX = regionLeft + 0.5 * (regionWidth - usedWidth);
        _originY = regionTop + 0.5 * (regionHeight - usedHeight);
    } else {
        _spacingX = rawSpacingX;
        _spacingY = rawSpacingY;
        _originX = regionLeft;
        _originY = regionTop;
    }

    return isLayoutValid();
}

bool Grid::isLayoutValid() const
{
    return _rows >= 2 && _cols >= 2
        && std::isfinite(_originX) && std::isfinite(_originY)
        && std::isfinite(_spacingX) && std::isfinite(_spacingY)
        && _spacingX > 0.0 && _spacingY > 0.0;
}

bool Grid::isValidIndex(int row, int col) const
{
    return row >= 0 && row < _rows && col >= 0 && col < _cols;
}

bool Grid::isValidIndex(const GridIndex& idx) const
{
    return isValidIndex(idx.row, idx.col);
}

int Grid::flatIndex(int row, int col) const
{
    return row * _cols + col;
}

Point2D Grid::gridToCanvas(int row, int col) const
{
    return Point2D(
        _originX + static_cast<double>(col) * _spacingX,
        _originY + static_cast<double>(row) * _spacingY
    );
}

Point2D Grid::gridToCanvas(const GridIndex& idx) const
{
    return gridToCanvas(idx.row, idx.col);
}

Point2D Grid::logicalToCanvas(double logicalCol, double logicalRow) const
{
    return Point2D(
        _originX + logicalCol * _spacingX,
        _originY + logicalRow * _spacingY
    );
}

Point2D Grid::canvasToLogical(const Point2D& canvasPt) const
{
    if (!isLayoutValid()) {
        return Point2D(0.0, 0.0);
    }
    return Point2D(
        (canvasPt.x() - _originX) / _spacingX,
        (canvasPt.y() - _originY) / _spacingY
    );
}

bool Grid::findNearestPoint(
    const Point2D& canvasPt,
    GridIndex& outIndex,
    double* outDistance) const
{
    if (!isLayoutValid() || !canvasPt.isFinite()) {
        return false;
    }

    // Because grid positions are separable:
    //   x(col) = originX + col * spacingX
    //   y(row) = originY + row * spacingY
    // minimizing Euclidean distance squared minimizes (x - x(col))^2 and (y - y(row))^2
    // independently. Checking floor/ceil clamped neighbors enforces deterministic tie-breaking
    // (smallest row, then smallest col).
    const Point2D logical = canvasToLogical(canvasPt);
    const int minCol = (std::max)(0, (std::min)(_cols - 1, static_cast<int>(std::floor(logical.x()))));
    const int maxCol = (std::max)(0, (std::min)(_cols - 1, static_cast<int>(std::ceil(logical.x()))));
    const int minRow = (std::max)(0, (std::min)(_rows - 1, static_cast<int>(std::floor(logical.y()))));
    const int maxRow = (std::max)(0, (std::min)(_rows - 1, static_cast<int>(std::ceil(logical.y()))));

    double bestDistSq = (std::numeric_limits<double>::max)();
    GridIndex bestIdx(minRow, minCol);

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            const double distSq = canvasPt.distanceSquaredTo(gridToCanvas(r, c));
            if (distSq < bestDistSq) {
                bestDistSq = distSq;
                bestIdx = GridIndex(r, c);
            }
        }
    }

    outIndex = bestIdx;
    if (outDistance != nullptr) {
        *outDistance = std::sqrt(bestDistSq);
    }
    return true;
}

bool Grid::findNearestPointWithinRadius(
    const Point2D& canvasPt,
    double maxDistance,
    GridIndex& outIndex,
    double* outDistance) const
{
    if (!std::isfinite(maxDistance) || maxDistance < 0.0) {
        return false;
    }
    GridIndex candidate;
    double dist = 0.0;
    if (!findNearestPoint(canvasPt, candidate, &dist)) {
        return false;
    }
    if (dist > maxDistance) {
        return false;
    }
    outIndex = candidate;
    if (outDistance != nullptr) {
        *outDistance = dist;
    }
    return true;
}

bool Grid::isSelected(int row, int col) const
{
    if (!isValidIndex(row, col)) {
        return false;
    }
    return _selected[static_cast<size_t>(flatIndex(row, col))];
}

bool Grid::isSelected(const GridIndex& idx) const
{
    return isSelected(idx.row, idx.col);
}

bool Grid::setSelected(int row, int col, bool selected)
{
    if (!isValidIndex(row, col)) {
        return false;
    }
    _selected[static_cast<size_t>(flatIndex(row, col))] = selected;
    return true;
}

bool Grid::setSelected(const GridIndex& idx, bool selected)
{
    return setSelected(idx.row, idx.col, selected);
}

bool Grid::togglePoint(int row, int col)
{
    if (!isValidIndex(row, col)) {
        return false;
    }
    const size_t idx = static_cast<size_t>(flatIndex(row, col));
    _selected[idx] = !_selected[idx];
    return true;
}

bool Grid::togglePoint(const GridIndex& idx)
{
    return togglePoint(idx.row, idx.col);
}

void Grid::clearSelection()
{
    std::fill(_selected.begin(), _selected.end(), false);
}

int Grid::selectedCount() const
{
    int count = 0;
    for (size_t i = 0; i < _selected.size(); ++i) {
        if (_selected[i]) {
            ++count;
        }
    }
    return count;
}

std::vector<GridIndex> Grid::selectedIndices() const
{
    std::vector<GridIndex> indices;
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            if (_selected[static_cast<size_t>(flatIndex(r, c))]) {
                indices.push_back(GridIndex(r, c));
            }
        }
    }
    return indices;
}

std::vector<Point2D> Grid::selectedCanvasPoints() const
{
    std::vector<Point2D> points;
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            if (_selected[static_cast<size_t>(flatIndex(r, c))]) {
                points.push_back(gridToCanvas(r, c));
            }
        }
    }
    return points;
}

std::vector<Point2D> Grid::allCanvasPoints() const
{
    std::vector<Point2D> points;
    points.reserve(static_cast<size_t>(_rows * _cols));
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            points.push_back(gridToCanvas(r, c));
        }
    }
    return points;
}

} // namespace geometry
