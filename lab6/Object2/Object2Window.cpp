#include "Object2Window.h"
#include <cstring>
#include <iomanip>
#include <random>
#include <sstream>

namespace {
    const wchar_t* const kTitle = L"Object2 - генератор точок";
}

Object2Window::Object2Window(HINSTANCE hInstance)
    : m_hInstance(hInstance), m_hWnd(nullptr), m_hEdit(nullptr), m_hFont(nullptr) {
}

Object2Window::~Object2Window() {
    if (m_hFont) DeleteObject(m_hFont);
}

bool Object2Window::Initialize() {
    HWND hOther = FindWindow(protocol::kObject2Class, nullptr);
    if (hOther) {
        if (IsIconic(hOther)) ShowWindow(hOther, SW_RESTORE);
        SetForegroundWindow(hOther);
        return false;
    }

    WNDCLASSEX wcex = { sizeof(WNDCLASSEX) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = Object2Window::WindowProc;
    wcex.hInstance = m_hInstance;
    wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = protocol::kObject2Class;

    if (!RegisterClassEx(&wcex)) return false;

    m_hWnd = CreateWindow(
        protocol::kObject2Class, kTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, 0, 420, 600,
        nullptr, nullptr, m_hInstance, this);

    if (!m_hWnd) return false;

    ShowWindow(m_hWnd, SW_SHOW);
    UpdateWindow(m_hWnd);
    return true;
}

int Object2Window::Run() {
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK Object2Window::WindowProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    Object2Window* pThis = reinterpret_cast<Object2Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

    if (msg == WM_CREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lp);
        pThis = reinterpret_cast<Object2Window*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        pThis->m_hWnd = hWnd;
    }

    if (!pThis) return DefWindowProc(hWnd, msg, wp, lp);
    return pThis->HandleMessage(hWnd, msg, wp, lp);
}

LRESULT Object2Window::HandleMessage(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        return OnCreate() ? 0 : -1;

    case WM_SIZE:
        OnSize();
        return 0;

    case WM_COPYDATA:
        return OnCopyData(reinterpret_cast<HWND>(wp), reinterpret_cast<const COPYDATASTRUCT*>(lp));

    case WM_DESTROY:
        OnDestroy();
        return 0;
    }
    return DefWindowProc(hWnd, msg, wp, lp);
}

bool Object2Window::OnCreate() {
    m_hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        0, 0, 0, 0, m_hWnd, nullptr, m_hInstance, nullptr);
    if (!m_hEdit) return false;

    SendMessage(m_hEdit, EM_SETLIMITTEXT, 0, 0);

    m_hFont = CreateFont(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        FIXED_PITCH | FF_MODERN, L"Consolas");
    if (m_hFont) SendMessage(m_hEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFont), TRUE);

    SetWindowText(m_hEdit, L"Чекаємо команду від Lab6...");
    return true;
}

void Object2Window::OnSize() {
    if (!m_hEdit) return;
    RECT rc;
    GetClientRect(m_hWnd, &rc);
    MoveWindow(m_hEdit, 0, 0, rc.right, rc.bottom, TRUE);
}

void Object2Window::OnDestroy() {
    PostQuitMessage(0);
}

LRESULT Object2Window::OnCopyData(HWND hSender, const COPYDATASTRUCT* pData) {
    if (!pData || pData->dwData != protocol::kCmdGenerate ||
        pData->cbData != sizeof(protocol::GenerateRequest) || !pData->lpData) {
        return FALSE;
    }

    protocol::GenerateRequest req = *static_cast<const protocol::GenerateRequest*>(pData->lpData);
    if (req.nPoint < 1 || req.nPoint > protocol::kMaxPoints ||
        req.xMin > req.xMax || req.yMin > req.yMax) {
        return FALSE;
    }

    Generate(req);
    ShowPoints();
    bool saved = CopyToClipboard();

    if (hSender && IsWindow(hSender)) {
        PostMessage(hSender, protocol::kMsgObject2Ready,
            saved ? protocol::kStatusOk : protocol::kStatusError,
            saved ? static_cast<LPARAM>(m_points.size()) : 0);
    }
    return TRUE;
}

void Object2Window::Generate(const protocol::GenerateRequest& req) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> distX(req.xMin, req.xMax);
    std::uniform_int_distribution<int> distY(req.yMin, req.yMax);

    m_points.clear();
    m_points.reserve(req.nPoint);
    for (int i = 0; i < req.nPoint; ++i) {
        Point p;
        p.x = distX(rng);
        p.y = distY(rng);
        m_points.push_back(p);
    }
}

void Object2Window::ShowPoints() {
    std::wostringstream out;
    out << std::setw(6) << L"N" << std::setw(12) << L"x" << std::setw(12) << L"y" << L"\r\n";
    for (size_t i = 0; i < m_points.size(); ++i) {
        out << std::setw(6) << (i + 1)
            << std::setw(12) << m_points[i].x
            << std::setw(12) << m_points[i].y << L"\r\n";
    }
    SetWindowText(m_hEdit, out.str().c_str());

    std::wstring title = std::wstring(kTitle) + L" (точок: " + std::to_wstring(m_points.size()) + L")";
    SetWindowText(m_hWnd, title.c_str());
}

bool Object2Window::CopyToClipboard() {
    std::wostringstream out;
    for (size_t i = 0; i < m_points.size(); ++i) {
        out << m_points[i].x << L'\t' << m_points[i].y << L"\r\n";
    }
    std::wstring text = out.str();

    if (!OpenClipboardWithRetry()) return false;
    EmptyClipboard();

    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        CloseClipboard();
        return false;
    }

    void* pMem = GlobalLock(hMem);
    if (!pMem) {
        GlobalFree(hMem);
        CloseClipboard();
        return false;
    }
    memcpy(pMem, text.c_str(), bytes);
    GlobalUnlock(hMem);

    if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
        GlobalFree(hMem);
        CloseClipboard();
        return false;
    }
    CloseClipboard();
    return true;
}

bool Object2Window::OpenClipboardWithRetry() {
    for (int i = 0; i < 20; ++i) {
        if (OpenClipboard(m_hWnd)) return true;
        Sleep(30);
    }
    return false;
}
