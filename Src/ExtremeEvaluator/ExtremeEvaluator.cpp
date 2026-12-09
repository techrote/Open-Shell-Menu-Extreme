// UXUI-Extreme: a native workbench for disposable Windows machines.
// The actual Open-Shell executable/DLLs render every menu and settings capture.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include "ExtremeEvaluation.h"
#include "ExtremeEvidence.h"
#include "ExtremeCaptureBackdrop.h"

namespace fs=std::filesystem;
static const wchar_t *kThemes[]={L"Extreme Workshop",L"Extreme Foundry",L"Extreme Slate"};
static const wchar_t *kVariations[][3]={{L"Cobalt",L"Olive",L"Oxblood"},{L"Copper",L"Patina",L"Graphite"},{L"Blue",L"Stone",L"Dusk"}};
static const wchar_t *kStyles[]={L"Classic single column",L"Classic two columns",L"Windows 7"};
static const int kDpis[]={0,96,120,144,168,192,216,240};
static fs::path g_Directory,g_Fixtures,g_Evidence;
static HINSTANCE g_Instance;
static HFONT g_Font=NULL,g_TitleFont=NULL;
static UINT g_Dpi=96;
static HWND g_Window=NULL;
static ULONG_PTR g_GdiToken=0;

static std::wstring QuoteArgument(const std::wstring &value)
{
    std::wstring out=L"\"";
    size_t slashes=0;
    for (wchar_t ch:value)
    {
        if (ch==L'\\') { ++slashes; continue; }
        if (ch==L'"') { out.append(slashes*2+1,L'\\'); out+=ch; }
        else { out.append(slashes,L'\\'); out+=ch; }
        slashes=0;
    }
    out.append(slashes*2,L'\\');
    out+=L'"';
    return out;
}

static void Require(bool ok,const char *message)
{
    if (!ok) throw std::runtime_error(message);
}

static void WriteDword(HKEY key,const wchar_t *name,DWORD value)
{
    Require(RegSetValueExW(key,name,0,REG_DWORD,reinterpret_cast<const BYTE*>(&value),sizeof(value))==ERROR_SUCCESS,"Cannot write evaluator settings.");
}

static void WriteText(HKEY key,const wchar_t *name,const std::wstring &value)
{
    Require(RegSetValueExW(key,name,0,REG_SZ,reinterpret_cast<const BYTE*>(value.c_str()),static_cast<DWORD>((value.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS,"Cannot write evaluator text setting.");
}

static void WriteMulti(HKEY key,const wchar_t *name,std::wstring value)
{
    std::replace(value.begin(),value.end(),L'\n',L'\0');
    if (value.empty() || value.back()!=L'\0') value+=L'\0';
    value+=L'\0';
    Require(RegSetValueExW(key,name,0,REG_MULTI_SZ,reinterpret_cast<const BYTE*>(value.data()),static_cast<DWORD>(value.size()*sizeof(wchar_t)))==ERROR_SUCCESS,"Cannot write evaluator skin options.");
}

struct RegistryKey
{
    HKEY key=NULL;
    explicit RegistryKey(const wchar_t *path)
    {
        Require(RegCreateKeyExW(HKEY_CURRENT_USER,path,0,NULL,0,KEY_SET_VALUE|KEY_WOW64_64KEY,NULL,&key,NULL)==ERROR_SUCCESS,"Cannot create disposable evaluator settings.");
    }
    ~RegistryKey() { if(key) RegCloseKey(key); }
    RegistryKey(const RegistryKey &)=delete;
    RegistryKey &operator=(const RegistryKey &)=delete;
};

static void CreateShortcut(const fs::path &path,const wchar_t *name,int icon)
{
    fs::create_directories(path.parent_path());
    IShellLinkW *link=NULL;
    Require(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))),"Cannot create fixture shortcut.");
    fs::path exe=g_Directory/L"ExtremeEvaluator.exe";
    std::wstring args=L"--fixture "+QuoteArgument(name);
    HRESULT result=link->SetPath(exe.c_str());
    if (SUCCEEDED(result)) result=link->SetArguments(args.c_str());
    if (SUCCEEDED(result)) result=link->SetDescription(L"Harmless Open-Shell evaluator fixture.");
    if (SUCCEEDED(result)) result=link->SetIconLocation(L"%SystemRoot%\\System32\\shell32.dll",icon);
    IPersistFile *persist=NULL;
    if (SUCCEEDED(result)) result=link->QueryInterface(IID_PPV_ARGS(&persist));
    if (SUCCEEDED(result)) result=persist->Save(path.c_str(),TRUE);
    if (persist) persist->Release();
    link->Release();
    Require(SUCCEEDED(result),"Cannot save fixture shortcut.");
}

static void PrepareFixtures()
{
    Require(ExtremeEvaluation::IsDisposableMachine(),"Evaluator is restricted to a disposable machine.");
    wchar_t temp[32768]={};
    DWORD n=GetTempPathW(_countof(temp),temp);
    Require(n && n<_countof(temp),"Cannot resolve disposable temporary path.");
    g_Fixtures=fs::path(temp)/L"OpenShellExtreme"/L"Fixtures";
    fs::create_directories(g_Fixtures/L"Menu");
    fs::create_directories(g_Fixtures/L"Programs");
    fs::create_directories(g_Fixtures/L"Empty");
    fs::create_directories(g_Fixtures/L"Programs"/L"Empty category");
    struct Fixture { const wchar_t *name,*group; int icon; };
    const Fixture fixtures[]={
        {L"Terminal",L"Tools",15},{L"Resource Monitor",L"Tools",21},{L"File Workshop",L"Tools",4},
        {L"Project Notes",L"Work",70},{L"Build Console",L"Work",15},{L"Reference Library",L"Work",23},
        {L"Vector Studio",L"Creative",39},{L"Pixel Editor",L"Creative",141},{L"Audio Bench",L"Creative",40},
        {L"Disk Inspector",L"Maintenance",8},{L"Backup Planner",L"Maintenance",46},{L"System Report",L"Maintenance",21},
        {L"Long application name for typography and clipping",L"Typography",23},{L"Résumé — Ελληνικά — 日本語",L"Typography",70}
    };
    for (const auto &fixture:fixtures)
        CreateShortcut(g_Fixtures/L"Programs"/fixture.group/(std::wstring(fixture.name)+L".lnk"),fixture.name,fixture.icon);
    for (int index:{0,1,3,4,5,6,7,8})
        CreateShortcut(g_Fixtures/L"Menu"/(std::wstring(fixtures[index].name)+L".lnk"),fixtures[index].name,fixtures[index].icon);
}

static void Configure(int theme,int variation,int style,int dpi,int density=-1,int type=-1)
{
    Require(theme>=0 && theme<3 && variation>=0 && variation<3 && style>=0 && style<3,"Invalid evaluator selection.");
    // Preserve each authored family composition until a control is changed explicitly.
    if (density<0) density=theme==2?1:0;
    if (type<0) type=theme==0?0:1;
    Require(density<3 && type<3,"Invalid spacing or type selection.");
    RegistryKey root(L"Software\\OpenShell\\StartMenu");
    WriteDword(root.key,L"ShowedStyle2",1);
    RegistryKey settings(L"Software\\OpenShell\\StartMenu\\Settings");
    WriteDword(settings.key,L"MenuStyle",style);
    WriteDword(settings.key,L"OverrideDPI",dpi);
    WriteDword(settings.key,L"PinnedPrograms",1);
    WriteDword(settings.key,L"RecentPrograms",0);
    WriteDword(settings.key,L"SearchBox",1);
    WriteDword(settings.key,L"SearchTrack",0);
    WriteDword(settings.key,L"SearchFiles",0);
    WriteDword(settings.key,L"SearchPath",0);
    WriteDword(settings.key,L"SearchMetroApps",0);
    WriteDword(settings.key,L"SearchMetroSettings",0);
    WriteDword(settings.key,L"CheckWinUpdates",0);
    WriteDword(settings.key,L"AutoStart",0);
    WriteDword(settings.key,L"EnableStartButton",0);
    WriteDword(settings.key,L"CustomTaskbar",0);
    WriteDword(settings.key,L"StartScreenShortcut",0);
    WriteDword(settings.key,L"MainMenuAnimation",0);
    WriteDword(settings.key,L"SubMenuAnimation",0);
    WriteDword(settings.key,L"ShutdownCommand",0);
    WriteDword(settings.key,L"Shutdown",0);
    WriteDword(settings.key,L"LogOff",0);
    WriteDword(settings.key,L"Undock",0);
    WriteDword(settings.key,L"ShowAppsMenu",0);
    WriteDword(settings.key,L"AllProgramsMetro",0);
    WriteDword(settings.key,L"SearchPrograms",1);
    WriteDword(settings.key,L"SearchSubWord",1);
    WriteDword(settings.key,L"EnableAccessibility",1);
    WriteDword(settings.key,L"MainMenuScrollSpeed",3);
    WriteText(settings.key,L"PinnedItemsPath",(g_Fixtures/L"Menu").wstring());
    WriteText(settings.key,L"FolderStartMenu",(g_Fixtures/L"Menu").wstring());
    WriteText(settings.key,L"FolderCommonStartMenu",(g_Fixtures/L"Empty").wstring());
    WriteText(settings.key,L"FolderPrograms",(g_Fixtures/L"Programs").wstring());
    WriteText(settings.key,L"FolderCommonPrograms",(g_Fixtures/L"Empty").wstring());
    const wchar_t *captions[]={L"EXTREME WORKSHOP",L"EXTREME FOUNDRY",L"EXTREME SLATE"};
    WriteText(settings.key,L"MenuCaption",captions[theme]);
    const wchar_t *densityNames[]={L"DENSITY_COMPACT",L"DENSITY_COMFORTABLE",L"DENSITY_TOUCH"};
    const wchar_t *typeNames[]={L"TYPE_SMALL",L"TYPE_MEDIUM",L"TYPE_LARGE"};
    std::wstring options;
    for (int i=0;i<3;i++)
        options+=std::wstring(densityNames[i])+L"="+(i==density?L"1\n":L"0\n");
    for (int i=0;i<3;i++)
        options+=std::wstring(typeNames[i])+L"="+(i==type?L"1\n":L"0\n");
    for (const wchar_t *suffix:{L"C1",L"C2",L"W7",L"A"})
    {
        WriteText(settings.key,(std::wstring(L"Skin")+suffix).c_str(),kThemes[theme]);
        WriteText(settings.key,(std::wstring(L"SkinVariation")+suffix).c_str(),kVariations[theme][variation]);
        WriteMulti(settings.key,(std::wstring(L"SkinOptions")+suffix).c_str(),options);
    }
}

struct Child
{
    HANDLE process=NULL,job=NULL;
    DWORD pid=0;
};
static Child g_Child;

static BOOL CALLBACK CloseWindowEnum(HWND window,LPARAM parameter)
{
    DWORD pid=0;
    GetWindowThreadProcessId(window,&pid);
    if (pid==static_cast<DWORD>(parameter)) PostMessageW(window,WM_CLOSE,0,0);
    return TRUE;
}

static bool CloseChild(Child &child)
{
    if (!child.process) return true;
    bool graceful=true;
    if (WaitForSingleObject(child.process,0)==WAIT_TIMEOUT)
    {
        EnumWindows(CloseWindowEnum,child.pid);
        if (WaitForSingleObject(child.process,5000)!=WAIT_OBJECT_0)
        {
            // Only the exact child process handle is terminated. No process-name kills.
            TerminateProcess(child.process,125);
            WaitForSingleObject(child.process,3000);
            graceful=false;
        }
    }
    DWORD exitCode=0;
    if (!GetExitCodeProcess(child.process,&exitCode) || exitCode!=0) graceful=false;
    CloseHandle(child.process);
    CloseHandle(child.job);
    child={};
    return graceful;
}

static Child Launch(const fs::path &exe,const std::wstring &arguments)
{
    // UXUI-Extreme: finish allocations before acquiring a raw process-job handle.
    std::wstring command=QuoteArgument(exe.wstring())+L" "+arguments;
    Child child;
    child.job=CreateJobObjectW(NULL,NULL);
    Require(child.job!=NULL,"Cannot create evaluator child job.");
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={};
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(child.job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))
    {
        CloseHandle(child.job);
        throw std::runtime_error("Cannot bound evaluator child lifetime.");
    }
    STARTUPINFOW start={sizeof(start)};
    PROCESS_INFORMATION process={};
    if (!CreateProcessW(exe.c_str(),command.data(),NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,g_Directory.c_str(),&start,&process))
    {
        CloseHandle(child.job);
        throw std::runtime_error("Cannot launch source-matched native evaluator component.");
    }
    if (!AssignProcessToJobObject(child.job,process.hProcess))
    {
        TerminateProcess(process.hProcess,125);
        CloseHandle(process.hThread); CloseHandle(process.hProcess); CloseHandle(child.job);
        throw std::runtime_error("Child isolation job assignment failed; process was not resumed.");
    }
    child.process=process.hProcess;
    child.pid=process.dwProcessId;
    if (ResumeThread(process.hThread)==static_cast<DWORD>(-1))
    {
        CloseHandle(process.hThread);
        CloseChild(child);
        throw std::runtime_error("Cannot resume evaluator child.");
    }
    CloseHandle(process.hThread);
    return child;
}

struct WindowQuery { DWORD pid; const wchar_t *className; HWND window; };
static BOOL CALLBACK FindWindowEnum(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<WindowQuery*>(parameter);
    DWORD pid=0;
    GetWindowThreadProcessId(window,&pid);
    if (pid!=query.pid || !IsWindowVisible(window)) return TRUE;
    wchar_t name[256]={};
    GetClassNameW(window,name,_countof(name));
    if (query.className && wcscmp(name,query.className)!=0) return TRUE;
    RECT rect={};
    GetWindowRect(window,&rect);
    if (rect.right-rect.left<120 || rect.bottom-rect.top<80) return TRUE;
    query.window=window;
    return FALSE;
}

static HWND WaitWindow(const Child &child,const wchar_t *className,DWORD timeout=20000)
{
    ULONGLONG start=GetTickCount64();
    do
    {
        WindowQuery query={child.pid,className,NULL};
        EnumWindows(FindWindowEnum,reinterpret_cast<LPARAM>(&query));
        if (query.window) return query.window;
        if (WaitForSingleObject(child.process,50)==WAIT_OBJECT_0) return NULL;
    } while (GetTickCount64()-start<timeout);
    return NULL;
}

static bool CaptureWindow(HWND window,const fs::path &path,int &width,int &height,std::string &failure,const std::vector<HWND> *cascade=NULL)
{
    auto fail=[&](const std::string &reason) { failure=reason; return false; };
    if (!IsWindow(window) || !IsWindowVisible(window))
        return fail("Native window was closed or hidden before capture.");
    std::vector<HWND> windows=cascade?*cascade:std::vector<HWND>{window};
    DWORD owner=0;GetWindowThreadProcessId(window,&owner);
    auto bounds=[&](RECT &result)
    {
        bool first=true;
        for(HWND part:windows)
        {
            DWORD process=0;GetWindowThreadProcessId(part,&process);
            RECT current={};
            if(process!=owner || !IsWindowVisible(part) || !GetWindowRect(part,&current)) return false;
            // PerMonitorV2 coordinates are physical pixels. DWM supplies the
            // visible frame without the transparent resize margins of dialogs.
            RECT painted={};
            if(SUCCEEDED(DwmGetWindowAttribute(part,DWMWA_EXTENDED_FRAME_BOUNDS,&painted,sizeof(painted)))
                && painted.right>painted.left && painted.bottom>painted.top
                && painted.left>=current.left && painted.top>=current.top
                && painted.right<=current.right && painted.bottom<=current.bottom)
                current=painted;
            if(first) { result=current;first=false; }
            else UnionRect(&result,&result,&current);
        }
        return !first;
    };
    RECT rect={};
    if (!bounds(rect)) return fail("Cannot bound the visible process-owned native windows.");
    width=rect.right-rect.left; height=rect.bottom-rect.top;
    RECT desktop={GetSystemMetrics(SM_XVIRTUALSCREEN),GetSystemMetrics(SM_YVIRTUALSCREEN),0,0};
    desktop.right=desktop.left+GetSystemMetrics(SM_CXVIRTUALSCREEN);
    desktop.bottom=desktop.top+GetSystemMetrics(SM_CYVIRTUALSCREEN);
    auto geometry=[&]()
    {
        std::ostringstream detail;
        detail<<" rect=("<<rect.left<<','<<rect.top<<','<<rect.right<<','<<rect.bottom
            <<") desktop=("<<desktop.left<<','<<desktop.top<<','<<desktop.right<<','<<desktop.bottom<<')';
        return detail.str();
    };
    if (width<120 || height<80 || width>8192 || height>8192)
        return fail("Native window has invalid capture dimensions."+geometry());
    if (width>desktop.right-desktop.left || height>desktop.bottom-desktop.top)
        return fail("Native window exceeds the available desktop."+geometry());
    // The no-hook developer menu may start one border pixel beyond the taskbar.
    // Reposition this exact process-owned window, without changing its size or DPI.
    int x=desktop.left+(desktop.right-desktop.left-width)/2;
    int y=desktop.top+(desktop.bottom-desktop.top-height)/2;
    int dx=x-rect.left,dy=y-rect.top;
    for(HWND part:windows)
    {
        RECT current={};
        if(!GetWindowRect(part,&current) || !SetWindowPos(part,NULL,current.left+dx,current.top+dy,0,0,
            SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_SHOWWINDOW))
            return fail("Cannot position native window for capture."+geometry());
    }
    SetWindowPos(window,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    SetForegroundWindow(window);
    UpdateWindow(window);
    DwmFlush();
    Sleep(150);
    if (!IsWindowVisible(window) || !bounds(rect))
        return fail("Native window disappeared while being positioned.");
    if (rect.left<desktop.left || rect.top<desktop.top || rect.right>desktop.right || rect.bottom>desktop.bottom)
        return fail("Native window remains clipped after positioning."+geometry());
    if(rect.right-rect.left!=width || rect.bottom-rect.top!=height)
        return fail("Native window dimensions changed during capture; retry on a stable display."+geometry());
    ExtremeCaptureBackdrop::Scope backdrop;
    if(!backdrop.ShowBehind(rect,windows,failure)) return false;
    HDC screen=GetDC(NULL),memory=CreateCompatibleDC(screen);
    HBITMAP bitmap=CreateCompatibleBitmap(screen,width,height);
    if (!screen || !memory || !bitmap)
    {
        if(bitmap) DeleteObject(bitmap);
        if(memory) DeleteDC(memory);
        if(screen) ReleaseDC(NULL,screen);
        return fail("Cannot allocate a native capture surface.");
    }
    HGDIOBJ old=SelectObject(memory,bitmap);
    bool ok=BitBlt(memory,0,0,width,height,screen,rect.left,rect.top,SRCCOPY|CAPTUREBLT)!=FALSE;
    SelectObject(memory,old);
    if (ok)
    {
        UINT count=0,size=0;
        Gdiplus::GetImageEncodersSize(&count,&size);
        std::vector<BYTE> storage(size);
        auto encoders=reinterpret_cast<Gdiplus::ImageCodecInfo*>(storage.data());
        ok=size && Gdiplus::GetImageEncoders(count,size,encoders)==Gdiplus::Ok;
        bool saved=false;
        if (ok)
        {
            for (UINT i=0;i<count;i++)
                if (wcscmp(encoders[i].MimeType,L"image/png")==0)
                {
                    Gdiplus::Bitmap image(bitmap,NULL);
                    saved=image.Save(path.c_str(),&encoders[i].Clsid,NULL)==Gdiplus::Ok;
                    break;
                }
        }
        ok=saved;
    }
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(NULL,screen);
    if(!backdrop.Close(failure)) return false;
    if(!ok) failure="Screen BitBlt or PNG encoder failed."+geometry();
    return ok;
}

static int ProbeSkins(const fs::path &report)
{
    Require(report.is_absolute(),"Native skin report path must be absolute.");
    HMODULE module=LoadLibraryExW((g_Directory/L"StartMenuDLL.dll").c_str(),NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (!module) return 4;
    using Probe=int(WINAPI*)(const wchar_t*);
    auto probe=reinterpret_cast<Probe>(GetProcAddress(module,"ExtremeProbeSkins"));
    // The DLL starts asynchronous initialization on attach. Only its real
    // export joins that thread; on a missing export retain it until process exit.
    if (!probe) return 5;
    int code=probe(report.c_str());
    FreeLibrary(module);
    return code;
}

static int ExplorerSettings()
{
    HMODULE module=LoadLibraryExW((g_Directory/L"ClassicExplorer64.dll").c_str(),NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (!module) return 4;
    using Show=void(*)();
    auto show=reinterpret_cast<Show>(GetProcAddress(module,"ShowExplorerSettings"));
    // ShowExplorerSettings joins initialization before opening the native modal.
    // A missing export must not unload an initialization thread still in flight.
    if (!show) return 5;
    show();
    FreeLibrary(module);
    return 0;
}

static BOOL CALLBACK FindSearchEdit(HWND window,LPARAM parameter)
{
    wchar_t name[80]={};
    GetClassNameW(window,name,_countof(name));
    if (_wcsicmp(name,L"Edit")==0 && IsWindowVisible(window))
    {
        *reinterpret_cast<HWND*>(parameter)=window;
        return FALSE;
    }
    return TRUE;
}

#include "ExtremeSearchRegression.h"
#include "ExtremePresetRegression.h"
#include "ExtremeAccessibilityProbe.h"
#include "ExtremeExplorerRegression.h"
#include "ExtremeAccessibilityRegression.h"

struct MenuWindows { DWORD process;std::vector<HWND> windows; };
static BOOL CALLBACK CollectMenuWindows(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<MenuWindows*>(parameter);
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    wchar_t name[80]={};GetClassNameW(window,name,_countof(name));
    if(process==query.process && IsWindowVisible(window) && wcscmp(name,L"OpenShell.CMenuContainer")==0)
        query.windows.push_back(window);
    return TRUE;
}

struct MenuAction
{
    DWORD process;
    const wchar_t *name;
    HWND window=NULL;
    bool done=false;
    std::wstring observed;
};

static BOOL CALLBACK ActivateMenuItem(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<MenuAction*>(parameter);
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    wchar_t name[80]={};GetClassNameW(window,name,_countof(name));
    if(process!=query.process || !IsWindowVisible(window) || wcscmp(name,L"OpenShell.CMenuContainer")!=0) return TRUE;
    IAccessible *accessible=NULL;
    if(FAILED(AccessibleObjectFromWindow(window,OBJID_CLIENT,IID_IAccessible,reinterpret_cast<void**>(&accessible))) || !accessible) return TRUE;
    long count=0;
    if(SUCCEEDED(accessible->get_accChildCount(&count)) && count>0 && count<2048)
        for(long index=1;index<=count;index++)
        {
            VARIANT child={};child.vt=VT_I4;child.lVal=index;
            BSTR label=NULL;
            bool match=SUCCEEDED(accessible->get_accName(child,&label)) && label && _wcsicmp(label,query.name)==0;
            if(label && query.observed.size()<8192) { query.observed+=L" | ";query.observed+=label; }
            if(label) SysFreeString(label);
            if(!match) continue;
            HRESULT selected=accessible->accSelect(SELFLAG_TAKEFOCUS,child);
            VARIANT state={};
            if(SUCCEEDED(selected) && SUCCEEDED(accessible->get_accState(child,&state)) && state.vt==VT_I4)
            {
                DWORD flags=static_cast<DWORD>(state.lVal);
                query.done=(flags&(STATE_SYSTEM_FOCUSED|STATE_SYSTEM_HASPOPUP))==(STATE_SYSTEM_FOCUSED|STATE_SYSTEM_HASPOPUP)
                    && (flags&(STATE_SYSTEM_INVISIBLE|STATE_SYSTEM_UNAVAILABLE))==0;
                if(query.done) query.window=window;
            }
            VariantClear(&state);
            break;
        }
    accessible->Release();
    return query.done?FALSE:TRUE;
}

static HWND OpenNativeItem(const Child &child,const wchar_t *name)
{
    MenuWindows before={child.pid,{}};
    EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&before));
    ULONGLONG start=GetTickCount64();
    std::wstring lastSeen;
    HWND selected=NULL;
    while(GetTickCount64()-start<15000)
    {
        MenuAction action={child.pid,name};
        EnumWindows(ActivateMenuItem,reinterpret_cast<LPARAM>(&action));
        lastSeen=std::move(action.observed);
        if(action.done) { selected=action.window;break; }
        Require(WaitForSingleObject(child.process,50)!=WAIT_OBJECT_0,"Native menu exited during submenu selection.");
    }
    if(!selected)
        throw std::runtime_error("Native accessible submenu item was not available: "+ExtremeEvidence::Utf8(name)
            +"; observed native entries:"+ExtremeEvidence::Utf8(lastSeen.c_str()));
    // MSAA identifies and focuses the real folder; ordinary window dispatch opens
    // it after its accessibility COM callback has returned. Forward respects RTL
    // and split-folder behavior. No screen coordinates or command execution.
    DWORD owner=0;GetWindowThreadProcessId(selected,&owner);
    Require(owner==child.pid && IsWindowVisible(selected),"Selected native folder window is no longer available.");
    WPARAM forward=(GetWindowLongPtrW(selected,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)?VK_LEFT:VK_RIGHT;
    LPARAM keyData=1|(static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(forward),MAPVK_VK_TO_VSC))<<16)|(1L<<24);
    Require(PostMessageW(selected,WM_KEYDOWN,forward,keyData)!=FALSE,"Cannot post native folder navigation.");
    Require(PostMessageW(selected,WM_KEYUP,forward,keyData|(1LL<<30)|(1LL<<31))!=FALSE,"Cannot finish native folder navigation.");
    start=GetTickCount64();
    while(GetTickCount64()-start<15000)
    {
        MenuWindows after={child.pid,{}};
        EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&after));
        for(HWND candidate:after.windows)
            if(std::find(before.windows.begin(),before.windows.end(),candidate)==before.windows.end())
            {
                IAccessible *accessible=NULL;
                long count=0;
                bool ready=SUCCEEDED(AccessibleObjectFromWindow(candidate,OBJID_CLIENT,IID_IAccessible,
                    reinterpret_cast<void**>(&accessible))) && accessible
                    && SUCCEEDED(accessible->get_accChildCount(&count)) && count>0;
                if(accessible) accessible->Release();
                if(ready) { Sleep(150);return candidate; }
            }
        Require(WaitForSingleObject(child.process,50)!=WAIT_OBJECT_0,"Native menu exited during submenu opening.");
    }
    throw std::runtime_error("Native folder navigation did not expose a new accessible submenu: "+ExtremeEvidence::Utf8(name));
}

static BOOL CALLBACK DismissTooltip(HWND window,LPARAM parameter)
{
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    wchar_t name[80]={};GetClassNameW(window,name,_countof(name));
    if(process==static_cast<DWORD>(parameter) && _wcsicmp(name,TOOLTIPS_CLASSW)==0)
        SendMessageW(window,TTM_POP,0,0);
    return TRUE;
}

struct ParkedPointer
{
    POINT original={};
    bool restore=false;
    ParkedPointer()
    {
        restore=GetCursorPos(&original)!=FALSE;
        SetCursorPos(GetSystemMetrics(SM_XVIRTUALSCREEN)+GetSystemMetrics(SM_CXVIRTUALSCREEN)-1,
            GetSystemMetrics(SM_YVIRTUALSCREEN)+GetSystemMetrics(SM_CYVIRTUALSCREEN)-1);
    }
    ~ParkedPointer() { if(restore) SetCursorPos(original.x,original.y); }
};

// UXUI-Extreme: actual split-control rendering, navigation and isolated command evidence.
#include "ExtremeSplitRegression.h"
#include "ExtremeCommandHandleRegression.h"

struct Scenario
{
    std::wstring name;
    int theme=0,variation=0,style=2,dpi=96;
    std::wstring arguments=L"-nohook";
    bool evaluator=false,search=false;
    int density=-1,type=-1;
    const wchar_t *submenu=NULL;
};

static int CaptureMatrix(const fs::path &output)
{
    Require(ExtremeEvaluation::IsDisposableMachine(),"Native capture requires a disposable environment.");
    Require(output.is_absolute(),"Evidence path must be absolute.");
    fs::create_directories(output);
    ExtremeRegistryFixture::SavedKey savedMenu(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremeRegistryFixture::SavedKey savedMenuRoot(L"Software\\OpenShell\\StartMenu");
    ExtremeRegistryFixture::SavedKey savedExplorer(L"Software\\OpenShell\\ClassicExplorer\\Settings");
    ExtremeRegistryFixture::SavedKey savedExplorerRoot(L"Software\\OpenShell\\ClassicExplorer");
    ExtremeRegistryFixture::SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    ExtremeRegistryFixture::SavedKey savedSharedRoot(L"Software\\OpenShell\\OpenShell");
    PrepareFixtures();
    ParkedPointer parkedPointer;
    std::vector<Scenario> scenarios;
    for (int theme=0;theme<3;theme++)
        for (int style=0;style<3;style++)
            scenarios.push_back({L"menu-"+std::to_wstring(theme+1)+L"-layout-"+std::to_wstring(style+1)+L"-96dpi",theme,0,style,96});
    scenarios.push_back({L"foundry-win7-120dpi",1,0,2,120});
    scenarios.push_back({L"foundry-win7-144dpi",1,0,2,144});
    scenarios.push_back({L"foundry-win7-168dpi",1,0,2,168});
    scenarios.push_back({L"foundry-win7-192dpi",1,0,2,192});
    scenarios.push_back({L"workshop-olive",0,1,1,96});
    scenarios.push_back({L"foundry-patina",1,1,2,96});
    scenarios.push_back({L"slate-dusk",2,2,2,96});
    scenarios.push_back({L"workshop-oxblood",0,2,1,96});
    scenarios.push_back({L"foundry-graphite",1,2,2,96});
    scenarios.push_back({L"slate-stone",2,1,2,96});
    scenarios.push_back({L"slate-large-type-roomy",2,0,2,96,L"-nohook",false,false,2,2});
    scenarios.push_back({L"native-long-unicode-submenu",1,0,1,96,L"-nohook",false,false,-1,-1,L"Typography"});
    scenarios.push_back({L"native-disabled-empty-submenu",1,0,1,96,L"-nohook",false,false,-1,-1,L"Empty category"});
    scenarios.push_back({L"native-evaluator-workbench",0,0,2,96,L"",true});
    scenarios.push_back({L"native-menu-settings",0,0,2,96,L"-testsettings"});
    scenarios.push_back({L"native-skin-options",1,0,2,96,L"-testskin"});
    scenarios.push_back({L"native-workspace-presets",0,0,2,96,L"-testworkspace"});
    scenarios.push_back({L"native-explorer-settings",0,0,2,96,L"--explorer-settings",true});
    scenarios.push_back({L"native-search-resource",1,0,2,96,L"-nohook",false,true});
    std::ostringstream captures,failures;
    int captured=0,failed=0;
    for (const auto &scenario:scenarios)
    {
        Child child;
        std::string error;
        HWND window=NULL;
        int width=0,height=0;
        DWORD startup=0,gdi=0,users=0,windowDpi=96,exitCode=0;
        MenuWindows cascade={0,{}};
        DWORD emptyAccessibleState=0;
        std::wstring adversePath,selectedItem;
        try
        {
            Configure(scenario.theme,scenario.variation,scenario.style,scenario.dpi,scenario.density,scenario.type);
            ULONGLONG begin=GetTickCount64();
            child=Launch(g_Directory/(scenario.evaluator?L"ExtremeEvaluator.exe":L"StartMenu.exe"),scenario.arguments);
            window=WaitWindow(child,scenario.arguments==L"-nohook"?L"OpenShell.CMenuContainer":
                (scenario.arguments.empty()?L"OpenShellExtreme.Evaluator":L"#32770"));
            Require(window!=NULL,"Native window did not become visible before deadline.");
            startup=static_cast<DWORD>(GetTickCount64()-begin);
            Sleep(500);
            if (scenario.search)
            {
                HWND edit=ExtremeSearchRegression::WaitForSearchEdit(child,window);
                Require(SendMessageW(edit,WM_SETTEXT,0,reinterpret_cast<LPARAM>(L"Resource"))!=0,"Cannot set native search query.");
                Sleep(1800);
            }
            if (scenario.variation>0 && !scenario.evaluator && !scenario.search)
            {
                Require(ExtremeSearchRegression::WaitForFocused(child,L"Audio Bench"),"Cannot focus native fixture for colourway comparison.");
                selectedItem=L"Audio Bench";
            }
            if (scenario.submenu)
            {
                OpenNativeItem(child,L"Programs");
                window=OpenNativeItem(child,scenario.submenu);
                cascade.process=child.pid;
                EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&cascade));
                Require(cascade.windows.size()>=3,"Native submenu cascade did not open completely.");
                if(wcscmp(scenario.submenu,L"Empty category")==0)
                    emptyAccessibleState=RequireUnavailableNativeEntry(child,window);
            }
            EnumWindows(DismissTooltip,child.pid);
            windowDpi=GetDpiForWindow(window);
            gdi=GetGuiResources(child.process,GR_GDIOBJECTS);
            users=GetGuiResources(child.process,GR_USEROBJECTS);
            std::string captureFailure;
            if (!CaptureWindow(window,output/(scenario.name+L".png"),width,height,captureFailure,scenario.submenu?&cascade.windows:NULL))
                throw std::runtime_error(captureFailure);
        }
        catch (const std::exception &exception) { error=exception.what(); }
        if (!error.empty() && child.process)
        {
            MenuWindows adverse={child.pid,{}};
            EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&adverse));
            if (!adverse.windows.empty())
            {
                int adverseWidth=0,adverseHeight=0;
                std::string captureError;
                std::wstring path=scenario.name+L"-adverse.png";
                if(CaptureWindow(adverse.windows.front(),output/path,adverseWidth,adverseHeight,captureError,&adverse.windows))
                    adversePath=path;
            }
        }
        if (child.process)
        {
            GetExitCodeProcess(child.process,&exitCode);
            if (!CloseChild(child) && error.empty()) error="Child required forced retirement after WM_CLOSE deadline.";
        }
        if (error.empty())
        {
            if (captured++) captures<<',';
            captures<<"{\"path\":"<<ExtremeEvidence::Quote((scenario.name+L".png").c_str())
                <<",\"scenario\":"<<ExtremeEvidence::Quote(scenario.name.c_str())
                <<",\"kind\":\"native-window\",\"method\":\"screen BitBlt of visible process-owned native window(s)\","
                <<"\"windowCount\":"<<(scenario.submenu?cascade.windows.size():1)<<",\"width\":"<<width<<",\"height\":"<<height<<",\"dpi\":"<<scenario.dpi<<",\"windowsDpi\":"<<windowDpi
                <<",\"theme\":"<<ExtremeEvidence::Quote(kThemes[scenario.theme])<<",\"style\":"<<scenario.style
                <<",\"colorway\":"<<ExtremeEvidence::Quote(kVariations[scenario.theme][scenario.variation])
                <<",\"menuDensity\":"<<(scenario.density<0?(scenario.theme==2?1:0):scenario.density)
                <<",\"menuTextSizePt\":"<<(scenario.type==2?12:(scenario.type==0 || (scenario.type<0 && scenario.theme==0)?9:10))
                <<",\"selectedFixture\":"<<ExtremeEvidence::Quote(selectedItem.c_str())
                <<",\"emptyAccessibleState\":"<<emptyAccessibleState
                <<",\"submenuInput\":"<<ExtremeEvidence::Quote(scenario.submenu?"MSAA focus then posted forward key":"none")
                <<",\"positionedForCapture\":true,\"captureBounds\":\"DWM visible frame where available; physical pixels; GetWindowRect fallback\""
                <<",\"captureBackdrop\":"<<ExtremeEvidence::Quote(ExtremeCaptureBackdrop::Description())
                <<",\"captureBackdropColor\":"<<ExtremeEvidence::Quote(ExtremeCaptureBackdrop::Color())
                <<",\"backdropTargetGeometryUnchanged\":true,\"backdropForegroundUnchanged\":true,\"backdropDestroyed\":true"
                <<",\"startupMilliseconds\":"<<startup<<",\"gdiObjects\":"<<gdi<<",\"userObjects\":"<<users<<"}";
        }
        else
        {
            if (failed++) failures<<',';
            failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(scenario.name.c_str())<<",\"reason\":"<<ExtremeEvidence::Quote(error)
                <<",\"processExitCodeBeforeRetirement\":"<<exitCode<<",\"adverseCapture\":"<<ExtremeEvidence::Quote(adversePath.c_str())<<"}";
        }
    }
    bool restored=savedMenu.Restore();
    restored=savedMenuRoot.Restore() && restored;
    restored=savedExplorer.Restore() && restored;
    restored=savedExplorerRoot.Restore() && restored;
    restored=savedShared.Restore() && restored;
    restored=savedSharedRoot.Restore() && restored;
    if(!restored)
    {
        if(failed++) failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Disposable capture settings values could not be restored.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"fixtureValuesRestored\":"<<(restored?"true":"false")
        <<",\"qualification\":\"automated native Windows runner capture; physical shell qualification pending\","
        <<"\"dpiMechanism\":\"Open-Shell OverrideDPI; not a change to Windows display scaling\","
        <<"\"expectedCaptures\":"<<scenarios.size()<<",\"captures\":["<<captures.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write((output/L"capture-report.json").c_str(),report.str()),"Cannot save capture report.");
    return failed?1:0;
}

enum ControlId
{
    ID_THEME=101,ID_VARIATION,ID_STYLE,ID_DPI,ID_DENSITY,ID_TYPE,
    ID_APPLY=201,ID_SETTINGS,ID_EXPLORER,ID_CAPTURE,ID_PROBE,ID_REOPEN,ID_EVIDENCE,ID_STATUS,ID_TITLE,ID_DESCRIPTION
};

static constexpr UINT kWorkbenchRelayout=WM_APP+73;
struct Control { HWND window; int id,x,y,width,height; bool title=false; };
static std::vector<Control> g_Controls;

static void SetStatus(const std::wstring &message)
{
    if(g_Window)
    {
        SetWindowTextW(GetDlgItem(g_Window,ID_STATUS),message.c_str());
        PostMessageW(g_Window,kWorkbenchRelayout,0,0);
    }
}

static HWND AddControl(const wchar_t *type,const wchar_t *text,DWORD style,int id,int x,int y,int width,int height,bool title=false)
{
    if (_wcsicmp(type,L"BUTTON")==0) style|=BS_NOTIFY|BS_MULTILINE;
    if (_wcsicmp(type,L"STATIC")==0) style|=SS_NOPREFIX;
    HWND window=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,x,y,width,height,g_Window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),g_Instance,NULL);
    Require(window!=NULL,"Cannot create native workbench control.");
    g_Controls.push_back({window,id,x,y,width,height,title});
    return window;
}

static int Selection(int id)
{
    LRESULT value=SendDlgItemMessageW(g_Window,id,CB_GETCURSEL,0,0);
    return value==CB_ERR?0:static_cast<int>(value);
}

static void FillCombo(int id,const std::vector<std::wstring> &items,int selection)
{
    HWND combo=GetDlgItem(g_Window,id);
    SendMessageW(combo,CB_RESETCONTENT,0,0);
    for (const auto &item:items) SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(item.c_str()));
    SendMessageW(combo,CB_SETCURSEL,selection,0);
}

#include "ExtremeWorkbenchLayout.h"

static void ApplySelection()
{
    Configure(Selection(ID_THEME),Selection(ID_VARIATION),Selection(ID_STYLE),kDpis[Selection(ID_DPI)],Selection(ID_DENSITY),Selection(ID_TYPE));
}

static std::wstring EvidenceDirectory()
{
    wchar_t path[32768]={};
    DWORD length=GetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_EVIDENCE",path,_countof(path));
    if (length && length<_countof(path)) return path;
    GetTempPathW(_countof(path),path);
    return (fs::path(path)/L"OpenShellExtreme"/L"Evidence").wstring();
}

static LRESULT CALLBACK WindowProcedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    try
    {
        switch (message)
        {
        case WM_CREATE:
        {
            g_Window=window;
            AddControl(L"STATIC",L"OPEN-SHELL EXTREME",0,ID_TITLE,24,20,850,40,true);
            AddControl(L"STATIC",L"Desktop interface laboratory  /  disposable Windows session",0,ID_DESCRIPTION,24,65,850,26);
            const wchar_t *labels[]={L"Theme family",L"Colourway",L"Menu layout",L"Menu DPI override",L"Spacing",L"Text size"};
            int ids[]={ID_THEME,ID_VARIATION,ID_STYLE,ID_DPI,ID_DENSITY,ID_TYPE};
            for (int i=0;i<6;i++)
            {
                int x=24+(i%3)*292,y=110+(i/3)*76;
                AddControl(L"STATIC",labels[i],0,500+i,x,y,270,22);
                AddControl(L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,ids[i],x,y+24,270,260);
            }
            FillCombo(ID_THEME,{kThemes[0],kThemes[1],kThemes[2]},0);
            FillCombo(ID_VARIATION,{kVariations[0][0],kVariations[0][1],kVariations[0][2]},0);
            FillCombo(ID_STYLE,{kStyles[0],kStyles[1],kStyles[2]},2);
            FillCombo(ID_DPI,{L"Use this display",L"96 / 100%",L"120 / 125%",L"144 / 150%",L"168 / 175%",L"192 / 200%",L"216 / 225%",L"240 / 250%"},0);
            FillCombo(ID_DENSITY,{L"Compact",L"Comfortable",L"Touch"},0);
            FillCombo(ID_TYPE,{L"9 pt",L"10 pt",L"12 pt"},0);
            AddControl(L"BUTTON",L"Apply selection and open menu",WS_TABSTOP|BS_DEFPUSHBUTTON,ID_APPLY,24,280,270,38);
            AddControl(L"BUTTON",L"All menu settings",WS_TABSTOP,ID_SETTINGS,316,280,270,38);
            AddControl(L"BUTTON",L"Explorer settings",WS_TABSTOP,ID_EXPLORER,608,280,270,38);
            AddControl(L"BUTTON",L"Capture comparison set",WS_TABSTOP,ID_CAPTURE,24,332,270,38);
            AddControl(L"BUTTON",L"Validate compiled skins",WS_TABSTOP,ID_PROBE,316,332,270,38);
            AddControl(L"BUTTON",L"Reopen current menu",WS_TABSTOP,ID_REOPEN,608,332,270,38);
            AddControl(L"STATIC",L"Ready. Choose a family and layout, then open the real native menu.\r\nThe fixture shortcuts open harmless sample dialogs. Changes stay in this disposable Windows session.",SS_LEFT,ID_STATUS,24,398,854,70);
            AddControl(L"BUTTON",L"Open evidence folder",WS_TABSTOP,ID_EVIDENCE,24,484,270,32);
            AddControl(L"STATIC",L"Menu DPI override exercises skin scaling. Real mixed-monitor DPI, Explorer hooks and login recovery require separate physical qualification.",SS_LEFT,520,316,480,560,52);
            Layout(GetDpiForWindow(window));
            SetTimer(window,1,500,NULL);
            return 0;
        }
        case WM_COMMAND:
        {
            int id=LOWORD(wParam);
            if ((id>=ID_THEME && id<=ID_TYPE && HIWORD(wParam)==CBN_SETFOCUS)
                || (id>=ID_APPLY && id<=ID_EVIDENCE && HIWORD(wParam)==BN_SETFOCUS))
            {
                ExtremeWorkbenchLayout::EnsureFocusVisible();
                return 0;
            }
            if (id==ID_THEME && HIWORD(wParam)==CBN_SELCHANGE)
            {
                int theme=Selection(ID_THEME);
                FillCombo(ID_VARIATION,{kVariations[theme][0],kVariations[theme][1],kVariations[theme][2]},0);
                SendDlgItemMessageW(window,ID_DENSITY,CB_SETCURSEL,theme==2?1:0,0);
                SendDlgItemMessageW(window,ID_TYPE,CB_SETCURSEL,theme==0?0:1,0);
                return 0;
            }
            if (HIWORD(wParam)!=BN_CLICKED) break;
            if (id==ID_EVIDENCE)
            {
                fs::create_directories(g_Evidence);
                ShellExecuteW(window,L"open",g_Evidence.c_str(),NULL,NULL,SW_SHOWNORMAL);
                return 0;
            }
            if (id<ID_APPLY || id>ID_REOPEN) break;
            CloseChild(g_Child);
            if (id==ID_APPLY || id==ID_SETTINGS || id==ID_EXPLORER)
            {
                if (id==ID_APPLY) ApplySelection();
                if (id==ID_EXPLORER) g_Child=Launch(g_Directory/L"ExtremeEvaluator.exe",L"--explorer-settings");
                else g_Child=Launch(g_Directory/L"StartMenu.exe",id==ID_APPLY?L"-nohook":L"-testsettings");
                SetStatus(L"Esc closes the menu popup. Use Reopen current menu to open it again.\r\nCancel discards unsaved settings. Close this workbench when finished.");
            }
            else if (id==ID_REOPEN)
            {
                g_Child=Launch(g_Directory/L"StartMenu.exe",L"-nohook");
                SetStatus(L"Opened your saved menu settings. Esc closes this popup.\r\nUse Reopen current menu to open it again, or close the workbench when finished.");
            }
            else if (id==ID_CAPTURE)
            {
                fs::create_directories(g_Evidence);
                g_Child=Launch(g_Directory/L"ExtremeEvaluator.exe",L"--capture-matrix "+QuoteArgument(g_Evidence.wstring()));
                SetStatus(L"Capturing real native windows. Please leave this desktop visible while the comparison runs.\r\nThe report records failures and clipped windows; it does not certify physical shell integration.");
            }
            else if (id==ID_PROBE)
            {
                fs::create_directories(g_Evidence);
                g_Child=Launch(g_Directory/L"ExtremeEvaluator.exe",L"--probe-skins "+QuoteArgument((g_Evidence/L"skin-probe.json").wstring()));
                SetStatus(L"Loading compiled skin resources through the native parser across layouts and DPI values.");
            }
            return 0;
        }
        case WM_TIMER:
            if (g_Child.process && WaitForSingleObject(g_Child.process,0)==WAIT_OBJECT_0)
            {
                DWORD code=0;GetExitCodeProcess(g_Child.process,&code);
                CloseChild(g_Child);
                SetStatus(code==0?L"Native session finished. Evidence, when requested, is available in the evidence folder.\r\nReopen the menu or continue editing its settings.":L"The native session reported a failure. Open the evidence folder for the retained report.\r\nThis build remains experimental; the failed result is not a physical qualification pass.");
            }
            return 0;
        case WM_SIZE:
        case kWorkbenchRelayout:
            if (message!=WM_SIZE || wParam!=SIZE_MINIMIZED) Layout(g_Dpi);
            return 0;
        case WM_VSCROLL:
            ExtremeWorkbenchLayout::VerticalScroll(wParam);
            return 0;
        case WM_MOUSEWHEEL:
            ExtremeWorkbenchLayout::Wheel(wParam);
            return 0;
        case WM_SETFOCUS:
        {
            HWND focus=ExtremeWorkbenchLayout::state.lastFocus;
            if (!focus || !IsChild(window,focus)) focus=GetDlgItem(window,ID_THEME);
            if (focus) SetFocus(focus);
            ExtremeWorkbenchLayout::EnsureFocusVisible();
            return 0;
        }
        case WM_NEXTDLGCTL:
        {
            HWND focus=lParam?reinterpret_cast<HWND>(wParam):GetNextDlgTabItem(window,GetFocus(),wParam!=0);
            if (focus && IsChild(window,focus) && IsWindowEnabled(focus))
            {
                SetFocus(focus);
                ExtremeWorkbenchLayout::EnsureFocusVisible();
            }
            return 0;
        }
        case WM_DPICHANGED:
        {
            RECT suggested=*reinterpret_cast<RECT*>(lParam);
            Layout(HIWORD(wParam));
            ExtremeWorkbenchLayout::ClampToWorkArea(window,suggested);
            SetWindowPos(window,NULL,suggested.left,suggested.top,suggested.right-suggested.left,
                suggested.bottom-suggested.top,SWP_NOACTIVATE|SWP_NOZORDER);
            Layout(HIWORD(wParam));
            return 0;
        }
        case WM_GETMINMAXINFO:
            ExtremeWorkbenchLayout::MinimumTrackSize(window,reinterpret_cast<MINMAXINFO*>(lParam));
            return 0;
        case WM_DESTROY:
            KillTimer(window,1);
            CloseChild(g_Child);
            PostQuitMessage(0);
            return 0;
        }
    }
    catch(const std::exception &error)
    {
        if (message==WM_CREATE) return -1;
        std::string text=error.what();
        std::wstring wide(text.begin(),text.end());
        SetStatus(L"Evaluator operation failed: "+wide+L"\r\nNo active shell component was replaced.");
        return 0;
    }
    return DefWindowProcW(window,message,wParam,lParam);
}

static int RunWorkbench(int show)
{
    PrepareFixtures();
    Configure(0,0,2,0);
    WNDCLASSEXW type={sizeof(type)};
    type.lpfnWndProc=WindowProcedure;type.hInstance=g_Instance;
    type.hCursor=LoadCursorW(NULL,IDC_ARROW);type.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    type.lpszClassName=L"OpenShellExtreme.Evaluator";
    Require(RegisterClassExW(&type)!=0,"Cannot register evaluator window.");
    HWND window=CreateWindowExW(0,type.lpszClassName,L"Open-Shell Extreme — native desktop evaluator",
        WS_OVERLAPPEDWINDOW|WS_VSCROLL,CW_USEDEFAULT,CW_USEDEFAULT,930,610,NULL,NULL,g_Instance,NULL);
    Require(window!=NULL,"Cannot create evaluator window.");
    UINT dpi=GetDpiForWindow(window);
    RECT initial={};GetWindowRect(window,&initial);
    initial.right=initial.left+MulDiv(930,dpi,96);initial.bottom=initial.top+MulDiv(610,dpi,96);
    ExtremeWorkbenchLayout::ClampToWorkArea(window,initial);
    SetWindowPos(window,NULL,initial.left,initial.top,initial.right-initial.left,initial.bottom-initial.top,SWP_NOZORDER);
    ShowWindow(window,show);
    UpdateWindow(window);
    MSG message={};
    while(GetMessageW(&message,NULL,0,0)>0)
    {
        if (IsDialogMessageW(window,&message)) ExtremeWorkbenchLayout::EnsureFocusVisible();
        else { TranslateMessage(&message);DispatchMessageW(&message); }
    }
    return static_cast<int>(message.wParam);
}

#include "ExtremeWorkbenchRegression.h"

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show)
{
    int argc=0;
    wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if (!argv) return 3;
    std::vector<std::wstring> args;
    for(int i=1;i<argc;i++) args.push_back(argv[i]);
    LocalFree(argv);
    // This branch deliberately precedes COM, settings, files and module loading.
    if (args.size()==1 && args[0]==L"--guard-probe")
        return ExtremeEvaluation::IsDisposableMachine()?0:2;
    if (!ExtremeEvaluation::IsDisposableMachine())
    {
        MessageBoxW(NULL,L"Open Evaluate.cmd to use this build in Windows Sandbox.\n\nThe evaluator is restricted to disposable Windows Sandbox or GitHub-hosted Windows CI sessions. It will not install or replace your active Start menu.",
            L"Open-Shell Extreme evaluator",MB_OK|MB_ICONINFORMATION);
        return 2;
    }
    // Only this process and its children receive the handshake. No persistent
    // user/machine environment or production setting is changed.
    if (!SetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_DISPOSABLE_SESSION",L"1")) return 3;
    wchar_t path[32768]={};
    DWORD length=GetModuleFileNameW(NULL,path,_countof(path));
    if (!length || length>=_countof(path)) return 3;
    g_Directory=fs::path(path).parent_path();g_Instance=instance;
    g_Evidence=EvidenceDirectory();
    SetCurrentDirectoryW(g_Directory.c_str());
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    HRESULT com=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    if(FAILED(com)) return 3;
    INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_STANDARD_CLASSES|ICC_TAB_CLASSES|ICC_WIN95_CLASSES};
    InitCommonControlsEx(&controls);
    Gdiplus::GdiplusStartupInput startup;
    if (Gdiplus::GdiplusStartup(&g_GdiToken,&startup,NULL)!=Gdiplus::Ok) { CoUninitialize();return 3; }
    int code=0;
    try
    {
        if(args.empty()) code=RunWorkbench(show);
        else if(args.size()==2 && args[0]==L"--probe-skins") code=ProbeSkins(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--capture-matrix") code=CaptureMatrix(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--search-regression") code=RunSearchRegression(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--preset-regression") code=RunPresetRegression(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--workbench-regression") code=RunWorkbenchRegression(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--explorer-regression") code=RunExplorerRegression(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--accessibility-regression") code=RunAccessibilityRegression(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--split-regression") code=RunSplitRegression(fs::path(args[1]));
        else if(args.size()==2 && args[0]==L"--command-handle-regression") code=RunCommandHandleRegression(fs::path(args[1]));
        else if(args.size()==3 && args[0]==L"--explorer-fixture-case") code=RunExplorerFixtureCase(args[1],fs::path(args[2]));
        else if(args.size()==3 && args[0]==L"--fixture-sentinel") code=WriteSearchFixtureSentinel(args[1].c_str(),fs::path(args[2]));
        else if(args.size()==1 && args[0]==L"--explorer-settings") code=ExplorerSettings();
        else if(args.size()==2 && args[0]==L"--fixture")
            MessageBoxW(NULL,(L"Native shortcut activation succeeded.\n\n"+args[1]+L"\n\nThis is a harmless evaluator fixture.").c_str(),L"Open-Shell fixture",MB_OK);
        else code=2;
    }
    catch (const std::exception &error)
    {
        fs::create_directories(g_Evidence);
        ExtremeEvidence::Write((g_Evidence/L"evaluator-failure.json").c_str(),
            "{\"sourceCommit\":"+ExtremeEvidence::Quote(EXTREME_SOURCE_ID)+",\"error\":"+ExtremeEvidence::Quote(error.what())+"}");
        code=1;
    }
    CloseChild(g_Child);
    if(g_Font) DeleteObject(g_Font);
    if(g_TitleFont) DeleteObject(g_TitleFont);
    Gdiplus::GdiplusShutdown(g_GdiToken);
    CoUninitialize();
    return code;
}
