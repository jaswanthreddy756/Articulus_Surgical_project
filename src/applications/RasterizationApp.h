#ifndef APPLICATIONS_RASTERIZATIONAPP_H
#define APPLICATIONS_RASTERIZATIONAPP_H

#include "IApplication.h"
#include "../algorithms/CircleRasterizer.h"
#include "../core/Circle.h"
#include "../core/Grid.h"
#include <string>

namespace applications {

//! Problem 1 Application: Interactive Circle Rasterization on a 20x20 Grid.
class RasterizationApp : public IApplication
{
public:
    static const int kDefaultWindowWidth = 900;
    static const int kDefaultWindowHeight = 660;

    RasterizationApp();

    std::string windowTitle() const override;
    void onResize(int width, int height) override;
    void onRender(const graphics::Renderer& renderer) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

    //! Resets grid selections, circles, and status to initial state.
    void reset();

    const geometry::Grid& grid() const { return _grid; }
    const algorithms::RasterizationResult& result() const { return _result; }
    bool hasResult() const { return _hasResult; }

private:
    void updateGridLayout();
    void renderHudPanel(const graphics::Renderer& renderer) const;

    geometry::Grid _grid;
    geometry::Circle _liveCircle;
    algorithms::RasterizationResult _result;

    bool _isDragging;
    bool _hasResult;
    int _windowWidth;
    int _windowHeight;
    double _panelLeft;
    double _panelWidth;
    std::string _statusText;
};

} // namespace applications

#endif // APPLICATIONS_RASTERIZATIONAPP_H
