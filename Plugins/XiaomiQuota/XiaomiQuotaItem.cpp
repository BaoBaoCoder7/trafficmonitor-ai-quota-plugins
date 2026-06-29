#include "pch.h"
#include "XiaomiQuotaItem.h"
#include "DataManager.h"
#include <cwchar>

const wchar_t* CXiaomiQuotaItem::GetItemName() const
{
    return g_data.StringRes(IDS_PLUGIN_ITEM_NAME).c_str();
}

const wchar_t* CXiaomiQuotaItem::GetItemId() const
{
    return L"XiaomiQuota";
}

const wchar_t* CXiaomiQuotaItem::GetItemLableText() const
{
    return L"MiMo";
}

const wchar_t* CXiaomiQuotaItem::GetItemValueText() const
{
    static std::wstring value_text;
    value_text = g_data.GetDisplayText();
    return value_text.c_str();
}

const wchar_t* CXiaomiQuotaItem::GetItemValueSampleText() const
{
    return L"100%";
}

bool CXiaomiQuotaItem::IsCustomDraw() const
{
    return false;
}

int CXiaomiQuotaItem::GetItemWidthEx(void* hDC) const
{
    SIZE size{};
    const wchar_t* sample_text = L"MiMo 100%";
    GetTextExtentPoint32W(reinterpret_cast<HDC>(hDC), sample_text, static_cast<int>(wcslen(sample_text)), &size);
    return size.cx;
}
