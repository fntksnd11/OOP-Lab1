#pragma once
#include "../common/protocol.h"
#include <string>
#include <vector>

class Object2Window {
private:
    struct Point {
        int x;
        int y;
    };

    HINSTANCE m_hInstance;
    HWND      m_hWnd;
    HWND      m_hEdit;
    HFONT     m_hFont;

    std::vector<Point> m_points;

    static LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

    bool    OnCreate();
    void    OnSize();
    void    OnDestroy();
    LRESULT OnCopyData(HWND hSender, const COPYDATASTRUCT* pData);

    void Generate(const protocol::GenerateRequest& req);
    void ShowPoints();
    bool CopyToClipboard();
    bool OpenClipboardWithRetry();

public:
    explicit Object2Window(HINSTANCE hInstance);
    ~Object2Window();
    Object2Window(const Object2Window&) = delete;
    Object2Window& operator=(const Object2Window&) = delete;

    bool Initialize();
    int  Run();
};
