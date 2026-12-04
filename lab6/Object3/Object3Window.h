#pragma once
#include "../common/protocol.h"
#include <vector>

class Object3Window {
private:
    struct Point {
        int x;
        int y;
    };

    HINSTANCE m_hInstance;
    HWND      m_hWnd;

    std::vector<Point> m_points;

    static LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

    void OnSize();
    void OnPaint();
    void OnReadCommand(HWND hLab6);
    void OnDestroy();

    bool LoadFromClipboard(std::vector<Point>& points);
    bool OpenClipboardWithRetry();
    void UpdateTitle();
    void DrawGraph(HDC hdc, int width, int height);

public:
    explicit Object3Window(HINSTANCE hInstance);
    Object3Window(const Object3Window&) = delete;
    Object3Window& operator=(const Object3Window&) = delete;

    bool Initialize();
    int  Run();
};
