#include "RasterizationApp.h"
#include "../../glut.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace applications {

namespace {
    const double kGridPadding = 28.0;
    const double kHudMinWidth = 250.0;
    const double kHudMargin = 14.0;
    const float kGridPointSize = 8.5f;
    const float kOriginalLineWidth = 3.0f;
    const float kBoundLineWidth = 1.25f;

    std::string formatReal(double value, int decimals = 2)
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(decimals) << value;
        return oss.str();
    }
}

RasterizationApp::RasterizationApp()
    : _grid(geometry::Grid::kDefaultRows, geometry::Grid::kDefaultCols)
    , _isDragging(false)
    , _hasResult(false)
    , _windowWidth(kDefaultWindowWidth)
    , _windowHeight(kDefaultWindowHeight)
    , _panelLeft(610.0)
    , _panelWidth(kHudMinWidth)
    , _statusText("Ready - Click & drag to draw")
{
    updateGridLayout();
}

std::string RasterizationApp::windowTitle() const
{
    return "Problem 1: Circle Rasterization (20x20 Grid)";
}

void RasterizationApp::reset()
{
    _grid.clearSelection();
    _liveCircle = geometry::Circle();
    _result = algorithms::RasterizationResult();
    _isDragging = false;
    _hasResult = false;
    _statusText = "Ready - Click & drag to draw";
}

void RasterizationApp::updateGridLayout()
{
    const double w = static_cast<double>((std::max)(320, _windowWidth));
    const double h = static_cast<double>((std::max)(240, _windowHeight));

    _panelWidth = (w >= 640.0) ? 260.0 : (std::max)(180.0, w * 0.34);
    _panelLeft = w - _panelWidth - kHudMargin;

    const double gridRegionW = (std::max)(100.0, _panelLeft - 2.0 * kGridPadding);
    const double gridRegionH = (std::max)(100.0, h - 2.0 * kGridPadding);

    _grid.configureCanvasLayout(kGridPadding, kGridPadding, gridRegionW, gridRegionH, true);

    if (_hasResult && _result.originalCircle.isValid(algorithms::CircleRasterizer::kMinValidRadius)) {
        _grid.clearSelection();
        _result = algorithms::CircleRasterizer::rasterize(_result.originalCircle, _grid);
        for (size_t i = 0; i < _result.selectedIndices.size(); ++i) {
            _grid.setSelected(_result.selectedIndices[i], true);
        }
    }
}

void RasterizationApp::onResize(int width, int height)
{
    _windowWidth = width;
    _windowHeight = height;
    updateGridLayout();
}

void RasterizationApp::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    const geometry::Point2D mousePt(static_cast<double>(x), static_cast<double>(y));

    if (state == GLUT_DOWN) {
        // Starting a new circle clears all previous results and selections
        reset();
        _liveCircle.setCenter(mousePt);
        _liveCircle.setRadius(0.0);
        _isDragging = true;
        _statusText = "Dragging - Release to rasterize";
    } else if (state == GLUT_UP && _isDragging) {
        const double finalRadius = _liveCircle.center().distanceTo(mousePt);
        _liveCircle.setRadius(finalRadius);
        _isDragging = false;

        _result = algorithms::CircleRasterizer::rasterize(_liveCircle, _grid);
        _hasResult = true;

        if (_result.valid) {
            for (size_t i = 0; i < _result.selectedIndices.size(); ++i) {
                _grid.setSelected(_result.selectedIndices[i], true);
            }
            _statusText = "Rasterized (" + std::to_string(_result.selectedIndices.size()) + " pts)";
        } else {
            _statusText = _result.statusMessage;
        }
    }
}

void RasterizationApp::onMouseMove(int x, int y)
{
    if (!_isDragging) {
        return;
    }
    const geometry::Point2D mousePt(static_cast<double>(x), static_cast<double>(y));
    const double radius = _liveCircle.center().distanceTo(mousePt);
    _liveCircle.setRadius(radius);
}

void RasterizationApp::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key) {
    case 'r':
    case 'R':
    case 'c':
    case 'C':
        reset();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}

void RasterizationApp::onRender(const graphics::Renderer& renderer)
{
    // Draw subtle grid bounding box
    renderer.drawRectOutline(
        _grid.originX() - 12.0,
        _grid.originY() - 12.0,
        _grid.gridWidth() + 24.0,
        _grid.gridHeight() + 24.0,
        1.0f,
        graphics::palette::kPanelBorder);

    // Draw all 400 grid points (gray unselected, blue selected)
    renderer.drawGrid(
        _grid,
        kGridPointSize,
        graphics::palette::kGridGray,
        graphics::palette::kSelectedBlue);

    if (_isDragging) {
        if (_liveCircle.isValid(algorithms::CircleRasterizer::kMinValidRadius)) {
            renderer.drawCircle(_liveCircle, kOriginalLineWidth, graphics::palette::kOriginalBlue);
        }
        renderer.drawCrosshair(_liveCircle.center(), 6.0, 1.5f, graphics::palette::kCrosshairDark);
    } else if (_hasResult) {
        if (_result.originalCircle.isValid(algorithms::CircleRasterizer::kMinValidRadius)) {
            renderer.drawCircle(_result.originalCircle, kOriginalLineWidth, graphics::palette::kOriginalBlue);
            renderer.drawCrosshair(_result.originalCircle.center(), 6.0, 1.5f, graphics::palette::kCrosshairDark);
        }
        if (_result.hasInnerCircle) {
            renderer.drawCircle(_result.innerCircle, kBoundLineWidth, graphics::palette::kBoundRed);
        }
        if (_result.hasOuterCircle) {
            renderer.drawCircle(_result.outerCircle, kBoundLineWidth, graphics::palette::kBoundRed);
        }
    }

    renderHudPanel(renderer);
}

void RasterizationApp::renderHudPanel(const graphics::Renderer& renderer) const
{
    const double panelTop = kHudMargin;
    const double panelHeight = (std::max)(200.0, static_cast<double>(_windowHeight) - 2.0 * kHudMargin);

    renderer.drawFilledRect(_panelLeft, panelTop, _panelWidth, panelHeight, graphics::palette::kPanelBg);
    renderer.drawRectOutline(_panelLeft, panelTop, _panelWidth, panelHeight, 1.0f, graphics::palette::kPanelBorder);

    const double tx = _panelLeft + 14.0;
    double ty = panelTop + 28.0;
    const double lineStep = 20.0;

    renderer.drawText(tx, ty, "CIRCLE RASTERIZATION", graphics::palette::kTextDark, true);
    ty += 22.0;
    renderer.drawText(tx, ty, "20x20 Grid (400 Points)", graphics::palette::kTextMuted);
    ty += 14.0;
    renderer.drawLine(
        geometry::Point2D(tx, ty),
        geometry::Point2D(_panelLeft + _panelWidth - 14.0, ty),
        1.0f,
        graphics::palette::kPanelBorder);
    ty += 24.0;

    if (_isDragging) {
        renderer.drawText(tx, ty, "Original Center:", graphics::palette::kTextMuted);
        ty += 16.0;
        renderer.drawText(tx, ty, "(" + formatReal(_liveCircle.cx()) + ", " + formatReal(_liveCircle.cy()) + ")", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Original Radius: " + formatReal(_liveCircle.radius()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Selected Grid Points: 0", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Inner Radius: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Outer Radius: --", graphics::palette::kTextMuted);
    } else if (_hasResult) {
        renderer.drawText(tx, ty, "Original Center:", graphics::palette::kTextMuted);
        ty += 16.0;
        renderer.drawText(tx, ty, "(" + formatReal(_result.originalCircle.cx()) + ", " + formatReal(_result.originalCircle.cy()) + ")", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Original Radius: " + formatReal(_result.originalCircle.radius()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Selected Grid Points: " + std::to_string(_result.selectedIndices.size()), graphics::palette::kSelectedBlue);
        ty += lineStep;
        renderer.drawText(tx, ty,
            _result.hasInnerCircle ? ("Inner Radius: " + formatReal(_result.innerRadius) + " px") : "Inner Radius: N/A",
            graphics::palette::kBoundRed);
        ty += lineStep;
        renderer.drawText(tx, ty,
            _result.hasOuterCircle ? ("Outer Radius: " + formatReal(_result.outerRadius) + " px") : "Outer Radius: N/A",
            graphics::palette::kBoundRed);
    } else {
        renderer.drawText(tx, ty, "Original Center: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Original Radius: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Selected Grid Points: 0", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Inner Radius: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Outer Radius: --", graphics::palette::kTextMuted);
    }

    ty += 26.0;
    renderer.drawText(tx, ty, "Status:", graphics::palette::kTextMuted);
    ty += 16.0;
    renderer.drawWrappedText(tx, ty, _panelWidth - 28.0, 16.0, _statusText, graphics::palette::kTextDark);

    // Legend & Instructions near bottom of panel
    double ly = panelTop + panelHeight - 172.0;
    renderer.drawLine(
        geometry::Point2D(tx, ly),
        geometry::Point2D(_panelLeft + _panelWidth - 14.0, ly),
        1.0f,
        graphics::palette::kPanelBorder);
    ly += 20.0;
    renderer.drawText(tx, ly, "LEGEND", graphics::palette::kTextDark);
    ly += 18.0;
    renderer.drawPoint(geometry::Point2D(tx + 5.0, ly - 4.0), 7.0f, graphics::palette::kGridGray);
    renderer.drawText(tx + 16.0, ly, "Unselected Grid Point", graphics::palette::kTextMuted);
    ly += 17.0;
    renderer.drawPoint(geometry::Point2D(tx + 5.0, ly - 4.0), 7.0f, graphics::palette::kSelectedBlue);
    renderer.drawText(tx + 16.0, ly, "Selected Grid Point", graphics::palette::kTextMuted);
    ly += 17.0;
    renderer.drawLine(geometry::Point2D(tx, ly - 4.0), geometry::Point2D(tx + 12.0, ly - 4.0), 3.0f, graphics::palette::kOriginalBlue);
    renderer.drawText(tx + 16.0, ly, "Original Circle", graphics::palette::kTextMuted);
    ly += 17.0;
    renderer.drawLine(geometry::Point2D(tx, ly - 4.0), geometry::Point2D(tx + 12.0, ly - 4.0), 1.3f, graphics::palette::kBoundRed);
    renderer.drawText(tx + 16.0, ly, "Inner / Outer Circles", graphics::palette::kTextMuted);

    ly += 26.0;
    renderer.drawText(tx, ly, "CONTROLS", graphics::palette::kTextDark);
    ly += 17.0;
    renderer.drawText(tx, ly, "Left Drag: Draw Circle", graphics::palette::kTextMuted);
    ly += 16.0;
    renderer.drawText(tx, ly, "R / C: Reset   |   ESC: Exit", graphics::palette::kTextMuted);
    ly += 16.0;
    renderer.drawText(tx, ly, "1 / 2: Switch App Mode", graphics::palette::kTextMuted);
}

} // namespace applications
