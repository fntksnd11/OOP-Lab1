#pragma once
#include "../common/protocol.h"
#include <string>

class ProgramLauncher {
private:
    const wchar_t* m_className;
    std::wstring   m_exeName;
    HWND           m_hWnd;
    bool           m_startedNow;

public:
    ProgramLauncher(const wchar_t* className, const wchar_t* exeName);

    bool EnsureRunning(std::wstring& error);

    bool WasStartedNow() const { return m_startedNow; }
    HWND Window() const { return m_hWnd; }

    void Place(const RECT& rc);
    void Close();
};
