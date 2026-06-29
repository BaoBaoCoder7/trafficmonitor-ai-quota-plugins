#include "pch.h"
#include "ZhipuQuota.h"
#include "DataManager.h"
#include "OptionsDlg.h"
#include "utilities/yyjson/yyjson.h"
#include <algorithm>
#include <ctime>
#include <vector>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

namespace
{
    const wchar_t* ZHIPU_QUOTA_HOST = L"open.bigmodel.cn";
    const wchar_t* ZHIPU_QUOTA_PATH = L"/api/monitor/usage/quota/limit";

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

    std::wstring Utf8ToWide(const std::string& str)
    {
        return Utf8ToWide(str.c_str());
    }

    std::string JsonString(yyjson_val* obj, const char* key)
    {
        yyjson_val* val = yyjson_obj_get(obj, key);
        if (val == nullptr || !yyjson_is_str(val))
            return std::string();
        const char* str = yyjson_get_str(val);
        return (str == nullptr ? std::string() : std::string(str));
    }

    double JsonNumber(yyjson_val* obj, const char* key)
    {
        yyjson_val* val = yyjson_obj_get(obj, key);
        if (val == nullptr || !yyjson_is_num(val))
            return 0.0;
        if (yyjson_is_real(val))
            return yyjson_get_real(val);
        if (yyjson_is_sint(val))
            return static_cast<double>(yyjson_get_sint(val));
        return static_cast<double>(yyjson_get_uint(val));
    }

    unsigned long long JsonUInt64(yyjson_val* obj, const char* key)
    {
        yyjson_val* val = yyjson_obj_get(obj, key);
        if (val == nullptr || !yyjson_is_num(val))
            return 0;
        if (yyjson_is_sint(val))
        {
            int64_t value = yyjson_get_sint(val);
            return value > 0 ? static_cast<unsigned long long>(value) : 0;
        }
        if (yyjson_is_uint(val))
            return static_cast<unsigned long long>(yyjson_get_uint(val));
        double value = yyjson_get_real(val);
        return value > 0 ? static_cast<unsigned long long>(value) : 0;
    }

    double ClampPercent(double value)
    {
        if (value < 0.0)
            return 0.0;
        if (value > 100.0)
            return 100.0;
        return value;
    }

    std::wstring GetLastWinHttpErrorText(const wchar_t* prefix)
    {
        wchar_t buff[128];
        swprintf_s(buff, L"%s, error=%lu", prefix, GetLastError());
        return buff;
    }

    bool HttpGetQuota(const std::wstring& api_key, std::string& response, std::wstring& error_message)
    {
        HINTERNET hSession = WinHttpOpen(L"TrafficMonitor-ZhipuQuota/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (hSession == nullptr)
        {
            error_message = GetLastWinHttpErrorText(L"WinHttpOpen failed");
            return false;
        }

        WinHttpSetTimeouts(hSession, 5000, 5000, 10000, 10000);

        HINTERNET hConnect = WinHttpConnect(hSession, ZHIPU_QUOTA_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (hConnect == nullptr)
        {
            error_message = GetLastWinHttpErrorText(L"WinHttpConnect failed");
            WinHttpCloseHandle(hSession);
            return false;
        }

        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", ZHIPU_QUOTA_PATH, nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (hRequest == nullptr)
        {
            error_message = GetLastWinHttpErrorText(L"WinHttpOpenRequest failed");
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return false;
        }

        std::wstring headers = L"Authorization: " + api_key + L"\r\nContent-Type: application/json\r\n";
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

CZhipuQuota CZhipuQuota::m_instance;

CZhipuQuota::CZhipuQuota()
{
}

CZhipuQuota& CZhipuQuota::Instance()
{
    return m_instance;
}

DWORD WINAPI CZhipuQuota::ThreadCallback(LPVOID dwUser)
{
    std::wstring api_key = g_data.m_setting_data.api_key;
    std::string response;
    std::wstring error_message;

    if (HttpGetQuota(api_key, response, error_message))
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

IPluginItem* CZhipuQuota::GetItem(int index)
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

const wchar_t* CZhipuQuota::GetTooltipInfo()
{
    m_tooltip_info = g_data.GetTooltipText();
    return m_tooltip_info.c_str();
}

void CZhipuQuota::DataRequired()
{
    SendQuotaRequest(false);
}

ITMPlugin::OptionReturn CZhipuQuota::ShowOptionsDialog(void* hParent)
{
    COptionsDlg dlg;
    dlg.m_data = g_data.m_setting_data;
    if (dlg.DoModal(reinterpret_cast<HWND>(hParent)) == IDOK)
    {
        bool api_key_changed = (g_data.m_setting_data.api_key != dlg.m_data.api_key);
        g_data.m_setting_data = dlg.m_data;
        g_data.SaveConfig();
        if (api_key_changed)
            m_last_request_time = 0;
        SendQuotaRequest(true);
        return ITMPlugin::OR_OPTION_CHANGED;
    }
    return ITMPlugin::OR_OPTION_UNCHANGED;
}

const wchar_t* CZhipuQuota::GetInfo(PluginInfoIndex index)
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
        return L"https://open.bigmodel.cn";
    case TMI_VERSION:
        return L"1.00";
    default:
        break;
    }
    return L"";
}

void CZhipuQuota::OnExtenedInfo(ExtendedInfoIndex index, const wchar_t* data)
{
    switch (index)
    {
    case ITMPlugin::EI_CONFIG_DIR:
    {
        std::wstring cfg_dir(data);
        cfg_dir += L"ZhipuQuota\\";
        CreateDirectory(cfg_dir.c_str(), NULL);
        g_data.LoadConfig(cfg_dir);
        SendQuotaRequest(true);
    }
        break;
    default:
        break;
    }
}

int CZhipuQuota::GetCommandCount()
{
    return 1;
}

const wchar_t* CZhipuQuota::GetCommandName(int command_index)
{
    switch (command_index)
    {
    case 0:
        return g_data.StringRes(IDS_REFRESH_NOW).c_str();
    default:
        return nullptr;
    }
}

void CZhipuQuota::OnPluginCommand(int command_index, void* hWnd, void* para)
{
    if (command_index == 0)
        SendQuotaRequest(true);
}

void CZhipuQuota::SendQuotaRequest(bool force)
{
    if (m_is_thread_running.load())
        return;

    if (!g_data.HasApiKey())
    {
        g_data.SetError(L"API key is not configured.");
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

bool CZhipuQuota::ParseJsonData(const std::string& json_data, std::wstring& error_message)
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
        std::wstring msg = Utf8ToWide(JsonString(root, "msg"));
        error_message = msg.empty() ? L"Query failed." : msg;
        yyjson_doc_free(doc);
        return false;
    }

    yyjson_val* data = yyjson_obj_get(root, "data");
    yyjson_val* limits = data == nullptr ? nullptr : yyjson_obj_get(data, "limits");
    if (limits == nullptr || !yyjson_is_arr(limits))
    {
        yyjson_doc_free(doc);
        error_message = L"Missing data.limits.";
        return false;
    }

    struct TokenLimit
    {
        double percentage{};
        unsigned long long next_reset_time{};
    };
    std::vector<TokenLimit> token_limits;
    size_t limit_count = yyjson_arr_size(limits);
    for (size_t i = 0; i < limit_count; i++)
    {
        yyjson_val* limit = yyjson_arr_get(limits, i);
        if (limit == nullptr || !yyjson_is_obj(limit))
            continue;

        if (JsonString(limit, "type") == "TOKENS_LIMIT")
        {
            TokenLimit token_limit;
            token_limit.percentage = ClampPercent(JsonNumber(limit, "percentage"));
            token_limit.next_reset_time = JsonUInt64(limit, "nextResetTime");
            token_limits.push_back(token_limit);
        }
    }

    if (token_limits.empty())
    {
        yyjson_doc_free(doc);
        error_message = L"No TOKENS_LIMIT data.";
        return false;
    }

    std::sort(token_limits.begin(), token_limits.end(), [](const TokenLimit& lhs, const TokenLimit& rhs)
        {
            return lhs.next_reset_time < rhs.next_reset_time;
        });

    QuotaPlanData hour5;
    hour5.name = L"5h";
    hour5.used = token_limits[0].percentage;
    hour5.remaining = ClampPercent(100.0 - hour5.used);
    hour5.unit = L"%";
    hour5.next_reset_time = token_limits[0].next_reset_time;
    hour5.valid = true;

    QuotaPlanData weekly;
    weekly.name = L"Week";
    if (token_limits.size() > 1)
    {
        weekly.used = token_limits[1].percentage;
        weekly.remaining = ClampPercent(100.0 - weekly.used);
        weekly.unit = L"%";
        weekly.next_reset_time = token_limits[1].next_reset_time;
        weekly.valid = true;
    }

    std::wstring level = Utf8ToWide(JsonString(data, "level"));
    g_data.SetQuotaData(level, hour5, weekly);

    yyjson_doc_free(doc);
    return true;
}

ITMPlugin* TMPluginGetInstance()
{
    return &CZhipuQuota::Instance();
}
