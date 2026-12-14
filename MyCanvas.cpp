#include "MyCanvas.h"
#include "src/applications/BestFitApp.h"
#include "src/applications/RasterizationApp.h"

MyCanvas::MyCanvas()
    : _mode(AppMode::Problem1Rasterization)
    , _app(createAppForMode(AppMode::Problem1Rasterization))
    , _lastWidth(0)
    , _lastHeight(0)
{
}

MyCanvas::MyCanvas(AppMode initialMode)
    : _mode(initialMode)
    , _app(createAppForMode(initialMode))
    , _lastWidth(0)
    , _lastHeight(0)
{
}

MyCanvas::MyCanvas(std::unique_ptr<applications::IApplication> app)
    : _mode(AppMode::Problem1Rasterization)
    , _app(std::move(app))
    , _lastWidth(0)
    , _lastHeight(0)
{
    if (!_app) {
        _app = createAppForMode(_mode);
    }
}

MyCanvas::~MyCanvas()
{
}

std::unique_ptr<applications::IApplication> MyCanvas::createAppForMode(AppMode mode)
{
    if (mode == AppMode::Problem2BestFit) {
        return std::unique_ptr<applications::IApplication>(new applications::BestFitApp());
    }
    return std::unique_ptr<applications::IApplication>(new applications::RasterizationApp());
}

std::string MyCanvas::activeWindowTitle() const
{
    return _app ? _app->windowTitle() : "C++ Coding Challenge";
}

void MyCanvas::setMode(AppMode mode)
{
    _mode = mode;
    _app = createAppForMode(mode);
    _lastWidth = 0;
    _lastHeight = 0;
    if (_width > 0 && _height > 0 && _app) {
        _renderer.setViewportSize(static_cast<int>(_width), static_cast<int>(_height));
        _app->onResize(static_cast<int>(_width), static_cast<int>(_height));
        _lastWidth = _width;
        _lastHeight = _height;
    }
    glutSetWindowTitle(activeWindowTitle().c_str());
    refresh();
}

void MyCanvas::display()
{
    clear();

    if (_app) {
        if (_width != _lastWidth || _height != _lastHeight) {
            _lastWidth = _width;
            _lastHeight = _height;
            _renderer.setViewportSize(static_cast<int>(_width), static_cast<int>(_height));
            _app->onResize(static_cast<int>(_width), static_cast<int>(_height));
        }
        _app->onRender(_renderer);
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (_app) {
        _app->onMouseButton(button, state, x, y);
    }
    refresh();
}

void MyCanvas::onMouseMove(int x, int y)
{
    if (_app) {
        _app->onMouseMove(x, y);
    }
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    if (key == '1') {
        setMode(AppMode::Problem1Rasterization);
        return;
    }
    if (key == '2') {
        setMode(AppMode::Problem2BestFit);
        return;
    }

    if (_app) {
        _app->onKeyboard(key, x, y);
    }
    refresh();
}
