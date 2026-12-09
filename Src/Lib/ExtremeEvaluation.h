// UXUI-Extreme: evaluator packages are for disposable machines, never the active shell.
// This launch guard prevents accidents; Windows Sandbox is the actual isolation boundary.
#pragma once
#include <windows.h>
#include <wchar.h>

namespace ExtremeEvaluation
{
inline bool EnvironmentEquals(const wchar_t *name, const wchar_t *expected)
{
    wchar_t value[80]={};
    DWORD length=GetEnvironmentVariableW(name,value,_countof(value));
    return length>0 && length<_countof(value) && _wcsicmp(value,expected)==0;
}

inline bool IsDisposableMachine()
{
    wchar_t user[256]={};
    DWORD length=_countof(user);
    if (GetUserNameW(user,&length) && _wcsicmp(user,L"WDAGUtilityAccount")==0)
        return true;
    // The hosted runner is a fresh VM. Self-hosted runners are deliberately excluded.
    return EnvironmentEquals(L"GITHUB_ACTIONS",L"true")
        && EnvironmentEquals(L"RUNNER_ENVIRONMENT",L"github-hosted")
        && EnvironmentEquals(L"RUNNER_OS",L"Windows");
}

inline bool IsEvaluatorPackage(HMODULE module=NULL)
{
    wchar_t path[32768]={};
    DWORD length=GetModuleFileNameW(module,path,_countof(path));
    if (!length || length>=_countof(path)-32)
        return true; // Ambiguous/truncated paths fail closed.
    wchar_t *name=wcsrchr(path,L'\\');
    if (!name) return true;
    wcscpy_s(name+1,_countof(path)-(name+1-path),L"EVALUATOR-ONLY");
    DWORD attributes=GetFileAttributesW(path);
    return attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_DIRECTORY);
}

inline bool IsEvaluatorProcess()
{
    wchar_t path[32768]={};
    DWORD length=GetModuleFileNameW(NULL,path,_countof(path));
    if (!length || length>=_countof(path)) return false;
    const wchar_t *name=wcsrchr(path,L'\\');
    name=name?name+1:path;
    return _wcsicmp(name,L"StartMenu.exe")==0
        || _wcsicmp(name,L"ExtremeEvaluator.exe")==0;
}

// Kernel32-only checks for DllMain. The workbench sets this process-local
// handshake only after validating the account outside the loader lock.
inline bool IsAuthorizedChildEnvironment()
{
    return EnvironmentEquals(L"OPEN_SHELL_EXTREME_DISPOSABLE_SESSION",L"1")
        && (EnvironmentEquals(L"USERNAME",L"WDAGUtilityAccount")
            || (EnvironmentEquals(L"GITHUB_ACTIONS",L"true")
                && EnvironmentEquals(L"RUNNER_ENVIRONMENT",L"github-hosted")
                && EnvironmentEquals(L"RUNNER_OS",L"Windows")));
}

inline bool CanLoadModule(HMODULE module)
{
    return !IsEvaluatorPackage(module) || (IsAuthorizedChildEnvironment() && IsEvaluatorProcess());
}
}
