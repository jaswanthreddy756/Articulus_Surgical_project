#ifndef APPLICATIONS_BESTFITAPP_H
#define APPLICATIONS_BESTFITAPP_H

#include "IApplication.h"
#include "../algorithms/CircleFitter.h"
#include "../algorithms/EllipseFitter.h"
#include "../core/Grid.h"
#include <string>

namespace applications {

//! Problem 2 & Extra Credit Application:
//! Interactive Grid Selection, Best-Fit Circle (G), and Best-Fit Ellipse (E).
class BestFitApp : public IApplication
{
public:
    static const int kDefaultWindowWidth = 900;
    static const int kDefaultWindowHeight = 660;

    BestFitApp();

    std::string windowTitle() const override;
    void onResize(int width, int height) override;
    void onRender(const graphics::Renderer& renderer) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

    void clearAll();
    void fitCircle();
    void fitEllipse();

    const geometry::Grid& grid() const { return _grid; }
    const algorithms::CircleFitResult& circleResult() const { return _circleResult; }
    const algorithms::EllipseFitResult& ellipseResult() const { return _ellipseResult; }
    bool hasCircleResult() const { return _hasCircleResult; }
    bool hasEllipseResult() const { return _hasEllipseResult; }

private:
    void updateGridLayout();
    void renderHudPanel(const graphics::Renderer& renderer) const;

    geometry::Grid _grid;
    algorithms::CircleFitResult _circleResult;
    algorithms::EllipseFitResult _ellipseResult;

    bool _hasCircleResult;
    bool _hasEllipseResult;
    int _windowWidth;
    int _windowHeight;
    double _panelLeft;
    double _panelWidth;
    std::string _statusText;
    bool _statusIsError;
};

} // namespace applications

#endif // APPLICATIONS_BESTFITAPP_H
