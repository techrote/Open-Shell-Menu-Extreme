// UXUI-Extreme: dependency-free evidence encoding shared by native qualification tools.
#pragma once
#include <windows.h>
#include <string>
#include <fstream>
#include <filesystem>

#ifndef EXTREME_SOURCE_COMMIT
#define EXTREME_SOURCE_COMMIT unrecorded
#endif
// Stringify a validated forty-hex-digit token after macro expansion. This avoids
// command-line quoting differences between MSBuild, cl.exe and PowerShell.
#define EXTREME_STRINGIZE_INNER(value) #value
#define EXTREME_STRINGIZE(value) EXTREME_STRINGIZE_INNER(value)
#define EXTREME_SOURCE_ID EXTREME_STRINGIZE(EXTREME_SOURCE_COMMIT)

namespace ExtremeEvidence
{
inline std::string Utf8(const wchar_t *value)
{
    if (!value || !*value) return {};
    int size=WideCharToMultiByte(CP_UTF8,0,value,-1,NULL,0,NULL,NULL);
    if (size<=1) return {};
    std::string result(size,'\0');
    WideCharToMultiByte(CP_UTF8,0,value,-1,&result[0],size,NULL,NULL);
    result.pop_back();
    return result;
}

inline std::string Quote(const std::string &value)
{
    std::string result="\"";
    const char *hex="0123456789abcdef";
    for (unsigned char ch:value)
    {
        if (ch=='\"' || ch=='\\') { result+='\\'; result+=char(ch); }
        else if (ch<32)
        {
            result+="\\u00"; result+=hex[ch>>4]; result+=hex[ch&15];
        }
        else result+=char(ch);
    }
    return result+'\"';
}

inline std::string Quote(const wchar_t *value) { return Quote(Utf8(value)); }

inline bool Write(const wchar_t *path, const std::string &content)
{
    std::ofstream file(std::filesystem::path(path),std::ios::binary|std::ios::trunc);
    file.write(content.data(),static_cast<std::streamsize>(content.size()));
    file.flush();
    return file.good();
}
}
