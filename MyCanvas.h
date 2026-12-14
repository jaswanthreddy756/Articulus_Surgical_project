#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "src/applications/IApplication.h"
#include "src/graphics/Renderer.h"
#include <memory>

enum class AppMode
{
    Problem1Rasterization = 1,
    Problem2BestFit = 2
};

class MyCanvas : public Canvas
{
public:
    MyCanvas();
    explicit MyCanvas(AppMode initialMode);
    explicit MyCanvas(std::unique_ptr<applications::IApplication> app);
    virtual ~MyCanvas();

    void setMode(AppMode mode);
    AppMode currentMode() const { return _mode; }
    std::string activeWindowTitle() const;

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;

private:
    static std::unique_ptr<applications::IApplication> createAppForMode(AppMode mode);

    AppMode _mode;
    std::unique_ptr<applications::IApplication> _app;
    graphics::Renderer _renderer;
    GLuint _lastWidth;
    GLuint _lastHeight;
};

#endif // MyCanvas_h
