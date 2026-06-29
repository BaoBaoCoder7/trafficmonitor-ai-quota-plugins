#include "pch.h"
#include "DataManager.h"
#include <ctime>
#include <sstream>

CDataManager CDataManager::m_instance;

CDataManager::CDataManager()
{
    HDC hDC = ::GetDC(HWND_DESKTOP);
    m_dpi = GetDeviceCaps(hDC, LOGPIXELSY);
    ::ReleaseDC(HWND_DESKTOP, hDC);

    m_hour5_plan.name = L"Package";
    m_weekly_plan.name = L"Compensation";
}

CDataManager::~CDataManager()
{
    SaveConfig();
}

CDataManager& CDataManager::Instance()
{
    return m_instance;
}

static void WritePrivateProfileInt(const wchar_t* app_name, const wchar_t* key_name, int value, const wchar_t* file_path)
{
    wchar_t buff[32];
    swprintf_s(buff, L"%d", value);
    WritePrivateProfileString(app_name, key_name, buff, file_path);
}

static std::wstring ReadPrivateProfileStdString(const wchar_t* app_name, const wchar_t* key_name, const wchar_t* default_value, const wchar_t* file_path)
{
    wchar_t buff[16384];
    GetPrivateProfileString(app_name, key_name, default_value, buff, static_cast<DWORD>(_countof(buff)), file_path);
    return buff;
}

static std::wstring FormatNumber(double value)
{
    wchar_t buff[64];
    if (value == static_cast<int>(value))
        swprintf_s(buff, L"%.0f", value);
    else
        swprintf_s(buff, L"%.1f", value);
    return buff;
}

static std::wstring FormatTime(time_t time_value, const wchar_t* format)
{
    if (time_value <= 0)
        return L"";
    tm local_time{};
    if (localtime_s(&local_time, &time_value) != 0)
        return L"";
    wchar_t buff[64];
    if (wcsftime(buff, _countof(buff), format, &local_time) == 0)
        return L"";
    return buff;
}

static std::wstring FormatPlanText(const QuotaPlanData& plan)
{
    if (!plan.valid)
        return L"--";
    if (!plan.remaining_percent.empty())
        return plan.remaining_percent;
    return FormatNumber(plan.remaining) + plan.unit;
}

static std::wstring FormatResetTime(unsigned long long reset_time)
{
    if (reset_time == 0)
        return L"";
    time_t seconds = static_cast<time_t>(reset_time > 100000000000ULL ? reset_time / 1000 : reset_time);
    return FormatTime(seconds, L"%Y-%m-%d %H:%M");
}

void CDataManager::LoadConfig(const std::wstring& config_dir)
{
    m_config_path = config_dir + L"XiaomiQuota.ini";
    m_setting_data.cookie = ReadPrivateProfileStdString(L"config", L"cookie", L"", m_config_path.c_str());
    m_setting_data.refresh_interval_minutes = GetPrivateProfileInt(L"config", L"refresh_interval_minutes", 10, m_config_path.c_str());
    m_setting_data.display_plan_index = GetPrivateProfileInt(L"config", L"display_plan_index", 0, m_config_path.c_str());

    if (m_setting_data.refresh_interval_minutes < 1)
        m_setting_data.refresh_interval_minutes = 1;
    if (m_setting_data.display_plan_index < 0 || m_setting_data.display_plan_index > 1)
        m_setting_data.display_plan_index = 0;
}

void CDataManager::SaveConfig() const
{
    if (m_config_path.empty())
        return;

    WritePrivateProfileString(L"config", L"cookie", m_setting_data.cookie.c_str(), m_config_path.c_str());
    WritePrivateProfileInt(L"config", L"refresh_interval_minutes", m_setting_data.refresh_interval_minutes, m_config_path.c_str());
    WritePrivateProfileInt(L"config", L"display_plan_index", m_setting_data.display_plan_index, m_config_path.c_str());
}

const std::wstring& CDataManager::StringRes(UINT id)
{
    auto iter = m_string_table.find(id);
    if (iter != m_string_table.end())
        return iter->second;

    wchar_t buff[512];
    int length = LoadStringW(g_hInstance, id, buff, static_cast<int>(_countof(buff)));
    m_string_table[id] = (length > 0 ? std::wstring(buff, length) : std::wstring());
    return m_string_table[id];
}

void CDataManager::DPIFromWindow(HWND hWnd)
{
    HDC hDC = ::GetDC(hWnd);
    if (hDC != nullptr)
    {
        m_dpi = GetDeviceCaps(hDC, LOGPIXELSY);
        ::ReleaseDC(hWnd, hDC);
    }
}

int CDataManager::DPI(int pixel)
{
    return m_dpi * pixel / 96;
}

float CDataManager::DPIF(float pixel)
{
    return m_dpi * pixel / 96;
}

int CDataManager::RDPI(int pixel)
{
    return pixel * 96 / m_dpi;
}

HICON CDataManager::GetIcon(UINT id)
{
    auto iter = m_icons.find(id);
    if (iter != m_icons.end())
        return iter->second;

    HICON hIcon = reinterpret_cast<HICON>(LoadImageW(g_hInstance, MAKEINTRESOURCE(id), IMAGE_ICON, DPI(16), DPI(16), 0));
    m_icons[id] = hIcon;
    return hIcon;
}

void CDataManager::SetQuotaData(const std::wstring& level, const QuotaPlanData& hour5, const QuotaPlanData& weekly)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_level = level;
    m_hour5_plan = hour5;
    m_weekly_plan = weekly;
    m_last_error.clear();
    m_last_update_time = time(nullptr);
}

void CDataManager::SetError(const std::wstring& error_message)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_last_error = error_message;
}

std::wstring CDataManager::GetDisplayText() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_last_error.empty() && !m_hour5_plan.valid && !m_weekly_plan.valid)
        return L"ERR";
    const QuotaPlanData& plan = (m_setting_data.display_plan_index == 1 ? m_weekly_plan : m_hour5_plan);
    return FormatPlanText(plan);
}

std::wstring CDataManager::GetTooltipText()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::wstringstream wss;
    wss << StringRes(IDS_PLUGIN_NAME);
    if (!m_level.empty())
        wss << L" [" << m_level << L"]";

    if (!m_hour5_plan.valid && !m_weekly_plan.valid)
    {
        if (!m_last_error.empty())
            wss << L"\r\n" << m_last_error;
        else if (m_setting_data.cookie.empty())
            wss << L"\r\nCookie is not configured.";
        else
            wss << L"\r\nNo data.";
        return wss.str();
    }

    auto appendPlan = [&wss](const QuotaPlanData& plan)
    {
        if (!plan.valid)
            return;
        wss << L"\r\n" << plan.name << L": remaining " << FormatNumber(plan.remaining) << plan.unit
            << L", used " << FormatNumber(plan.used) << plan.unit;
        if (plan.total > 0)
            wss << L", total " << FormatNumber(plan.total) << plan.unit;
        if (!plan.remaining_percent.empty())
            wss << L", remaining " << plan.remaining_percent;
        if (!plan.used_percent.empty())
            wss << L", used " << plan.used_percent;
        std::wstring reset_time = FormatResetTime(plan.next_reset_time);
        if (!reset_time.empty())
            wss << L", reset " << reset_time;
    };
    appendPlan(m_hour5_plan);
    appendPlan(m_weekly_plan);

    if (m_last_update_time > 0)
        wss << L"\r\nUpdated: " << FormatTime(m_last_update_time, L"%Y-%m-%d %H:%M:%S");
    if (!m_last_error.empty())
        wss << L"\r\nLast error: " << m_last_error;
    return wss.str();
}

bool CDataManager::HasCookie() const
{
    return !m_setting_data.cookie.empty();
}
