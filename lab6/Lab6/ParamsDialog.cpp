#include "ParamsDialog.h"
#include "resource.h"
#include <string>

ParamsDialog::ParamsDialog(const protocol::GenerateRequest& initial)
    : m_values(initial) {
}

bool ParamsDialog::Show(HINSTANCE hInstance, HWND hParent) {
    INT_PTR result = DialogBoxParam(hInstance, MAKEINTRESOURCE(IDD_PARAMS),
        hParent, ParamsDialog::DlgProc, reinterpret_cast<LPARAM>(this));
    return result == IDOK;
}

INT_PTR CALLBACK ParamsDialog::DlgProc(HWND hDlg, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        ParamsDialog* pThis = reinterpret_cast<ParamsDialog*>(lp);
        SetWindowLongPtr(hDlg, DWLP_USER, lp);
        pThis->OnInitDialog(hDlg);
        return TRUE;
    }

    ParamsDialog* pThis = reinterpret_cast<ParamsDialog*>(GetWindowLongPtr(hDlg, DWLP_USER));
    if (!pThis) return FALSE;

    if (msg == WM_COMMAND) {
        switch (LOWORD(wp)) {
        case IDOK:
            pThis->OnOk(hDlg);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
    }
    return FALSE;
}

void ParamsDialog::OnInitDialog(HWND hDlg) {
    SetDlgItemInt(hDlg, IDC_NPOINT, m_values.nPoint, TRUE);
    SetDlgItemInt(hDlg, IDC_XMIN, m_values.xMin, TRUE);
    SetDlgItemInt(hDlg, IDC_XMAX, m_values.xMax, TRUE);
    SetDlgItemInt(hDlg, IDC_YMIN, m_values.yMin, TRUE);
    SetDlgItemInt(hDlg, IDC_YMAX, m_values.yMax, TRUE);
}

bool ParamsDialog::ReadInt(HWND hDlg, int id, int& value, const wchar_t* name) {
    BOOL ok = FALSE;
    int v = static_cast<int>(GetDlgItemInt(hDlg, id, &ok, TRUE));
    if (!ok) {
        std::wstring text = std::wstring(L"Поле ") + name + L" має містити ціле число.";
        MessageBox(hDlg, text.c_str(), L"Помилка вводу", MB_OK | MB_ICONWARNING);
        SetFocus(GetDlgItem(hDlg, id));
        return false;
    }
    value = v;
    return true;
}

void ParamsDialog::OnOk(HWND hDlg) {
    protocol::GenerateRequest r = {};
    if (!ReadInt(hDlg, IDC_NPOINT, r.nPoint, L"nPoint")) return;
    if (!ReadInt(hDlg, IDC_XMIN, r.xMin, L"xMin")) return;
    if (!ReadInt(hDlg, IDC_XMAX, r.xMax, L"xMax")) return;
    if (!ReadInt(hDlg, IDC_YMIN, r.yMin, L"yMin")) return;
    if (!ReadInt(hDlg, IDC_YMAX, r.yMax, L"yMax")) return;

    if (r.nPoint < 1 || r.nPoint > protocol::kMaxPoints) {
        std::wstring text = L"nPoint має бути від 1 до " + std::to_wstring(protocol::kMaxPoints) + L".";
        MessageBox(hDlg, text.c_str(), L"Помилка вводу", MB_OK | MB_ICONWARNING);
        SetFocus(GetDlgItem(hDlg, IDC_NPOINT));
        return;
    }

    const int lim = protocol::kMaxAbsValue;
    if (r.xMin < -lim || r.xMax > lim || r.yMin < -lim || r.yMax > lim) {
        std::wstring text = L"Значення xMin, xMax, yMin, yMax мають бути в межах від -" +
            std::to_wstring(lim) + L" до " + std::to_wstring(lim) + L".";
        MessageBox(hDlg, text.c_str(), L"Помилка вводу", MB_OK | MB_ICONWARNING);
        return;
    }

    if (r.xMin > r.xMax) {
        MessageBox(hDlg, L"xMin не може бути більшим за xMax.", L"Помилка вводу", MB_OK | MB_ICONWARNING);
        SetFocus(GetDlgItem(hDlg, IDC_XMIN));
        return;
    }
    if (r.yMin > r.yMax) {
        MessageBox(hDlg, L"yMin не може бути більшим за yMax.", L"Помилка вводу", MB_OK | MB_ICONWARNING);
        SetFocus(GetDlgItem(hDlg, IDC_YMIN));
        return;
    }

    m_values = r;
    EndDialog(hDlg, IDOK);
}
