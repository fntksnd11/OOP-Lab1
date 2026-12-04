#include "Object2Window.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    Object2Window app(hInstance);
    if (!app.Initialize()) {
        return -1;
    }
    return app.Run();
}
