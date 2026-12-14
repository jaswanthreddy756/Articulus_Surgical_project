#ifndef APPLICATIONS_IAPPLICATION_H
#define APPLICATIONS_IAPPLICATION_H

#include "../graphics/Renderer.h"
#include <string>

namespace applications {

//! Abstract controller interface decoupling application mode logic from Canvas/GLUT.
class IApplication
{
public:
    virtual ~IApplication() {}

    virtual std::string windowTitle() const = 0;
    virtual void onResize(int width, int height) = 0;
    virtual void onRender(const graphics::Renderer& renderer) = 0;
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    virtual void onMouseMove(int x, int y) = 0;
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
};

} // namespace applications

#endif // APPLICATIONS_IAPPLICATION_H
