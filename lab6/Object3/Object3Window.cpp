#include "Object3Window.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <sstream>
#include <string>

namespace {
    const wchar_t* const kTitleBase = L"Object3 - графік y=f(x)";

    double NiceStep(double rawStep) {
        if (rawStep <= 0) return 1;
        double mag = std::pow(10.0, std::floor(std::log10(rawStep)));
        double f = rawStep / mag;
        double nice;
        if (f <= 1.0) nice = 1.0;
        else if (f <= 2.0) nice = 2.0;
        else if (f <= 5.0) nice = 5.0;
        else nice = 10.0;
        return nice * mag;
    }

    std::wstring FormatTick(double value, double step) {
        int decimals = 0;
        if (step < 1.0) decimals = static_cast<int>(std::ceil(-std::log10(step) - 1e-9));
        if (decimals < 0) decimals = 0;
        if (decimals > 6) decimals = 6;
        if (std::fabs(value) < step * 1e-6) value = 0;

        wchar_t buf[64];
        swprintf(buf, 64, L"%.*f", decimals, value);
        return buf;
    }

    int Round(double v) {
        return static_cast<int>(std::lround(v));
    }
}

Object3Window::Object3Window(HINSTANCE hInstance)
    : m_hInstance(hInstance), m_hWnd(nullptr) {
}

bool Object3Window::Initialize() {
    HWND hOther = FindWindow(protocol::kObject3Class, nullptr);
    if (hOther) {
        if (IsIconic(hOther)) ShowWindow(hOther, SW_RESTORE);
        SetForegroundWindow(hOther);
        return false;
    }

    WNDCLASSEX wcex = { sizeof(WNDCLASSEX) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = Object3Window::WindowProc;
    wcex.hInstance = m_hInstance;
    wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = nullptr;
    wcex.lpszClassName = protocol::kObject3Class;

    if (!RegisterClassEx(&wcex)) return false;

    m_hWnd = CreateWindow(
        protocol::kObject3Class, kTitleBase,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, 700, 600,
        nullptr, nullptr, m_hInstance, this);

    if (!m_hWnd) return false;

    ShowWindow(m_hWnd, SW_SHOW);
    UpdateWindow(m_hWnd);
    return true;
}

int Object3Window::Run() {
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK Object3Window::WindowProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    Object3Window* pThis = reinterpret_cast<Object3Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

    if (msg == WM_CREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lp);
        pThis = reinterpret_cast<Object3Window*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        pThis->m_hWnd = hWnd;
    }

    if (!pThis) return DefWindowProc(hWnd, msg, wp, lp);
    return pThis->HandleMessage(hWnd, msg, wp, lp);
}

LRESULT Object3Window::HandleMessage(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        OnSize();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        OnPaint();
        return 0;

    case protocol::kMsgObject3Read:
        OnReadCommand(reinterpret_cast<HWND>(wp));
        return 0;

    case WM_DESTROY:
        OnDestroy();
        return 0;
    }
    return DefWindowProc(hWnd, msg, wp, lp);
}

void Object3Window::OnSize() {
    InvalidateRect(m_hWnd, nullptr, FALSE);
}

void Object3Window::OnDestroy() {
    PostQuitMessage(0);
}

void Object3Window::OnReadCommand(HWND hLab6) {
    std::vector<Point> points;
    bool ok = LoadFromClipboard(points);

    if (ok) {
        std::sort(points.begin(), points.end(), [](const Point& a, const Point& b) {
            if (a.x != b.x) return a.x < b.x;
            return a.y < b.y;
        });
        m_points = points;
        UpdateTitle();
        InvalidateRect(m_hWnd, nullptr, FALSE);
        UpdateWindow(m_hWnd);
    }

    if (hLab6 && IsWindow(hLab6)) {
        PostMessage(hLab6, protocol::kMsgObject3Done,
            ok ? protocol::kStatusOk : protocol::kStatusError,
            ok ? static_cast<LPARAM>(m_points.size()) : 0);
    }
}

bool Object3Window::LoadFromClipboard(std::vector<Point>& points) {
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return false;
    if (!OpenClipboardWithRetry()) return false;

    std::wstring text;
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        const wchar_t* p = static_cast<const wchar_t*>(GlobalLock(hData));
        if (p) {
            text = p;
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();

    std::wistringstream in(text);
    int x = 0, y = 0;
    while (in >> x >> y) {
        Point p;
        p.x = x;
        p.y = y;
        points.push_back(p);
    }
    return !points.empty();
}

bool Object3Window::OpenClipboardWithRetry() {
    for (int i = 0; i < 20; ++i) {
        if (OpenClipboard(m_hWnd)) return true;
        Sleep(30);
    }
    return false;
}

void Object3Window::UpdateTitle() {
    std::wstring title = std::wstring(kTitleBase) + L" (точок: " + std::to_wstring(m_points.size()) + L")";
    SetWindowText(m_hWnd, title.c_str());
}

void Object3Window::OnPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(m_hWnd, &ps);

    RECT rc;
    GetClientRect(m_hWnd, &rc);
    int w = rc.right;
    int h = rc.bottom;

    if (w > 0 && h > 0) {
        HDC hMem = CreateCompatibleDC(hdc);
        HBITMAP hBmp = CreateCompatibleBitmap(hdc, w, h);
        HGDIOBJ hOldBmp = SelectObject(hMem, hBmp);

        FillRect(hMem, &rc, (HBRUSH)GetStockObject(WHITE_BRUSH));
        DrawGraph(hMem, w, h);
        BitBlt(hdc, 0, 0, w, h, hMem, 0, 0, SRCCOPY);

        SelectObject(hMem, hOldBmp);
        DeleteObject(hBmp);
        DeleteDC(hMem);
    }
    EndPaint(m_hWnd, &ps);
}

void Object3Window::DrawGraph(HDC hdc, int width, int height) {
    SetBkMode(hdc, TRANSPARENT);
    HGDIOBJ hOldFont = SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));

    RECT plot = { 70, 30, width - 30, height - 45 };
    if (plot.right - plot.left < 60 || plot.bottom - plot.top < 60) {
        SelectObject(hdc, hOldFont);
        return;
    }

    if (m_points.empty()) {
        RECT all = { 0, 0, width, height };
        DrawText(hdc, L"Немає даних. Чекаємо команду від Lab6...", -1, &all,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, hOldFont);
        return;
    }

    double xMin = m_points.front().x;
    double xMax = m_points.back().x;
    double yMin = m_points.front().y;
    double yMax = m_points.front().y;
    for (size_t i = 1; i < m_points.size(); ++i) {
        yMin = std::min(yMin, static_cast<double>(m_points[i].y));
        yMax = std::max(yMax, static_cast<double>(m_points[i].y));
    }
    if (xMin == xMax) { xMin -= 1; xMax += 1; }
    if (yMin == yMax) { yMin -= 1; yMax += 1; }

    double padX = (xMax - xMin) * 0.03;
    double padY = (yMax - yMin) * 0.05;
    xMin -= padX; xMax += padX;
    yMin -= padY; yMax += padY;

    const double plotW = plot.right - plot.left;
    const double plotH = plot.bottom - plot.top;

    auto toX = [&](double x) { return Round(plot.left + (x - xMin) / (xMax - xMin) * plotW); };
    auto toY = [&](double y) { return Round(plot.bottom - (y - yMin) / (yMax - yMin) * plotH); };

    double stepX = NiceStep((xMax - xMin) / std::max(2.0, plotW / 80.0));
    double stepY = NiceStep((yMax - yMin) / std::max(2.0, plotH / 50.0));

    long long kx0 = static_cast<long long>(std::ceil(xMin / stepX));
    long long kx1 = static_cast<long long>(std::floor(xMax / stepX));
    long long ky0 = static_cast<long long>(std::ceil(yMin / stepY));
    long long ky1 = static_cast<long long>(std::floor(yMax / stepY));

    bool xAxisAtZero = (yMin <= 0 && yMax >= 0);
    bool yAxisAtZero = (xMin <= 0 && xMax >= 0);
    int axisY = toY(xAxisAtZero ? 0.0 : yMin);
    int axisX = toX(yAxisAtZero ? 0.0 : xMin);

    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(225, 225, 225));
    HGDIOBJ hOldPen = SelectObject(hdc, hGridPen);
    for (long long k = kx0; k <= kx1; ++k) {
        int px = toX(k * stepX);
        MoveToEx(hdc, px, plot.top, nullptr);
        LineTo(hdc, px, plot.bottom);
    }
    for (long long k = ky0; k <= ky1; ++k) {
        int py = toY(k * stepY);
        MoveToEx(hdc, plot.left, py, nullptr);
        LineTo(hdc, plot.right, py);
    }

    HPEN hAxisPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
    SelectObject(hdc, hAxisPen);
    MoveToEx(hdc, plot.left, axisY, nullptr);
    LineTo(hdc, plot.right, axisY);
    MoveToEx(hdc, axisX, plot.top, nullptr);
    LineTo(hdc, axisX, plot.bottom);

    SetTextColor(hdc, RGB(0, 0, 0));
    for (long long k = kx0; k <= kx1; ++k) {
        double value = k * stepX;
        int px = toX(value);
        MoveToEx(hdc, px, axisY - 3, nullptr);
        LineTo(hdc, px, axisY + 4);

        std::wstring label = FormatTick(value, stepX);
        RECT r = { px - 40, axisY + 6, px + 40, axisY + 22 };
        DrawText(hdc, label.c_str(), -1, &r, DT_CENTER | DT_TOP | DT_SINGLELINE | DT_NOCLIP);
    }
    for (long long k = ky0; k <= ky1; ++k) {
        if (k == 0 && xAxisAtZero && yAxisAtZero) continue;

        double value = k * stepY;
        int py = toY(value);
        MoveToEx(hdc, axisX - 3, py, nullptr);
        LineTo(hdc, axisX + 4, py);

        std::wstring label = FormatTick(value, stepY);
        RECT r = { axisX - 66, py - 8, axisX - 6, py + 8 };
        DrawText(hdc, label.c_str(), -1, &r, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
    }

    TextOut(hdc, plot.right - 10, axisY - 20, L"x", 1);
    TextOut(hdc, axisX + 8, plot.top - 18, L"y", 1);

    HPEN hLinePen = CreatePen(PS_SOLID, 2, RGB(0, 70, 200));
    SelectObject(hdc, hLinePen);

    HRGN hClip = CreateRectRgn(plot.left, plot.top, plot.right + 1, plot.bottom + 1);
    SelectClipRgn(hdc, hClip);

    MoveToEx(hdc, toX(m_points[0].x), toY(m_points[0].y), nullptr);
    for (size_t i = 1; i < m_points.size(); ++i) {
        LineTo(hdc, toX(m_points[i].x), toY(m_points[i].y));
    }

    if (m_points.size() <= 300) {
        HBRUSH hBrush = CreateSolidBrush(RGB(200, 30, 30));
        HPEN hDotPen = CreatePen(PS_SOLID, 1, RGB(200, 30, 30));
        HGDIOBJ hPrevBrush = SelectObject(hdc, hBrush);
        SelectObject(hdc, hDotPen);
        for (size_t i = 0; i < m_points.size(); ++i) {
            int px = toX(m_points[i].x);
            int py = toY(m_points[i].y);
            Ellipse(hdc, px - 3, py - 3, px + 4, py + 4);
        }
        SelectObject(hdc, hPrevBrush);
        SelectObject(hdc, hLinePen);
        DeleteObject(hBrush);
        DeleteObject(hDotPen);
    }

    SelectClipRgn(hdc, nullptr);
    DeleteObject(hClip);

    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);
    DeleteObject(hAxisPen);
    DeleteObject(hLinePen);
    SelectObject(hdc, hOldFont);
}
