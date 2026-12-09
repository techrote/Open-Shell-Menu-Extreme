// UXUI-Extreme: actual native search interaction checks in a disposable evaluator.
// Included after the workbench's launch/window helpers. No shell injection.
// SPDX-License-Identifier: MIT
#pragma once
#include <oleacc.h>
#include <iterator>
#include "ExtremeRegistryFixture.h"
#pragma comment(lib,"Oleacc.lib")
#pragma comment(lib,"OleAut32.lib")

namespace ExtremeSearchRegression
{
static const wchar_t *kAlpha=L"Extreme Probe Alpha";
static const wchar_t *kBeta=L"Extreme Probe Beta";

static fs::path ProbeRoot()
{
    wchar_t temporary[32768]={};
    DWORD length=GetTempPathW(_countof(temporary),temporary);
    Require(length && length<_countof(temporary),"Cannot resolve search-probe directory.");
    return fs::path(temporary)/L"OpenShellExtreme"/L"SearchProbe";
}

static std::string ReadSmall(const fs::path &path)
{
    if (!fs::is_regular_file(path) || fs::file_size(path)>1024) return {};
    std::ifstream stream(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
}

static std::string Observation(const wchar_t *name)
{
    return "{\"sourceCommit\":"+ExtremeEvidence::Quote(EXTREME_SOURCE_ID)+",\"fixture\":"+ExtremeEvidence::Quote(name)+"}";
}

// Only the two fixed fixture names and a freshly owned probe directory can write.
static int WriteFixture(const wchar_t *name,const fs::path &path)
{
    bool alpha=wcscmp(name,kAlpha)==0,beta=wcscmp(name,kBeta)==0;
    if ((!alpha && !beta) || !path.is_absolute() ||
        path.filename()!=(alpha?L"alpha.json":L"beta.json")) return 2;
    fs::path root=fs::weakly_canonical(ProbeRoot());
    fs::path parent=fs::weakly_canonical(path.parent_path());
    std::wstring prefix=root.wstring()+L"\\",actual=parent.wstring()+L"\\";
    if (actual.size()<=prefix.size() || _wcsnicmp(actual.c_str(),prefix.c_str(),prefix.size())!=0) return 2;
    if (ReadSmall(parent/L"OWNER")!=std::string(EXTREME_SOURCE_ID)+"\n") return 2;
    return ExtremeEvidence::Write(path.c_str(),Observation(name))?0:1;
}

static void Shortcut(const fs::path &path,const wchar_t *name,const fs::path &sentinel)
{
    IShellLinkW *link=NULL;
    Require(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))),"Cannot create search fixture shortcut.");
    std::wstring arguments=L"--fixture-sentinel "+QuoteArgument(name)+L" "+QuoteArgument(sentinel.wstring());
    HRESULT result=link->SetPath((g_Directory/L"ExtremeEvaluator.exe").c_str());
    if (SUCCEEDED(result)) result=link->SetArguments(arguments.c_str());
    if (SUCCEEDED(result)) result=link->SetDescription(L"Harmless, source-matched search regression fixture.");
    if (SUCCEEDED(result)) result=link->SetIconLocation(L"%SystemRoot%\\System32\\shell32.dll",15);
    IPersistFile *persist=NULL;
    if (SUCCEEDED(result)) result=link->QueryInterface(IID_PPV_ARGS(&persist));
    if (SUCCEEDED(result)) result=persist->Save(path.c_str(),TRUE);
    if (persist) persist->Release();
    link->Release();
    Require(SUCCEEDED(result),"Cannot save search fixture shortcut.");
}

static bool NameMatches(const wchar_t *name,const wchar_t *expected)
{
    if (!name) return false;
    if (_wcsicmp(name,expected)==0) return true;
    std::wstring shortcut=std::wstring(expected)+L".lnk";
    return _wcsicmp(name,shortcut.c_str())==0;
}

struct AccessibleQuery
{
    DWORD process;
    const wchar_t *name;
    bool found=false,focused=false;
};

static BOOL CALLBACK FindAccessible(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<AccessibleQuery*>(parameter);
    DWORD process=0;
    GetWindowThreadProcessId(window,&process);
    if (process!=query.process || !IsWindowVisible(window)) return TRUE;
    wchar_t className[80]={};
    GetClassNameW(window,className,_countof(className));
    if (wcscmp(className,L"OpenShell.CMenuContainer")!=0) return TRUE;
    IAccessible *accessible=NULL;
    if (FAILED(AccessibleObjectFromWindow(window,OBJID_CLIENT,IID_IAccessible,reinterpret_cast<void**>(&accessible))) || !accessible)
        return TRUE;
    long count=0;
    if (SUCCEEDED(accessible->get_accChildCount(&count)) && count>0 && count<=2048)
    {
        for (long index=1;index<=count;++index)
        {
            VARIANT child={};
            child.vt=VT_I4;child.lVal=index;
            BSTR name=NULL;
            bool matches=SUCCEEDED(accessible->get_accName(child,&name)) && NameMatches(name,query.name);
            if (name) SysFreeString(name);
            if (!matches) continue;
            query.found=true;
            // Autocomplete deliberately starts with no hot item. Select through
            // the product's real MSAA path, then verify the native focus state.
            accessible->accSelect(SELFLAG_TAKEFOCUS,child);
            VARIANT state={};
            if (SUCCEEDED(accessible->get_accState(child,&state)) && state.vt==VT_I4)
                query.focused=(state.lVal&STATE_SYSTEM_FOCUSED)!=0 && (state.lVal&STATE_SYSTEM_INVISIBLE)==0;
            VariantClear(&state);
            if (query.focused) break;
        }
    }
    accessible->Release();
    return query.focused?FALSE:TRUE;
}

static bool WaitForFocused(const Child &child,const wchar_t *name)
{
    ULONGLONG begin=GetTickCount64();
    while (GetTickCount64()-begin<20000)
    {
        AccessibleQuery query={child.pid,name};
        EnumWindows(FindAccessible,reinterpret_cast<LPARAM>(&query));
        if (query.focused) return true;
        if (WaitForSingleObject(child.process,50)==WAIT_OBJECT_0) return false;
    }
    return false;
}

static HWND WaitForSearchEdit(const Child &child,HWND menu)
{
    // The top-level native window can become visible before its edit child is
    // created. Observe that real initialization, without touching the measured
    // replacement-to-Enter interval or weakening the prior-result focus check.
    ULONGLONG begin=GetTickCount64();
    while (GetTickCount64()-begin<10000)
    {
        Require(WaitForSingleObject(child.process,0)==WAIT_TIMEOUT,
            "Native menu exited before search edit initialization.");
        DWORD owner=0;
        GetWindowThreadProcessId(menu,&owner);
        Require(IsWindow(menu) && owner==child.pid,
            "Native search menu lost its process-owned window during initialization.");
        HWND edit=NULL;
        EnumChildWindows(menu,FindSearchEdit,reinterpret_cast<LPARAM>(&edit));
        if (edit)
        {
            DWORD editOwner=0;
            GetWindowThreadProcessId(edit,&editOwner);
            if (editOwner==child.pid && IsWindowVisible(edit) && IsChild(menu,edit))
                return edit;
        }
        Require(WaitForSingleObject(child.process,50)==WAIT_TIMEOUT,
            "Native menu exited while waiting for its search edit.");
    }
    throw std::runtime_error("Native search edit did not initialize within ten seconds.");
}

static void SendBounded(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    DWORD_PTR result=0;
    Require(SendMessageTimeoutW(window,message,wParam,lParam,SMTO_ABORTIFHUNG|SMTO_BLOCK|SMTO_ERRORONEXIT,5000,&result)!=0,
        "Native search input timed out.");
    if (message==WM_SETTEXT) Require(result!=0,"Native search text was rejected.");
}
}

static int WriteSearchFixtureSentinel(const wchar_t *name,const fs::path &path)
{
    return ExtremeSearchRegression::WriteFixture(name,path);
}

static int RunSearchRegression(const fs::path &reportPath)
{
    using namespace ExtremeSearchRegression;
    Require(ExtremeEvaluation::IsDisposableMachine(),"Search regression requires a disposable environment.");
    Require(reportPath.is_absolute(),"Search report path must be absolute.");
    fs::create_directories(reportPath.parent_path());
    ExtremeRegistryFixture::SavedKey savedSettings(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremeRegistryFixture::SavedKey savedRoot(L"Software\\OpenShell\\StartMenu");
    ExtremeRegistryFixture::SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    PrepareFixtures();
    fs::path runDirectory=ProbeRoot()/(std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    Require(fs::create_directories(runDirectory),"Search probe directory must be fresh.");
    // Put targets below a folder so they cannot be mistaken for initially
    // visible pinned items before the initial search has actually completed.
    fs::path programDirectory=g_Fixtures/L"Menu"/(L"Search probe "+runDirectory.filename().wstring());
    Require(fs::create_directory(programDirectory),"Search fixture folder must be fresh.");
    std::ostringstream cases,failures;
    int caseCount=0,failureCount=0;
    for (int style=0;style<3;++style)
    {
        for (int pathQuery=0;pathQuery<2;++pathQuery)
        {
            std::wstring name=L"layout-"+std::to_wstring(style+1)+(pathQuery?L"-autocomplete-to-program":L"-program-to-program");
            fs::path directory=runDirectory/name;
            fs::create_directory(directory);
            Require(ExtremeEvidence::Write((directory/L"OWNER").c_str(),std::string(EXTREME_SOURCE_ID)+"\n"),"Cannot own search probe directory.");
            fs::path alpha=directory/L"alpha.json",beta=directory/L"beta.json";
            Child child;
            std::string error;
            bool selected=false,alphaActivated=false,betaActivated=false;
            ULONGLONG inputDelta=0;
            try
            {
                Shortcut(programDirectory/(std::wstring(kAlpha)+L".lnk"),kAlpha,alpha);
                Shortcut(programDirectory/(std::wstring(kBeta)+L".lnk"),kBeta,beta);
                Configure(0,0,style,96);
                {
                    RegistryKey settings(L"Software\\OpenShell\\StartMenu\\Settings");
                    WriteDword(settings.key,L"SearchDelay",1000);
                    WriteDword(settings.key,L"SearchInternet",0);
                    WriteDword(settings.key,L"MoreResults",0);
                    WriteDword(settings.key,L"EnableAccessibility",1);
                    WriteDword(settings.key,L"OpenPrograms",0);
                }
                child=Launch(g_Directory/L"StartMenu.exe",L"-nohook");
                HWND window=WaitWindow(child,L"OpenShell.CMenuContainer");
                Require(window!=NULL,"Native menu did not become visible.");
                HWND edit=WaitForSearchEdit(child,window);
                std::wstring initial=pathQuery?(programDirectory/L"Extreme Probe A").wstring():kAlpha;
                SendBounded(edit,WM_SETTEXT,0,reinterpret_cast<LPARAM>(initial.c_str()));
                selected=WaitForFocused(child,kAlpha);
                Require(selected,"The prior Alpha result was not visibly selected; test is inconclusive.");
                ULONGLONG changed=GetTickCount64();
                SendBounded(edit,WM_SETTEXT,0,reinterpret_cast<LPARAM>(kBeta));
                SendBounded(edit,WM_KEYDOWN,VK_RETURN,0);
                inputDelta=GetTickCount64()-changed;
                Require(inputDelta<1000,"Input/Enter exceeded the debounce window; test is inconclusive.");
                ULONGLONG deadline=GetTickCount64()+15000;
                while (GetTickCount64()<deadline && !fs::exists(alpha) && !fs::exists(beta)) Sleep(25);
                // Permit the fixture process to finish its write and exit before
                // the owned process job is retired.
                Sleep(150);
                alphaActivated=fs::exists(alpha);
                betaActivated=ReadSmall(beta)==Observation(kBeta);
                Require(!alphaActivated && betaActivated,"Enter activated the stale result or failed to activate Beta.");
            }
            catch (const std::exception &exception) { error=exception.what(); }
            if (child.process && !CloseChild(child) && error.empty())
                error="The native menu did not retire cleanly after the search probe.";
            if (caseCount++) cases<<',';
            cases<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"menuStyle\":"<<style
                <<",\"priorResultFocused\":"<<(selected?"true":"false")
                <<",\"typingDelayMilliseconds\":1000,\"replacementToEnterMilliseconds\":"<<inputDelta
                <<",\"staleAlphaActivated\":"<<(alphaActivated?"true":"false")
                <<",\"currentBetaActivated\":"<<(betaActivated?"true":"false")
                <<",\"passed\":"<<(error.empty()?"true":"false")<<"}";
            if (!error.empty())
            {
                if (failureCount++) failures<<',';
                failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"reason\":"<<ExtremeEvidence::Quote(error)<<"}";
            }
        }
    }
    // Remove only the two reserved shortcuts created by this probe.
    fs::remove(programDirectory/(std::wstring(kAlpha)+L".lnk"));
    fs::remove(programDirectory/(std::wstring(kBeta)+L".lnk"));
    fs::remove(programDirectory);
    bool cleanup=savedSettings.Restore();
    cleanup=savedRoot.Restore() && cleanup;
    cleanup=savedShared.Restore() && cleanup;
    if (!cleanup)
    {
        if (failureCount++) failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Disposable registry fixture restoration failed.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"native menu with Win32 input and MSAA result selection; not physical keyboard or shell acceptance\""
        <<",\"expectedScenarios\":6,\"fixtureValuesRestored\":"<<(cleanup?"true":"false")
        <<",\"scenarios\":["<<cases.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save native search report.");
    return failureCount?1:0;
}
