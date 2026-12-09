// UXUI-Extreme: exact registry-value snapshots for disposable evaluator sessions.
// Include after the evaluator's Require and RegistryKey helpers. Callers must
// pass the disposable-environment guard and retire their children before Restore.
// SPDX-License-Identifier: MIT
#pragma once
#include <map>
#include <string>
#include <vector>

namespace ExtremeRegistryFixture
{
struct Value
{
    DWORD type=0;
    std::vector<BYTE> bytes;
    bool operator==(const Value &other) const { return type==other.type && bytes==other.bytes; }
};
using Values=std::map<std::wstring,Value>;

static Values ReadValues(const wchar_t *path)
{
    HKEY key=NULL;
    LONG result=RegOpenKeyExW(HKEY_CURRENT_USER,path,0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&key);
    if (result==ERROR_FILE_NOT_FOUND) return {};
    Require(result==ERROR_SUCCESS,"Cannot inspect disposable registry fixture.");
    Values values;
    try
    {
        DWORD count=0,maxName=0,maxBytes=0;
        Require(RegQueryInfoKeyW(key,NULL,NULL,NULL,NULL,NULL,NULL,&count,&maxName,&maxBytes,NULL,NULL)==ERROR_SUCCESS,
            "Cannot enumerate disposable registry fixture.");
        Require(count<2048 && maxName<32768 && maxBytes<16*1024*1024,"Unexpected registry fixture size.");
        std::vector<wchar_t> name(static_cast<size_t>(maxName)+2);
        std::vector<BYTE> bytes(static_cast<size_t>(maxBytes)+2);
        for (DWORD index=0;index<count;++index)
        {
            DWORD length=static_cast<DWORD>(name.size()),size=static_cast<DWORD>(bytes.size()),type=0;
            Require(RegEnumValueW(key,index,name.data(),&length,NULL,&type,bytes.data(),&size)==ERROR_SUCCESS,
                "Cannot read disposable registry fixture value.");
            values.emplace(std::wstring(name.data(),length),Value{type,std::vector<BYTE>(bytes.begin(),bytes.begin()+size)});
        }
    }
    catch (...) { RegCloseKey(key);throw; }
    RegCloseKey(key);
    return values;
}

// The test owns this disposable profile. Restore all values in these exact
// evaluator keys, including absent values, after every child has retired.
class SavedKey
{
public:
    explicit SavedKey(const wchar_t *path):m_Path(path),m_Values(ReadValues(path)) {}
    ~SavedKey() { if (!m_Restored) Restore(); }
    SavedKey(const SavedKey &)=delete;
    SavedKey &operator=(const SavedKey &)=delete;
    bool Restore()
    {
        if (m_Restored) return true;
        try
        {
            Values current=ReadValues(m_Path.c_str());
            RegistryKey key(m_Path.c_str());
            for (const auto &entry:current)
            {
                LONG result=RegDeleteValueW(key.key,entry.first.c_str());
                if (result!=ERROR_SUCCESS && result!=ERROR_FILE_NOT_FOUND) return false;
            }
            for (const auto &entry:m_Values)
                if (RegSetValueExW(key.key,entry.first.c_str(),0,entry.second.type,entry.second.bytes.data(),
                    static_cast<DWORD>(entry.second.bytes.size()))!=ERROR_SUCCESS) return false;
            m_Restored=ReadValues(m_Path.c_str())==m_Values;
        }
        catch (...) { return false; }
        return m_Restored;
    }
private:
    std::wstring m_Path;
    Values m_Values;
    bool m_Restored=false;
};

}
