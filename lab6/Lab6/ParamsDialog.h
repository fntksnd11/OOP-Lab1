#pragma once
#include "../common/protocol.h"

class ParamsDialog {
private:
    protocol::GenerateRequest m_values;

    static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wp, LPARAM lp);

    void OnInitDialog(HWND hDlg);
    void OnOk(HWND hDlg);
    bool ReadInt(HWND hDlg, int id, int& value, const wchar_t* name);

public:
    explicit ParamsDialog(const protocol::GenerateRequest& initial);

    bool Show(HINSTANCE hInstance, HWND hParent);

    const protocol::GenerateRequest& Values() const { return m_values; }
};
