#pragma once
#include "PluginInterface.h"
#include "XiaomiQuotaItem.h"
#include <atomic>
#include <ctime>
#include <string>

class CXiaomiQuota : public ITMPlugin
{
private:
    CXiaomiQuota();

public:
    static CXiaomiQuota& Instance();

    virtual IPluginItem* GetItem(int index) override;
    virtual const wchar_t* GetTooltipInfo() override;
    virtual void DataRequired() override;
    virtual OptionReturn ShowOptionsDialog(void* hParent) override;
    virtual const wchar_t* GetInfo(PluginInfoIndex index) override;
    virtual void OnExtenedInfo(ExtendedInfoIndex index, const wchar_t* data) override;
    virtual int GetCommandCount() override;
    virtual const wchar_t* GetCommandName(int command_index) override;
    virtual void OnPluginCommand(int command_index, void* hWnd, void* para) override;

    void SendQuotaRequest(bool force);

private:
    static DWORD WINAPI ThreadCallback(LPVOID dwUser);
    bool ParseJsonData(const std::string& json_data, std::wstring& error_message);

private:
    static CXiaomiQuota m_instance;
    CXiaomiQuotaItem m_item;
    std::atomic_bool m_is_thread_running{};
    time_t m_last_request_time{};
    std::wstring m_tooltip_info;
};

#ifdef __cplusplus
extern "C" {
#endif
    __declspec(dllexport) ITMPlugin* TMPluginGetInstance();

#ifdef __cplusplus
}
#endif
