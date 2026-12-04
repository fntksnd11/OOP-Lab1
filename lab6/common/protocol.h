#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace protocol {

    const wchar_t* const kObject2Class = L"Lab6_Object2_MainWindow";
    const wchar_t* const kObject3Class = L"Lab6_Object3_MainWindow";

    const wchar_t* const kObject2Exe = L"Object2.exe";
    const wchar_t* const kObject3Exe = L"Object3.exe";

    const ULONG_PTR kCmdGenerate = 0x4C360001;

    const UINT kMsgObject2Ready = WM_APP + 1;
    const UINT kMsgObject3Read = WM_APP + 2;
    const UINT kMsgObject3Done = WM_APP + 3;

    const WPARAM kStatusOk = 0;
    const WPARAM kStatusError = 1;

    struct GenerateRequest {
        int nPoint;
        int xMin;
        int xMax;
        int yMin;
        int yMax;
    };

    const int kMaxPoints = 10000;
    const int kMaxAbsValue = 1000000;
}
