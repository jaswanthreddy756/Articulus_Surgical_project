#include "BestFitApp.h"
#include "../utilities/MathUtils.h"
#include "../../glut.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace applications {

namespace {
    const double kGridPadding = 28.0;
    const double kHudMargin = 14.0;
    const float kGridPointSize = 8.5f;
    const float kFittedCircleLineWidth = 2.6f;
    const float kFittedEllipseLineWidth = 2.6f;

    std::string formatReal(double value, int decimals = 2)
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(decimals) << value;
        return oss.str();
    }
}

BestFitApp::BestFitApp()
    : _grid(geometry::Grid::kDefaultRows, geometry::Grid::kDefaultCols)
    , _hasCircleResult(false)
    , _hasEllipseResult(false)
    , _windowWidth(kDefaultWindowWidth)
    , _windowHeight(kDefaultWindowHeight)
    , _panelLeft(616.0)
    , _panelWidth(270.0)
    , _statusText("Ready - Click grid points, then press G or E")
    , _statusIsError(false)
{
    updateGridLayout();
}

std::string BestFitApp::windowTitle() const
{
    return "Problem 2 & Extra Credit: Best-Fit Circle & Ellipse";
}

void BestFitApp::clearAll()
{
    _grid.clearSelection();
    _circleResult = algorithms::CircleFitResult();
    _ellipseResult = algorithms::EllipseFitResult();
    _hasCircleResult = false;
    _hasEllipseResult = false;
    _statusText = "Cleared - Click grid points, then press G or E";
    _statusIsError = false;
}

void BestFitApp::fitCircle()
{
    const std::vector<geometry::Point2D> selected = _grid.selectedCanvasPoints();
    _circleResult = algorithms::CircleFitter::fit(selected);
    _hasCircleResult = true;
    _statusText = _circleResult.statusMessage;
    _statusIsError = !_circleResult.valid;
}

void BestFitApp::fitEllipse()
{
    const std::vector<geometry::Point2D> selected = _grid.selectedCanvasPoints();
    _ellipseResult = algorithms::EllipseFitter::fit(selected);
    _hasEllipseResult = true;
    _statusText = _ellipseResult.statusMessage;
    _statusIsError = !_ellipseResult.valid;
}

void BestFitApp::updateGridLayout()
{
    const double w = static_cast<double>((std::max)(320, _windowWidth));
    const double h = static_cast<double>((std::max)(240, _windowHeight));

    _panelWidth = (w >= 640.0) ? 270.0 : (std::max)(180.0, w * 0.34);
    _panelLeft = w - _panelWidth - kHudMargin;

    const double gridRegionW = (std::max)(100.0, _panelLeft - 2.0 * kGridPadding);
    const double gridRegionH = (std::max)(100.0, h - 2.0 * kGridPadding);

    _grid.configureCanvasLayout(kGridPadding, kGridPadding, gridRegionW, gridRegionH, true);

    if (_hasCircleResult && _circleResult.valid) {
        fitCircle();
    }
    if (_hasEllipseResult && _ellipseResult.valid) {
        fitEllipse();
    }
}

void BestFitApp::onResize(int width, int height)
{
    _windowWidth = width;
    _windowHeight = height;
    updateGridLayout();
}

void BestFitApp::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const geometry::Point2D mousePt(static_cast<double>(x), static_cast<double>(y));
    const double minSpacing = (std::min)(_grid.spacingX(), _grid.spacingY());
    const double pickRadius = 0.70 * minSpacing;

    geometry::GridIndex nearestIdx;
    if (_grid.findNearestPointWithinRadius(mousePt, pickRadius, nearestIdx)) {
        _grid.togglePoint(nearestIdx);

        // Invalidate both fitted geometries whenever selection changes
        if (_hasCircleResult) {
            _hasCircleResult = false;
            _circleResult = algorithms::CircleFitResult();
        }
        if (_hasEllipseResult) {
            _hasEllipseResult = false;
            _ellipseResult = algorithms::EllipseFitResult();
        }
        _statusText = "Points updated (" + std::to_string(_grid.selectedCount()) + ") - Press G or E";
        _statusIsError = false;
    }
}

void BestFitApp::onMouseMove(int x, int y)
{
    (void)x;
    (void)y;
}

void BestFitApp::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key) {
    case 'g':
    case 'G':
        fitCircle();
        break;
    case 'e':
    case 'E':
        fitEllipse();
        break;
    case 'c':
    case 'C':
        clearAll();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}

void BestFitApp::onRender(const graphics::Renderer& renderer)
{
    renderer.drawRectOutline(
        _grid.originX() - 12.0,
        _grid.originY() - 12.0,
        _grid.gridWidth() + 24.0,
        _grid.gridHeight() + 24.0,
        1.0f,
        graphics::palette::kPanelBorder);

    renderer.drawGrid(
        _grid,
        kGridPointSize,
        graphics::palette::kGridGray,
        graphics::palette::kSelectedBlue);

    // Draw best-fit circle (green)
    if (_hasCircleResult && _circleResult.valid) {
        renderer.drawCircle(
            _circleResult.circle,
            kFittedCircleLineWidth,
            graphics::palette::kFitGreen,
            200);

        renderer.drawCrosshair(
            _circleResult.circle.center(),
            8.0,
            1.8f,
            graphics::palette::kTextDark);
        renderer.drawPoint(
            _circleResult.circle.center(),
            7.0f,
            graphics::palette::kFitGreen);
    }

    // Draw best-fit ellipse (magenta/purple)
    if (_hasEllipseResult && _ellipseResult.valid) {
        renderer.drawEllipse(
            _ellipseResult.ellipse,
            kFittedEllipseLineWidth,
            graphics::palette::kEllipsePurple,
            220);

        renderer.drawCrosshair(
            _ellipseResult.ellipse.center(),
            8.0,
            1.8f,
            graphics::palette::kTextDark);
        renderer.drawPoint(
            _ellipseResult.ellipse.center(),
            7.0f,
            graphics::palette::kEllipsePurple);
    }

    renderHudPanel(renderer);
}

void BestFitApp::renderHudPanel(const graphics::Renderer& renderer) const
{
    const double panelTop = kHudMargin;
    const double panelHeight = (std::max)(240.0, static_cast<double>(_windowHeight) - 2.0 * kHudMargin);

    renderer.drawFilledRect(_panelLeft, panelTop, _panelWidth, panelHeight, graphics::palette::kPanelBg);
    renderer.drawRectOutline(_panelLeft, panelTop, _panelWidth, panelHeight, 1.0f, graphics::palette::kPanelBorder);

    const double tx = _panelLeft + 14.0;
    double ty = panelTop + 26.0;
    const double lineStep = 17.0;

    renderer.drawText(tx, ty, "BEST-FIT GEOMETRY", graphics::palette::kTextDark, true);
    ty += 19.0;
    renderer.drawText(tx, ty, "Problem 2 (Circle) & Extra (Ellipse)", graphics::palette::kTextMuted);
    ty += 12.0;
    renderer.drawLine(
        geometry::Point2D(tx, ty),
        geometry::Point2D(_panelLeft + _panelWidth - 14.0, ty),
        1.0f,
        graphics::palette::kPanelBorder);
    ty += 19.0;

    renderer.drawText(
        tx,
        ty,
        "Selected Points: " + std::to_string(_grid.selectedCount()),
        graphics::palette::kSelectedBlue);
    ty += lineStep + 4.0;

    // Circle Parameters
    renderer.drawText(tx, ty, "CIRCLE PARAMETERS (G)", graphics::palette::kFitGreen);
    ty += lineStep;
    if (_hasCircleResult && _circleResult.valid) {
        renderer.drawText(tx, ty, "Center: (" + formatReal(_circleResult.circle.cx()) + ", " + formatReal(_circleResult.circle.cy()) + ")", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Radius: " + formatReal(_circleResult.circle.radius()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "RMS / Max: " + formatReal(_circleResult.rmsResidual, 3) + " / " + formatReal(_circleResult.maxAbsResidual, 3) + " px", graphics::palette::kTextDark);
    } else {
        renderer.drawText(tx, ty, "Center: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Radius: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "RMS / Max: --", graphics::palette::kTextMuted);
    }

    ty += lineStep + 5.0;

    // Ellipse Parameters
    renderer.drawText(tx, ty, "ELLIPSE PARAMETERS (E)", graphics::palette::kEllipsePurple);
    ty += lineStep;
    if (_hasEllipseResult && _ellipseResult.valid) {
        const double rotDeg = math::radiansToDegrees(_ellipseResult.ellipse.rotationRad());
        renderer.drawText(tx, ty, "Center X:       " + formatReal(_ellipseResult.ellipse.cx()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Center Y:       " + formatReal(_ellipseResult.ellipse.cy()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Major Axis:     " + formatReal(_ellipseResult.ellipse.majorAxisLength()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Minor Axis:     " + formatReal(_ellipseResult.ellipse.minorAxisLength()) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Rotation Angle: " + formatReal(rotDeg, 2) + " deg", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "RMS Residual:   " + formatReal(_ellipseResult.rmsResidual, 3) + " px", graphics::palette::kTextDark);
        ty += lineStep;
        renderer.drawText(tx, ty, "Max Residual:   " + formatReal(_ellipseResult.maxAbsResidual, 3) + " px", graphics::palette::kTextDark);
    } else {
        renderer.drawText(tx, ty, "Center X:       --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Center Y:       --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Major Axis:     --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Minor Axis:     --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Rotation Angle: --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "RMS Residual:   --", graphics::palette::kTextMuted);
        ty += lineStep;
        renderer.drawText(tx, ty, "Max Residual:   --", graphics::palette::kTextMuted);
    }

    ty += lineStep + 6.0;
    renderer.drawText(tx, ty, "Algorithm Status:", graphics::palette::kTextMuted);
    ty += 15.0;
    renderer.drawWrappedText(
        tx,
        ty,
        _panelWidth - 28.0,
        15.0,
        _statusText,
        _statusIsError ? graphics::palette::kBoundRed : graphics::palette::kTextDark);

    // Legend & Controls anchored at bottom
    double ly = panelTop + panelHeight - 186.0;
    renderer.drawLine(
        geometry::Point2D(tx, ly),
        geometry::Point2D(_panelLeft + _panelWidth - 14.0, ly),
        1.0f,
        graphics::palette::kPanelBorder);
    ly += 18.0;
    renderer.drawText(tx, ly, "LEGEND", graphics::palette::kTextDark);
    ly += 16.0;
    renderer.drawPoint(geometry::Point2D(tx + 5.0, ly - 4.0), 7.0f, graphics::palette::kGridGray);
    renderer.drawText(tx + 16.0, ly, "Unselected Grid Point", graphics::palette::kTextMuted);
    ly += 16.0;
    renderer.drawPoint(geometry::Point2D(tx + 5.0, ly - 4.0), 7.0f, graphics::palette::kSelectedBlue);
    renderer.drawText(tx + 16.0, ly, "Selected Grid Point", graphics::palette::kTextMuted);
    ly += 16.0;
    renderer.drawLine(geometry::Point2D(tx, ly - 4.0), geometry::Point2D(tx + 12.0, ly - 4.0), 2.5f, graphics::palette::kFitGreen);
    renderer.drawText(tx + 16.0, ly, "Best-Fit Circle & Center", graphics::palette::kTextMuted);
    ly += 16.0;
    renderer.drawLine(geometry::Point2D(tx, ly - 4.0), geometry::Point2D(tx + 12.0, ly - 4.0), 2.5f, graphics::palette::kEllipsePurple);
    renderer.drawText(tx + 16.0, ly, "Best-Fit Ellipse & Center", graphics::palette::kTextMuted);

    ly += 22.0;
    renderer.drawText(tx, ly, "CONTROLS", graphics::palette::kTextDark);
    ly += 16.0;
    renderer.drawText(tx, ly, "Click: Toggle Point  |  C: Clear", graphics::palette::kTextMuted);
    ly += 15.0;
    renderer.drawText(tx, ly, "G: Fit Circle   |   E: Fit Ellipse", graphics::palette::kTextMuted);
    ly += 15.0;
    renderer.drawText(tx, ly, "1/2: Mode   |   ESC: Exit", graphics::palette::kTextMuted);
}

} // namespace applications
