#include "ProgramLauncher.h"

namespace {
    std::wstring ExeDirectory() {
        wchar_t path[MAX_PATH] = L"";
        DWORD n = GetModuleFileName(nullptr, path, MAX_PATH);
        std::wstring dir(path, n);
        size_t pos = dir.find_last_of(L"\\/");
        if (pos == std::wstring::npos) return L"";
        return dir.substr(0, pos + 1);
    }
}

ProgramLauncher::ProgramLauncher(const wchar_t* className, const wchar_t* exeName)
    : m_className(className), m_exeName(exeName), m_hWnd(nullptr), m_startedNow(false) {
}

bool ProgramLauncher::EnsureRunning(std::wstring& error) {
    m_startedNow = false;

    m_hWnd = FindWindow(m_className, nullptr);
    if (m_hWnd) return true;

    std::wstring dir = ExeDirectory();
    std::wstring path = dir + m_exeName;

    STARTUPINFO si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (!CreateProcess(path.c_str(), nullptr, nullptr, nullptr, FALSE, 0,
                       nullptr, dir.empty() ? nullptr : dir.c_str(), &si, &pi)) {
        error = L"Не вдалося запустити " + m_exeName + L" (шукали тут: " + path + L")";
        return false;
    }

    WaitForInputIdle(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    for (int i = 0; i < 100 && !m_hWnd; ++i) {
        m_hWnd = FindWindow(m_className, nullptr);
        if (!m_hWnd) Sleep(50);
    }
    if (!m_hWnd) {
        error = L"Програма " + m_exeName + L" запустилась, але її вікно не з'явилось";
        return false;
    }

    m_startedNow = true;
    return true;
}

void ProgramLauncher::Place(const RECT& rc) {
    if (!m_hWnd || !IsWindow(m_hWnd)) return;

    if (IsIconic(m_hWnd) || IsZoomed(m_hWnd)) {
        ShowWindow(m_hWnd, SW_RESTORE);
    }
    SetWindowPos(m_hWnd, HWND_TOP, rc.left, rc.top,
        rc.right - rc.left, rc.bottom - rc.top, SWP_SHOWWINDOW);
}

void ProgramLauncher::Close() {
    HWND hWnd = FindWindow(m_className, nullptr);
    if (hWnd) PostMessage(hWnd, WM_CLOSE, 0, 0);
    m_hWnd = nullptr;
}
