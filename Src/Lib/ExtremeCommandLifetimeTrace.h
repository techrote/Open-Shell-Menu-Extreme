// UXUI-Extreme: diagnostic branch only. Do not include in distributable source.
#pragma once
#include <windows.h>
#include <stdio.h>

namespace ExtremeCommandLifetime
{
// One small append per observation; no waiting, launch flags, or command text.
// The environment variable is set only by the disposable diagnostic workflow.
// Last-error state is preserved so instrumentation does not affect API checks.
inline void Write(const char *event,ULONGLONG value1=0,ULONGLONG value2=0)
{
    const DWORD savedError=GetLastError();
    LARGE_INTEGER counter={},frequency={};
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    FILETIME utc={};GetSystemTimeAsFileTime(&utc);
    ULARGE_INTEGER timestamp={};timestamp.LowPart=utc.dwLowDateTime;timestamp.HighPart=utc.dwHighDateTime;
    wchar_t path[32768];
    DWORD length=GetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_COMMAND_TRACE",path,_countof(path));
    if(length>0 && length<_countof(path))
    {
        HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file!=INVALID_HANDLE_VALUE)
        {
            char line[384];
            int count=_snprintf_s(line,_countof(line),_TRUNCATE,"%lu,%lu,%lld,%lld,%llu,%s,%llu,%llu\r\n",
                GetCurrentProcessId(),GetCurrentThreadId(),counter.QuadPart,frequency.QuadPart,
                timestamp.QuadPart,event,value1,value2);
            DWORD written=0;
            if(count>0)WriteFile(file,line,static_cast<DWORD>(count),&written,NULL);
            CloseHandle(file);
        }
    }
    SetLastError(savedError);
}
}
