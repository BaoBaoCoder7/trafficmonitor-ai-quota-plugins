#pragma once
#include "DataManager.h"

class COptionsDlg
{
public:
    INT_PTR DoModal(HWND hParent);

    SettingData m_data;

private:
    static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
    BOOL OnInitDialog(HWND hDlg);
    void OnOK(HWND hDlg);
};
