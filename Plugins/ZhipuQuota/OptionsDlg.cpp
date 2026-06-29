#include "pch.h"
#include "OptionsDlg.h"
#include <cwctype>

INT_PTR COptionsDlg::DoModal(HWND hParent)
{
    return DialogBoxParamW(g_hInstance, MAKEINTRESOURCE(IDD_OPTIONS_DIALOG), hParent, DialogProc, reinterpret_cast<LPARAM>(this));
}

INT_PTR CALLBACK COptionsDlg::DialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    COptionsDlg* pThis = reinterpret_cast<COptionsDlg*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));
    if (message == WM_INITDIALOG)
    {
        pThis = reinterpret_cast<COptionsDlg*>(lParam);
        SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        return pThis->OnInitDialog(hDlg);
    }

    if (pThis == nullptr)
        return FALSE;

    switch (message)
    {
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            pThis->OnOK(hDlg);
            EndDialog(hDlg, IDOK);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        default:
            break;
        }
        break;
    default:
        break;
    }
    return FALSE;
}

BOOL COptionsDlg::OnInitDialog(HWND hDlg)
{
    SetDlgItemTextW(hDlg, IDC_API_KEY_EDIT, m_data.api_key.c_str());
    SetDlgItemInt(hDlg, IDC_REFRESH_INTERVAL_EDIT, m_data.refresh_interval_minutes, FALSE);

    HWND hCombo = GetDlgItem(hDlg, IDC_DISPLAY_PLAN_COMBO);
    if (hCombo != nullptr)
    {
        SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"5h quota"));
        SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Weekly quota"));
        SendMessageW(hCombo, CB_SETCURSEL, m_data.display_plan_index == 1 ? 1 : 0, 0);
    }
    return TRUE;
}

void COptionsDlg::OnOK(HWND hDlg)
{
    wchar_t api_key[4096];
    GetDlgItemTextW(hDlg, IDC_API_KEY_EDIT, api_key, static_cast<int>(_countof(api_key)));
    m_data.api_key = api_key;
    while (!m_data.api_key.empty() && iswspace(m_data.api_key.front()))
        m_data.api_key.erase(m_data.api_key.begin());
    while (!m_data.api_key.empty() && iswspace(m_data.api_key.back()))
        m_data.api_key.pop_back();

    BOOL translated = FALSE;
    UINT interval = GetDlgItemInt(hDlg, IDC_REFRESH_INTERVAL_EDIT, &translated, FALSE);
    if (!translated || interval == 0)
        interval = 10;
    if (interval > 1440)
        interval = 1440;
    m_data.refresh_interval_minutes = static_cast<int>(interval);

    HWND hCombo = GetDlgItem(hDlg, IDC_DISPLAY_PLAN_COMBO);
    LRESULT selected = hCombo == nullptr ? 0 : SendMessageW(hCombo, CB_GETCURSEL, 0, 0);
    m_data.display_plan_index = (selected == 1 ? 1 : 0);
}
