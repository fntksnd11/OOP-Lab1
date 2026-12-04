#include "Application.h"
#include "ParamsDialog.h"
#include "resource.h"
#include <commctrl.h>

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {
    const wchar_t* const kClassName = L"Lab6_ManagerClass";
    const wchar_t* const kTitle = L"Лабораторна робота №6 - Менеджер (Lab6)";

    const int kManagerHeight = 240;
}

Application::Application(HINSTANCE hInstance)
    : m_hInstance(hInstance), m_hWnd(nullptr), m_hLog(nullptr),
      m_object2(protocol::kObject2Class, protocol::kObject2Exe),
      m_object3(protocol::kObject3Class, protocol::kObject3Exe) {
    m_params.nPoint = 15;
    m_params.xMin = -50;
    m_params.xMax = 50;
    m_params.yMin = -50;
    m_params.yMax = 50;
}

bool Application::Initialize() {
    WNDCLASSEX wcex = { sizeof(WNDCLASSEX) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = Application::WindowProc;
    wcex.hInstance = m_hInstance;
    wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCE(IDR_MAIN_MENU);
    wcex.lpszClassName = kClassName;

    if (!RegisterClassEx(&wcex)) return false;

    m_hWnd = CreateWindow(
        kClassName, kTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, 0, 900, 300,
        nullptr, nullptr, m_hInstance, this);

    if (!m_hWnd) return false;

    ShowWindow(m_hWnd, SW_SHOW);
    UpdateWindow(m_hWnd);
    return true;
}

int Application::Run() {
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK Application::WindowProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    Application* pApp = reinterpret_cast<Application*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

    if (msg == WM_CREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lp);
        pApp = reinterpret_cast<Application*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pApp));
        pApp->m_hWnd = hWnd;
    }

    if (!pApp) return DefWindowProc(hWnd, msg, wp, lp);
    return pApp->HandleMessage(hWnd, msg, wp, lp);
}

LRESULT Application::HandleMessage(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        return OnCreate() ? 0 : -1;

    case WM_SIZE:
        OnSize();
        return 0;

    case WM_COMMAND:
        OnCommand(LOWORD(wp));
        return 0;

    case protocol::kMsgObject2Ready:
        OnObject2Ready(wp, lp);
        return 0;

    case protocol::kMsgObject3Done:
        OnObject3Done(wp, lp);
        return 0;

    case WM_DESTROY:
        OnDestroy();
        return 0;
    }
    return DefWindowProc(hWnd, msg, wp, lp);
}

bool Application::OnCreate() {
    m_hLog = CreateWindowEx(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOSEL,
        0, 0, 0, 0, m_hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOG)),
        m_hInstance, nullptr);
    if (!m_hLog) return false;

    SendMessage(m_hLog, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    Log(L"Оберіть пункт меню \"Робота\" - \"Виконати...\" і введіть параметри.");
    return true;
}

void Application::OnDestroy() {
    m_object2.Close();
    m_object3.Close();
    PostQuitMessage(0);
}

void Application::OnSize() {
    if (!m_hLog) return;
    RECT rc;
    GetClientRect(m_hWnd, &rc);
    MoveWindow(m_hLog, 0, 0, rc.right, rc.bottom, TRUE);
}

void Application::OnCommand(WORD id) {
    switch (id) {
    case IDM_FILE_EXIT:
        DestroyWindow(m_hWnd);
        return;
    case IDM_WORK_RUN:
        OnRunWork();
        return;
    case IDM_HELP_ABOUT:
        MessageBox(m_hWnd,
            L"Лабораторна робота №6\nВаріант 0 (Ж mod 4 = 0)\n\n"
            L"Lab6 - менеджер, Object2 - генератор точок,\nObject3 - побудова графіка.",
            L"Про програму", MB_OK | MB_ICONINFORMATION);
        return;
    }
}

void Application::OnRunWork() {
    ParamsDialog dlg(m_params);
    if (!dlg.Show(m_hInstance, m_hWnd)) return;
    m_params = dlg.Values();

    SendMessage(m_hLog, LB_RESETCONTENT, 0, 0);
    Log(L"Параметри: nPoint=" + std::to_wstring(m_params.nPoint) +
        L", x: " + std::to_wstring(m_params.xMin) + L" .. " + std::to_wstring(m_params.xMax) +
        L", y: " + std::to_wstring(m_params.yMin) + L" .. " + std::to_wstring(m_params.yMax));

    if (!StartProgram(m_object2, L"Object2")) return;
    if (!StartProgram(m_object3, L"Object3")) return;

    ArrangeWindows();

    if (!SendParamsToObject2()) return;
    Log(L"Lab6 -> Object2: надіслано параметри (WM_COPYDATA), чекаємо відповідь...");
}

bool Application::StartProgram(ProgramLauncher& program, const wchar_t* name) {
    std::wstring error;
    if (!program.EnsureRunning(error)) {
        Log(L"Помилка: " + error);
        MessageBox(m_hWnd, error.c_str(), L"Помилка", MB_OK | MB_ICONERROR);
        return false;
    }
    if (program.WasStartedNow()) {
        Log(std::wstring(name) + L": програму запущено");
    }
    else {
        Log(std::wstring(name) + L": програма вже працювала, використовуємо її");
    }
    return true;
}

bool Application::SendParamsToObject2() {
    protocol::GenerateRequest req = m_params;

    COPYDATASTRUCT cds = {};
    cds.dwData = protocol::kCmdGenerate;
    cds.cbData = sizeof(req);
    cds.lpData = &req;

    DWORD_PTR result = 0;
    LRESULT sent = SendMessageTimeout(m_object2.Window(), WM_COPYDATA,
        reinterpret_cast<WPARAM>(m_hWnd), reinterpret_cast<LPARAM>(&cds),
        SMTO_ABORTIFHUNG | SMTO_NORMAL, 5000, &result);

    if (!sent || !result) {
        Log(L"Помилка: Object2 не прийняв параметри");
        MessageBox(m_hWnd, L"Object2 не відповідає або не прийняв параметри.",
            L"Помилка", MB_OK | MB_ICONERROR);
        return false;
    }
    return true;
}

void Application::OnObject2Ready(WPARAM status, LPARAM count) {
    if (status != protocol::kStatusOk || count <= 0) {
        Log(L"Object2 -> Lab6: помилка (не вдалося створити дані або записати в Clipboard)");
        return;
    }
    Log(L"Object2 -> Lab6: готово, " + std::to_wstring(static_cast<long long>(count)) +
        L" точок, дані записано в Clipboard");

    std::wstring error;
    if (!m_object3.EnsureRunning(error)) {
        Log(L"Помилка: " + error);
        return;
    }
    if (m_object3.WasStartedNow()) {
        Log(L"Object3: програму було закрито, запущено знову");
        ArrangeWindows();
    }

    PostMessage(m_object3.Window(), protocol::kMsgObject3Read,
        reinterpret_cast<WPARAM>(m_hWnd), 0);
    Log(L"Lab6 -> Object3: команда зчитати Clipboard і побудувати графік");
}

void Application::OnObject3Done(WPARAM status, LPARAM count) {
    if (status != protocol::kStatusOk || count <= 0) {
        Log(L"Object3 -> Lab6: помилка (у Clipboard немає коректних даних)");
        return;
    }
    Log(L"Object3 -> Lab6: графік побудовано за " + std::to_wstring(static_cast<long long>(count)) +
        L" точками. Роботу завершено, можна запускати знову.");
}

void Application::ArrangeWindows() {
    RECT wa = {};
    SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0);
    int width = wa.right - wa.left;
    int midX = wa.left + width / 2;
    int bodyTop = wa.top + kManagerHeight;

    if (IsIconic(m_hWnd) || IsZoomed(m_hWnd)) {
        ShowWindow(m_hWnd, SW_RESTORE);
    }
    SetWindowPos(m_hWnd, nullptr, wa.left, wa.top, width, kManagerHeight,
        SWP_NOZORDER | SWP_NOACTIVATE);

    RECT rc2 = { wa.left, bodyTop, midX, wa.bottom };
    RECT rc3 = { midX, bodyTop, wa.right, wa.bottom };
    m_object2.Place(rc2);
    m_object3.Place(rc3);
}

void Application::Log(const std::wstring& text) {
    if (!m_hLog) return;
    LRESULT index = SendMessage(m_hLog, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
    if (index != LB_ERR) {
        SendMessage(m_hLog, LB_SETTOPINDEX, static_cast<WPARAM>(index), 0);
    }
}
