#include "Renderer.h"
#include "../utilities/MathUtils.h"
#include "../../glut.h"
#include <cmath>

namespace graphics {

Renderer::Renderer()
    : _width(0)
    , _height(0)
{
}

void Renderer::setViewportSize(int width, int height)
{
    _width = width;
    _height = height;
}

double Renderer::toGlY(double canvasY) const
{
    return static_cast<double>(_height) - canvasY;
}

void Renderer::drawPoint(const geometry::Point2D& pt, float pointSize, const Color& color) const
{
    if (!pt.isFinite()) {
        return;
    }
    glPointSize(pointSize);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_POINTS);
    glVertex2d(pt.x() + 0.5, toGlY(pt.y()) + 0.5);
    glEnd();
}

void Renderer::drawGrid(
    const geometry::Grid& grid,
    float pointSize,
    const Color& unselectedColor,
    const Color& selectedColor) const
{
    if (!grid.isLayoutValid()) {
        return;
    }

    glPointSize(pointSize);

    // Draw unselected (gray) points first
    glColor3ub(unselectedColor.r, unselectedColor.g, unselectedColor.b);
    glBegin(GL_POINTS);
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (!grid.isSelected(r, c)) {
                const geometry::Point2D pt = grid.gridToCanvas(r, c);
                glVertex2d(pt.x() + 0.5, toGlY(pt.y()) + 0.5);
            }
        }
    }
    glEnd();

    // Draw selected (blue) points on top
    glColor3ub(selectedColor.r, selectedColor.g, selectedColor.b);
    glBegin(GL_POINTS);
    for (int r = 0; r < grid.rows(); ++r) {
        for (int c = 0; c < grid.cols(); ++c) {
            if (grid.isSelected(r, c)) {
                const geometry::Point2D pt = grid.gridToCanvas(r, c);
                glVertex2d(pt.x() + 0.5, toGlY(pt.y()) + 0.5);
            }
        }
    }
    glEnd();
}

void Renderer::drawCircle(
    const geometry::Circle& circle,
    float lineWidth,
    const Color& color,
    int segments) const
{
    if (!circle.isValid() || segments < 12) {
        return;
    }

    glLineWidth(lineWidth);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_LINE_LOOP);
    const double delta = math::kTwoPi / static_cast<double>(segments);
    for (int i = 0; i < segments; ++i) {
        const geometry::Point2D p = circle.pointAtAngle(static_cast<double>(i) * delta);
        glVertex2d(p.x() + 0.5, toGlY(p.y()) + 0.5);
    }
    glEnd();
}

void Renderer::drawEllipse(
    const geometry::Ellipse& ellipse,
    float lineWidth,
    const Color& color,
    int segments) const
{
    if (!ellipse.isValid() || segments < 12) {
        return;
    }

    glLineWidth(lineWidth);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_LINE_LOOP);
    const double delta = math::kTwoPi / static_cast<double>(segments);
    for (int i = 0; i < segments; ++i) {
        const geometry::Point2D p = ellipse.pointAtParameter(static_cast<double>(i) * delta);
        glVertex2d(p.x() + 0.5, toGlY(p.y()) + 0.5);
    }
    glEnd();
}

void Renderer::drawCrosshair(
    const geometry::Point2D& center,
    double armLength,
    float lineWidth,
    const Color& color) const
{
    if (!center.isFinite() || armLength <= 0.0) {
        return;
    }
    const double cx = center.x() + 0.5;
    const double cy = toGlY(center.y()) + 0.5;

    glLineWidth(lineWidth);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_LINES);
    glVertex2d(cx - armLength, cy);
    glVertex2d(cx + armLength, cy);
    glVertex2d(cx, cy - armLength);
    glVertex2d(cx, cy + armLength);
    glEnd();
}

void Renderer::drawLine(
    const geometry::Point2D& a,
    const geometry::Point2D& b,
    float lineWidth,
    const Color& color) const
{
    if (!a.isFinite() || !b.isFinite()) {
        return;
    }
    glLineWidth(lineWidth);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_LINES);
    glVertex2d(a.x() + 0.5, toGlY(a.y()) + 0.5);
    glVertex2d(b.x() + 0.5, toGlY(b.y()) + 0.5);
    glEnd();
}

void Renderer::drawFilledRect(
    double left,
    double top,
    double width,
    double height,
    const Color& color) const
{
    const double glTop = toGlY(top);
    const double glBottom = toGlY(top + height);

    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_QUADS);
    glVertex2d(left, glTop);
    glVertex2d(left + width, glTop);
    glVertex2d(left + width, glBottom);
    glVertex2d(left, glBottom);
    glEnd();
}

void Renderer::drawRectOutline(
    double left,
    double top,
    double width,
    double height,
    float lineWidth,
    const Color& color) const
{
    const double glTop = toGlY(top);
    const double glBottom = toGlY(top + height);

    glLineWidth(lineWidth);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_LINE_LOOP);
    glVertex2d(left, glTop);
    glVertex2d(left + width, glTop);
    glVertex2d(left + width, glBottom);
    glVertex2d(left, glBottom);
    glEnd();
}

void Renderer::drawText(
    double x,
    double y,
    const std::string& text,
    const Color& color,
    bool largeFont) const
{
    if (text.empty()) {
        return;
    }
    if (x < 0.0 || x >= static_cast<double>(_width) ||
        y < 0.0 || y >= static_cast<double>(_height)) {
        return;
    }

    glColor3ub(color.r, color.g, color.b);
    glRasterPos2d(x, toGlY(y));
    void* font = largeFont ? GLUT_BITMAP_HELVETICA_18 : GLUT_BITMAP_HELVETICA_12;
    for (size_t i = 0; i < text.size(); ++i) {
        glutBitmapCharacter(font, text[i]);
    }
}

void Renderer::drawWrappedText(
    double x,
    double y,
    double maxWidth,
    double lineHeight,
    const std::string& text,
    const Color& color) const
{
    if (text.empty() || maxWidth <= 0.0) {
        return;
    }
    void* font = GLUT_BITMAP_HELVETICA_12;
    double curY = y;
    size_t start = 0;

    while (start < text.size()) {
        size_t lineEnd = start;
        size_t lastSpace = std::string::npos;
        int curWidth = 0;

        while (lineEnd < text.size()) {
            const unsigned char ch = static_cast<unsigned char>(text[lineEnd]);
            if (ch == '\n') {
                lastSpace = lineEnd;
                break;
            }
            curWidth += glutBitmapWidth(font, ch);
            if (static_cast<double>(curWidth) > maxWidth && lineEnd > start) {
                break;
            }
            if (ch == ' ') {
                lastSpace = lineEnd;
            }
            ++lineEnd;
        }

        size_t emitEnd = lineEnd;
        size_t nextStart = lineEnd;
        if (lineEnd < text.size() && text[lineEnd] == '\n') {
            emitEnd = lineEnd;
            nextStart = lineEnd + 1;
        } else if (lineEnd < text.size() && lastSpace != std::string::npos && lastSpace > start) {
            emitEnd = lastSpace;
            nextStart = lastSpace + 1;
        }

        drawText(x, curY, text.substr(start, emitEnd - start), color, false);
        curY += lineHeight;
        start = nextStart;
    }
}

} // namespace graphics
