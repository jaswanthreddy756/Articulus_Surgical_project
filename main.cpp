#include "MyCanvas.h"
#include "src/applications/RasterizationApp.h"
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

enum MenuAction
{
    kMenuMode1 = 1,
    kMenuMode2 = 2,
    kMenuExit = 99
};

void onContextMenu(int value)
{
    MyCanvas* canvas = dynamic_cast<MyCanvas*>(&Canvas::GetInstance());
    if (canvas == nullptr) {
        return;
    }
    switch (value) {
    case kMenuMode1:
        canvas->setMode(AppMode::Problem1Rasterization);
        break;
    case kMenuMode2:
        canvas->setMode(AppMode::Problem2BestFit);
        break;
    case kMenuExit:
        std::exit(0);
        break;
    default:
        break;
    }
}

AppMode parseModeArg(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "2" || arg == "-2" || arg == "--mode=2") {
            return AppMode::Problem2BestFit;
        }
        if (arg == "--mode" && i + 1 < argc) {
            const std::string nextArg(argv[i + 1]);
            if (nextArg == "2") {
                return AppMode::Problem2BestFit;
            }
        }
    }
    return AppMode::Problem1Rasterization;
}

} // namespace

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    const AppMode initialMode = parseModeArg(argc, argv);
    std::cout << "C++ Computational Geometry Assignment\n"
              << "  Launch modes: --mode=1 (Circle Rasterization) | --mode=2 (Best-Fit Circle & Ellipse)\n"
              << "  In-window switch: Press '1' or '2' (or right-click menu)\n";

    MyCanvas* canvas = new MyCanvas(initialMode);
    canvas->create(
        applications::RasterizationApp::kDefaultWindowWidth,
        applications::RasterizationApp::kDefaultWindowHeight,
        canvas->activeWindowTitle());

    glutCreateMenu(onContextMenu);
    glutAddMenuEntry("Mode 1: Circle Rasterization", kMenuMode1);
    glutAddMenuEntry("Mode 2: Best-Fit Circle & Ellipse", kMenuMode2);
    glutAddMenuEntry("Exit", kMenuExit);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    glutMainLoop();
    return 0;
}
