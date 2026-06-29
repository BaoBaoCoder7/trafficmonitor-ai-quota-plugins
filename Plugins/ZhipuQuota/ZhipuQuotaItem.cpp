#include "pch.h"
#include "ZhipuQuotaItem.h"
#include "DataManager.h"
#include <cwchar>

const wchar_t* CZhipuQuotaItem::GetItemName() const
{
    return g_data.StringRes(IDS_PLUGIN_ITEM_NAME).c_str();
}

const wchar_t* CZhipuQuotaItem::GetItemId() const
{
    return L"zhipuQuota";
}

const wchar_t* CZhipuQuotaItem::GetItemLableText() const
{
    return L"ZAI";
}

const wchar_t* CZhipuQuotaItem::GetItemValueText() const
{
    static std::wstring value_text;
    value_text = g_data.GetDisplayText();
    return value_text.c_str();
}

const wchar_t* CZhipuQuotaItem::GetItemValueSampleText() const
{
    return L"100%";
}

bool CZhipuQuotaItem::IsCustomDraw() const
{
    return false;
}

int CZhipuQuotaItem::GetItemWidthEx(void* hDC) const
{
    SIZE size{};
    const wchar_t* sample_text = L"ZAI 100%";
    GetTextExtentPoint32W(reinterpret_cast<HDC>(hDC), sample_text, static_cast<int>(wcslen(sample_text)), &size);
    return size.cx;
}
