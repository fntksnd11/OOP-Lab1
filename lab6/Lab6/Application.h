#pragma once
#include "../common/protocol.h"
#include "ProgramLauncher.h"
#include <string>

class Application {
private:
    HINSTANCE m_hInstance;
    HWND      m_hWnd;
    HWND      m_hLog;

    protocol::GenerateRequest m_params;

    ProgramLauncher m_object2;
    ProgramLauncher m_object3;

    static LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

    bool OnCreate();
    void OnDestroy();
    void OnSize();
    void OnCommand(WORD id);
    void OnObject2Ready(WPARAM status, LPARAM count);
    void OnObject3Done(WPARAM status, LPARAM count);

    void OnRunWork();
    bool StartProgram(ProgramLauncher& program, const wchar_t* name);
    bool SendParamsToObject2();
    void ArrangeWindows();
    void Log(const std::wstring& text);

public:
    explicit Application(HINSTANCE hInstance);
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool Initialize();
    int  Run();
};
