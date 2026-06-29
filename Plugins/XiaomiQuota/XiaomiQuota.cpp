#include "pch.h"
#include "XiaomiQuota.h"
#include "DataManager.h"
#include "OptionsDlg.h"
#include "utilities/yyjson/yyjson.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

namespace
{
    const wchar_t* XIAOMI_QUOTA_HOST = L"platform.xiaomimimo.com";
    const wchar_t* XIAOMI_QUOTA_PATH = L"/api/v1/tokenPlan/usage";
    const double XIAOMI_TOKEN_SCALE = 1000000.0;
    const double XIAOMI_DISPLAY_MULTIPLIER = 100.0;

    std::wstring Utf8ToWide(const char* str)
    {
        if (str == nullptr)
            return std::wstring();
        int size = MultiByteToWideChar(CP_UTF8, 0, str, -1, nullptr, 0);
        if (size <= 0)
            return std::wstring();
        std::wstring result(size, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, str, -1, &result[0], size);
        if (!result.empty() && result.back() == L'\0')
            result.pop_back();
        return result;
    }

    std::string JsonString(yyjson_val* obj, const char* key)
    {
        yyjson_val* val = yyjson_obj_get(obj, key);
        if (val == nullptr || !yyjson_is_str(val))
            return std::string();
        const char* str = yyjson_get_str(val);
        return str == nullptr ? std::string() : std::string(str);
    }

    bool TryReadNumber(yyjson_val* val, double& value)
    {
        if (val == nullptr)
            return false;
        if (yyjson_is_num(val))
        {
            if (yyjson_is_real(val))
                value = yyjson_get_real(val);
            else if (yyjson_is_sint(val))
                value = static_cast<double>(yyjson_get_sint(val));
            else
                value = static_cast<double>(yyjson_get_uint(val));
            return true;
        }
        if (yyjson_is_str(val))
        {
            const char* str = yyjson_get_str(val);
            if (str == nullptr || str[0] == '\0')
                return false;
            char* end_ptr = nullptr;
            value = std::strtod(str, &end_ptr);
            return end_ptr != str;
        }
        return false;
    }

    double JsonNumber(yyjson_val* obj, const char* key)
    {
        double value{};
        yyjson_val* val = yyjson_obj_get(obj, key);
        return TryReadNumber(val, value) ? value : 0.0;
    }

    std::wstring JsonMessage(yyjson_val* root)
    {
        std::wstring msg = Utf8ToWide(JsonString(root, "msg").c_str());
        if (msg.empty())
            msg = Utf8ToWide(JsonString(root, "message").c_str());
        if (msg.empty())
            msg = Utf8ToWide(JsonString(root, "error").c_str());
        return msg;
    }

    std::wstring FormatPercentText(double fraction)
    {
        wchar_t buff[64];
        swprintf_s(buff, L"%.0f%%", fraction * 100.0);
        return buff;
    }

    yyjson_val* FindUsageItem(yyjson_val* items, const char* name)
    {
        if (items == nullptr || !yyjson_is_arr(items))
            return nullptr;

        size_t item_count = yyjson_arr_size(items);
        for (size_t i = 0; i < item_count; i++)
        {
            yyjson_val* item = yyjson_arr_get(items, i);
            if (item == nullptr || !yyjson_is_obj(item))
                continue;
            if (JsonString(item, "name") == name)
                return item;
        }
        return nullptr;
    }

    double FormatTokenValue(double value)
    {
        return value / XIAOMI_TOKEN_SCALE / XIAOMI_DISPLAY_MULTIPLIER;
    }

    bool FillPlanFromItem(yyjson_val* items, const char* item_name, const wchar_t* plan_name, QuotaPlanData& plan)
    {
        yyjson_val* item = FindUsageItem(items, item_name);
        if (item == nullptr)
            return false;

        double used = JsonNumber(item, "used");
        double total = JsonNumber(item, "limit");
        double remaining = (total > used ? total - used : 0.0);
        double fallback_percent = JsonNumber(item, "percent");
        double used_percent = total > 0.0 ? used / total : fallback_percent;
        double remaining_percent = total > 0.0 ? remaining / total : (1.0 - fallback_percent);
        if (remaining_percent < 0.0)
            remaining_percent = 0.0;
        if (remaining_percent > 1.0)
            remaining_percent = 1.0;

        plan.name = plan_name;
        plan.remaining = FormatTokenValue(remaining);
        plan.used = FormatTokenValue(used);
        plan.total = FormatTokenValue(total);
        plan.unit = L"\u767eM";
        plan.remaining_percent = FormatPercentText(remaining_percent);
        plan.used_percent = FormatPercentText(used_percent);
        plan.valid = true;
        return true;
    }

    std::wstring SanitizeHeaderValue(std::wstring value)
    {
        value.erase(std::remove(value.begin(), value.end(), L'\r'), value.end());
        value.erase(std::remove(value.begin(), value.end(), L'\n'), value.end());
        return value;
    }

    std::wstring GetLastWinHttpErrorText(const wchar_t* prefix)
    {
        wchar_t buff[128];
        swprintf_s(buff, L"%s, error=%lu", prefix, GetLastError());
        return buff;
    }

    bool HttpGetQuota(const std::wstring& cookie, std::string& response, std::wstring& error_message)
    {
        HINTERNET hSession = WinHttpOpen(L"TrafficMonitor-XiaomiQuota/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (hSession == nullptr)
        {
            error_message = GetLastWinHttpErrorText(L"WinHttpOpen failed");
            return false;
        }

        WinHttpSetTimeouts(hSession, 5000, 5000, 10000, 10000);

        HINTERNET hConnect = WinHttpConnect(hSession, XIAOMI_QUOTA_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (hConnect == nullptr)
        {
            error_message = GetLastWinHttpErrorText(L"WinHttpConnect failed");
            WinHttpCloseHandle(hSession);
            return false;
        }

        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", XIAOMI_QUOTA_PATH, nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (hRequest == nullptr)
        {
            error_message = GetLastWinHttpErrorText(L"WinHttpOpenRequest failed");
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return false;
        }

        std::wstring headers = L"Cookie: " + SanitizeHeaderValue(cookie)
            + L"\r\nAccept: application/json\r\nUser-Agent: cc-switch/1.0\r\n";
        BOOL ok = WinHttpSendRequest(hRequest, headers.c_str(), static_cast<DWORD>(headers.length()),
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
        if (ok)
            ok = WinHttpReceiveResponse(hRequest, nullptr);

        if (!ok)
        {
            error_message = GetLastWinHttpErrorText(L"HTTP request failed");
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return false;
        }

        DWORD status_code{};
        DWORD status_code_size = sizeof(status_code);
        if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status_code, &status_code_size, WINHTTP_NO_HEADER_INDEX))
        {
            if (status_code < 200 || status_code >= 300)
            {
                wchar_t buff[64];
                swprintf_s(buff, L"HTTP status %lu", status_code);
                error_message = buff;
                WinHttpCloseHandle(hRequest);
                WinHttpCloseHandle(hConnect);
                WinHttpCloseHandle(hSession);
                return false;
            }
        }

        response.clear();
        DWORD bytes_available{};
        do
        {
            bytes_available = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &bytes_available))
            {
                error_message = GetLastWinHttpErrorText(L"WinHttpQueryDataAvailable failed");
                WinHttpCloseHandle(hRequest);
                WinHttpCloseHandle(hConnect);
                WinHttpCloseHandle(hSession);
                return false;
            }
            if (bytes_available == 0)
                break;

            std::vector<char> buffer(bytes_available);
            DWORD bytes_read{};
            if (!WinHttpReadData(hRequest, buffer.data(), bytes_available, &bytes_read))
            {
                error_message = GetLastWinHttpErrorText(L"WinHttpReadData failed");
                WinHttpCloseHandle(hRequest);
                WinHttpCloseHandle(hConnect);
                WinHttpCloseHandle(hSession);
                return false;
            }
            response.append(buffer.data(), bytes_read);
        } while (bytes_available > 0);

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return true;
    }
}

CXiaomiQuota CXiaomiQuota::m_instance;

CXiaomiQuota::CXiaomiQuota()
{
}

CXiaomiQuota& CXiaomiQuota::Instance()
{
    return m_instance;
}

DWORD WINAPI CXiaomiQuota::ThreadCallback(LPVOID dwUser)
{
    std::wstring cookie = g_data.m_setting_data.cookie;
    std::string response;
    std::wstring error_message;

    if (HttpGetQuota(cookie, response, error_message))
    {
        if (!m_instance.ParseJsonData(response, error_message))
            g_data.SetError(error_message);
    }
    else
    {
        g_data.SetError(error_message);
    }

    m_instance.m_is_thread_running.store(false);
    return 0;
}

IPluginItem* CXiaomiQuota::GetItem(int index)
{
    switch (index)
    {
    case 0:
        return &m_item;
    default:
        break;
    }
    return nullptr;
}

const wchar_t* CXiaomiQuota::GetTooltipInfo()
{
    m_tooltip_info = g_data.GetTooltipText();
    return m_tooltip_info.c_str();
}

void CXiaomiQuota::DataRequired()
{
    SendQuotaRequest(false);
}

ITMPlugin::OptionReturn CXiaomiQuota::ShowOptionsDialog(void* hParent)
{
    COptionsDlg dlg;
    dlg.m_data = g_data.m_setting_data;
    if (dlg.DoModal(reinterpret_cast<HWND>(hParent)) == IDOK)
    {
        bool cookie_changed = (g_data.m_setting_data.cookie != dlg.m_data.cookie);
        g_data.m_setting_data = dlg.m_data;
        g_data.SaveConfig();
        if (cookie_changed)
            m_last_request_time = 0;
        SendQuotaRequest(true);
        return ITMPlugin::OR_OPTION_CHANGED;
    }
    return ITMPlugin::OR_OPTION_UNCHANGED;
}

const wchar_t* CXiaomiQuota::GetInfo(PluginInfoIndex index)
{
    switch (index)
    {
    case TMI_NAME:
        return g_data.StringRes(IDS_PLUGIN_NAME).c_str();
    case TMI_DESCRIPTION:
        return g_data.StringRes(IDS_PLUGIN_DESCRIPTION).c_str();
    case TMI_AUTHOR:
        return L"Codex";
    case TMI_COPYRIGHT:
        return L"Copyright (C) 2026";
    case ITMPlugin::TMI_URL:
        return L"https://platform.xiaomimimo.com";
    case TMI_VERSION:
        return L"1.00";
    default:
        break;
    }
    return L"";
}

void CXiaomiQuota::OnExtenedInfo(ExtendedInfoIndex index, const wchar_t* data)
{
    switch (index)
    {
    case ITMPlugin::EI_CONFIG_DIR:
    {
        std::wstring cfg_dir(data);
        cfg_dir += L"XiaomiQuota\\";
        CreateDirectory(cfg_dir.c_str(), NULL);
        g_data.LoadConfig(cfg_dir);
        SendQuotaRequest(true);
    }
        break;
    default:
        break;
    }
}

int CXiaomiQuota::GetCommandCount()
{
    return 1;
}

const wchar_t* CXiaomiQuota::GetCommandName(int command_index)
{
    switch (command_index)
    {
    case 0:
        return g_data.StringRes(IDS_REFRESH_NOW).c_str();
    default:
        return nullptr;
    }
}

void CXiaomiQuota::OnPluginCommand(int command_index, void* hWnd, void* para)
{
    if (command_index == 0)
        SendQuotaRequest(true);
}

void CXiaomiQuota::SendQuotaRequest(bool force)
{
    if (m_is_thread_running.load())
        return;

    if (!g_data.HasCookie())
    {
        g_data.SetError(L"Cookie is not configured.");
        return;
    }

    time_t now = time(nullptr);
    int refresh_interval = g_data.m_setting_data.refresh_interval_minutes;
    if (refresh_interval < 1)
        refresh_interval = 1;
    int interval_seconds = refresh_interval * 60;
    if (!force && m_last_request_time != 0 && now - m_last_request_time < interval_seconds)
        return;

    m_last_request_time = now;
    m_is_thread_running.store(true);
    HANDLE thread = CreateThread(nullptr, 0, ThreadCallback, nullptr, 0, nullptr);
    if (thread == nullptr)
    {
        m_is_thread_running.store(false);
        g_data.SetError(L"Failed to start refresh thread.");
    }
    else
    {
        CloseHandle(thread);
    }
}

bool CXiaomiQuota::ParseJsonData(const std::string& json_data, std::wstring& error_message)
{
    yyjson_doc* doc = yyjson_read(json_data.c_str(), json_data.size(), 0);
    if (doc == nullptr)
    {
        error_message = L"Invalid JSON response.";
        return false;
    }

    yyjson_val* root = yyjson_doc_get_root(doc);
    if (root == nullptr || !yyjson_is_obj(root))
    {
        yyjson_doc_free(doc);
        error_message = L"Invalid JSON root.";
        return false;
    }

    yyjson_val* success = yyjson_obj_get(root, "success");
    if (success != nullptr && yyjson_is_bool(success) && !yyjson_get_bool(success))
    {
        std::wstring msg = JsonMessage(root);
        error_message = msg.empty() ? L"Query failed." : msg;
        yyjson_doc_free(doc);
        return false;
    }

    yyjson_val* data = yyjson_obj_get(root, "data");
    yyjson_val* usage = data == nullptr ? nullptr : yyjson_obj_get(data, "usage");
    yyjson_val* items = usage == nullptr ? nullptr : yyjson_obj_get(usage, "items");
    if (items == nullptr || !yyjson_is_arr(items))
    {
        yyjson_doc_free(doc);
        error_message = L"Missing data.usage.items.";
        return false;
    }

    QuotaPlanData package_plan;
    QuotaPlanData compensation_plan;
    bool has_package = FillPlanFromItem(items, "plan_total_token", L"\u5957\u9910\u79ef\u5206", package_plan);
    bool has_compensation = FillPlanFromItem(items, "compensation_total_token", L"\u8865\u507f\u79ef\u5206", compensation_plan);

    if (!has_package && !has_compensation)
    {
        yyjson_doc_free(doc);
        error_message = L"No Xiaomi token plan usage data.";
        return false;
    }

    g_data.SetQuotaData(L"", package_plan, compensation_plan);

    yyjson_doc_free(doc);
    return true;
}

ITMPlugin* TMPluginGetInstance()
{
    return &CXiaomiQuota::Instance();
}
