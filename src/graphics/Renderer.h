#ifndef GRAPHICS_RENDERER_H
#define GRAPHICS_RENDERER_H

#include "../core/Circle.h"
#include "../core/Ellipse.h"
#include "../core/Grid.h"
#include "../core/Point2D.h"
#include <string>

namespace graphics {

struct Color
{
    unsigned char r;
    unsigned char g;
    unsigned char b;

    Color() : r(0), g(0), b(0) {}
    Color(unsigned char red, unsigned char green, unsigned char blue)
        : r(red), g(green), b(blue) {}
};

//! Color palette for the engineering visualization UI.
namespace palette {
    static const Color kWhite(255, 255, 255);
    static const Color kGridGray(145, 145, 145);
    static const Color kSelectedBlue(20, 95, 225);
    static const Color kOriginalBlue(15, 85, 215);
    static const Color kBoundRed(215, 35, 35);
    static const Color kFitGreen(20, 155, 65);
    static const Color kEllipsePurple(145, 45, 185);
    static const Color kPanelBg(246, 248, 252);
    static const Color kPanelBorder(205, 212, 224);
    static const Color kTextDark(30, 36, 48);
    static const Color kTextMuted(95, 105, 122);
    static const Color kCrosshairDark(25, 60, 140);
}

//! OpenGL/GLUT 2D renderer preserving the upper-left origin canvas coordinate system
//! (X increases right, Y increases down).
class Renderer
{
public:
    Renderer();

    void setViewportSize(int width, int height);
    int width() const { return _width; }
    int height() const { return _height; }

    void drawPoint(const geometry::Point2D& pt, float pointSize, const Color& color) const;
    void drawGrid(
        const geometry::Grid& grid,
        float pointSize,
        const Color& unselectedColor,
        const Color& selectedColor) const;

    void drawCircle(
        const geometry::Circle& circle,
        float lineWidth,
        const Color& color,
        int segments = 180) const;

    void drawEllipse(
        const geometry::Ellipse& ellipse,
        float lineWidth,
        const Color& color,
        int segments = 180) const;

    void drawCrosshair(
        const geometry::Point2D& center,
        double armLength,
        float lineWidth,
        const Color& color) const;

    void drawLine(
        const geometry::Point2D& a,
        const geometry::Point2D& b,
        float lineWidth,
        const Color& color) const;

    void drawFilledRect(
        double left,
        double top,
        double width,
        double height,
        const Color& color) const;

    void drawRectOutline(
        double left,
        double top,
        double width,
        double height,
        float lineWidth,
        const Color& color) const;

    void drawText(
        double x,
        double y,
        const std::string& text,
        const Color& color,
        bool largeFont = false) const;

    void drawWrappedText(
        double x,
        double y,
        double maxWidth,
        double lineHeight,
        const std::string& text,
        const Color& color) const;

private:
    double toGlY(double canvasY) const;

    int _width;
    int _height;
};

} // namespace graphics

#endif // GRAPHICS_RENDERER_H
