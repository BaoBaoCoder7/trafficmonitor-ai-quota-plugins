#pragma once
#include <map>
#include <mutex>
#include <string>
#include "resource.h"

#define g_data CDataManager::Instance()

struct SettingData
{
    std::wstring cookie;
    int refresh_interval_minutes{ 10 };
    int display_plan_index{ 0 };
};

struct QuotaPlanData
{
    std::wstring name;
    double remaining{};
    double used{};
    double total{};
    std::wstring unit{ L"%" };
    std::wstring remaining_percent;
    std::wstring used_percent;
    unsigned long long next_reset_time{};
    bool valid{};
};

class CDataManager
{
private:
    CDataManager();
    ~CDataManager();

public:
    static CDataManager& Instance();

    void LoadConfig(const std::wstring& config_dir);
    void SaveConfig() const;
    const std::wstring& StringRes(UINT id);
    void DPIFromWindow(HWND hWnd);
    int DPI(int pixel);
    float DPIF(float pixel);
    int RDPI(int pixel);
    HICON GetIcon(UINT id);

    void SetQuotaData(const std::wstring& level, const QuotaPlanData& hour5, const QuotaPlanData& weekly);
    void SetError(const std::wstring& error_message);
    std::wstring GetDisplayText() const;
    std::wstring GetTooltipText();
    bool HasCookie() const;

    SettingData m_setting_data;
    QuotaPlanData m_hour5_plan;
    QuotaPlanData m_weekly_plan;
    std::wstring m_level;
    std::wstring m_last_error;
    time_t m_last_update_time{};

private:
    static CDataManager m_instance;
    std::wstring m_config_path;
    std::map<UINT, std::wstring> m_string_table;
    std::map<UINT, HICON> m_icons;
    int m_dpi{ 96 };
    mutable std::mutex m_mutex;
};
