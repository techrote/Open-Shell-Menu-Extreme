#include "ExtremeCommandLifetimeTrace.h"
// UXUI-Extreme: actual split-menu interaction and screen evidence in a disposable evaluator.
// Include after the native launch/capture/menu helpers. No renderer or shell hooks.
// SPDX-License-Identifier: MIT
#pragma once

namespace ExtremeSplitRegression
{
static const wchar_t *kSplit=L"Split fixture";
static const wchar_t *kReference=L"Reference folder";

static DWORD RequireOwned(const Child &child,HWND window)
{
    DWORD process=0;
    DWORD thread=GetWindowThreadProcessId(window,&process);
    Require(thread && process==child.pid && IsWindowVisible(window)
        && WaitForSingleObject(child.process,0)==WAIT_TIMEOUT,"Split probe lost its exact native child window.");
    return thread;
}


struct HiddenHostQuery { DWORD pid; HWND window=NULL; int count=0; };
static BOOL CALLBACK FindHiddenHostEnum(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<HiddenHostQuery*>(parameter);
    DWORD pid=0;GetWindowThreadProcessId(window,&pid);
    wchar_t name[128]={};
    if(pid!=query.pid || IsWindowVisible(window)
        || !GetClassNameW(window,name,_countof(name))
        || wcscmp(name,L"OpenShellMenu.CStartHookWindow")!=0)return TRUE;
    query.window=window;++query.count;
    return TRUE;
}
static HWND HiddenHost(const Child &child)
{
    Require(WaitForSingleObject(child.process,0)==WAIT_TIMEOUT,"Evaluator-owned native host exited.");
    HiddenHostQuery query={child.pid};
    EnumWindows(FindHiddenHostEnum,reinterpret_cast<LPARAM>(&query));
    Require(query.count==1 && query.window,"Exact child did not expose one hidden session host.");
    return query.window;
}
static bool ProbeHiddenHost(const Child &child,HWND hidden)
{
    const UINT taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    Require(taskbar!=0,"Cannot identify native taskbar notification.");
    struct Probe { UINT message;WPARAM value;LPARAM parameter; };
    const Probe probes[]={{taskbar,0,0},{WM_TIMER,1,0},{WM_USER+10,0x5a31,0x5a32},{WM_CLEAR,0,0}};
    for(const auto &probe:probes)
    {
        Require(HiddenHost(child)==hidden,"Native hidden host identity changed.");
        DWORD_PTR result=0;
        ExtremeCommandLifetime::Write("evaluator-hidden-probe",child.pid,probe.message);
        Require(SendMessageTimeoutW(hidden,probe.message,probe.value,probe.parameter,
            SMTO_ABORTIFHUNG|SMTO_BLOCK,3000,&result)!=0,"Hidden native host did not acknowledge its bounded message probe.");
    }
    return HiddenHost(child)==hidden;
}

// Diagnostic-only fault injection. The clean product contains no environment switch.
struct HiddenCreationFailureEnvironment
{
    std::wstring previous;
    bool present=false,restored=false;
    HiddenCreationFailureEnvironment()
    {
        SetLastError(ERROR_SUCCESS);
        DWORD size=GetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_FORCE_HIDDEN_CREATE_FAILURE",NULL,0);
        DWORD error=GetLastError();
        Require(size>0 || error==ERROR_SUCCESS || error==ERROR_ENVVAR_NOT_FOUND,"Cannot snapshot diagnostic environment.");
        present=size>0 || error==ERROR_SUCCESS;
        if(size)
        {
            previous.resize(size);
            DWORD read=GetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_FORCE_HIDDEN_CREATE_FAILURE",previous.data(),size);
            Require(read<size,"Diagnostic environment changed while being read.");
            previous.resize(read);
        }
        Require(SetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_FORCE_HIDDEN_CREATE_FAILURE",L"1")!=FALSE,
            "Cannot set bounded creation-failure probe.");
    }
    bool Restore()
    {
        restored=SetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_FORCE_HIDDEN_CREATE_FAILURE",
            present?previous.c_str():NULL)!=FALSE;
        return restored;
    }
    ~HiddenCreationFailureEnvironment() { if(!restored)Restore(); }
};
static bool ProbeHiddenCreationFailure(DWORD &exitCode,bool &retired,bool &environmentRestored)
{
    Child child;
    HiddenCreationFailureEnvironment environment;
    try
    {
        child=Launch(g_Directory/L"StartMenu.exe",L"-nohook");
        environmentRestored=environment.Restore();
        Require(environmentRestored,"Cannot restore diagnostic environment.");
        Require(WaitForSingleObject(child.process,10000)==WAIT_OBJECT_0,
            "Native hidden-window creation failure did not exit within ten seconds.");
        Require(GetExitCodeProcess(child.process,&exitCode)!=FALSE,"Cannot read creation-failure exit.");
        DWORD pid=child.pid;
        CloseHandle(child.process);CloseHandle(child.job);child={};
        retired=true;
        ExtremeCommandLifetime::Write("evaluator-create-failure-retired",pid,exitCode);
        return exitCode==3;
    }
    catch(...)
    {
        if(child.process)CloseChild(child);
        throw;
    }
}

struct Item
{
    RECT rect={};
    DWORD state=0;
};

static bool Inspect(HWND window,const wchar_t *expected,Item &result,bool select=false)
{
    struct Accessible
    {
        IAccessible *value=NULL;
        ~Accessible() { if(value)value->Release(); }
    } object;
    if(FAILED(AccessibleObjectFromWindow(window,OBJID_CLIENT,IID_IAccessible,
        reinterpret_cast<void**>(&object.value))) || !object.value) return false;
    long count=0;
    if(FAILED(object.value->get_accChildCount(&count)) || count<1 || count>2048) return false;
    for(long index=1;index<=count;index++)
    {
        VARIANT child={};child.vt=VT_I4;child.lVal=index;
        BSTR label=NULL;
        bool match=SUCCEEDED(object.value->get_accName(child,&label)) && label && wcscmp(label,expected)==0;
        if(label)SysFreeString(label);
        if(!match)continue;
        if(select && FAILED(object.value->accSelect(SELFLAG_TAKEFOCUS,child)))return false;
        VARIANT state={};
        HRESULT hr=object.value->get_accState(child,&state);
        bool valid=SUCCEEDED(hr) && state.vt==VT_I4;
        if(valid)result.state=static_cast<DWORD>(state.lVal);
        VariantClear(&state);
        long x=0,y=0,width=0,height=0;
        valid=valid && SUCCEEDED(object.value->accLocation(&x,&y,&width,&height,child));
        result.rect={x,y,x+width,y+height};
        return valid && width>60 && height>4
            && (result.state&(STATE_SYSTEM_INVISIBLE|STATE_SYSTEM_UNAVAILABLE))==0;
    }
    return false;
}

static Item WaitItem(const Child &child,HWND window,const wchar_t *name,bool select=false)
{
    ULONGLONG started=GetTickCount64();
    while(GetTickCount64()-started<10000)
    {
        RequireOwned(child,window);
        Item item;
        if(Inspect(window,name,item,select) && (!select || (item.state&STATE_SYSTEM_FOCUSED)))return item;
        Sleep(25);
    }
    throw std::runtime_error("Native split fixture did not expose its expected accessible item.");
}

static void PostKey(const Child &child,HWND window,UINT key)
{
    RequireOwned(child,window);
    LPARAM data=1|(static_cast<LPARAM>(MapVirtualKeyW(key,MAPVK_VK_TO_VSC))<<16);
    if(key==VK_LEFT || key==VK_RIGHT)data|=1L<<24;
    Require(PostMessageW(window,WM_KEYDOWN,key,data)!=FALSE,"Cannot post bounded native split navigation.");
    // Escape or Enter can destroy this window before key-up is queued.
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    if(process==child.pid && IsWindow(window))
        PostMessageW(window,WM_KEYUP,key,data|(1LL<<30)|(1LL<<31));
}

struct Pointer
{
    POINT original={};
    bool restored=false;
    Pointer() { Require(GetCursorPos(&original)!=FALSE,"Cannot save disposable pointer position.");Park(); }
    void Park()
    {
        Require(SetCursorPos(GetSystemMetrics(SM_XVIRTUALSCREEN)+GetSystemMetrics(SM_CXVIRTUALSCREEN)-1,
            GetSystemMetrics(SM_YVIRTUALSCREEN)+GetSystemMetrics(SM_CYVIRTUALSCREEN)-1)!=FALSE,
            "Cannot park disposable pointer.");
    }
    bool Restore()
    {
        POINT actual={};
        restored=SetCursorPos(original.x,original.y)!=FALSE && GetCursorPos(&actual)
            && actual.x==original.x && actual.y==original.y;
        return restored;
    }
    ~Pointer() { if(!restored)SetCursorPos(original.x,original.y); }
};

struct FreshDirectory
{
    fs::path path;
    bool created=false;
    ~FreshDirectory() { if(created)Remove(); }
    bool Remove()
    {
        try
        {
            if(!created)return true;
            if(ExtremeSearchRegression::ReadSmall(path/L"OWNER")!=std::string(EXTREME_SOURCE_ID)+"\n")return false;
            std::error_code error;
            fs::remove_all(path,error);
            if(error || fs::exists(path))return false;
            created=false;
            return true;
        }
        catch(...) { return false; }
    }
};

struct Pair
{
    COLORREF label=CLR_INVALID,arrow=CLR_INVALID;
    bool operator==(const Pair &other) const { return label==other.label && arrow==other.arrow; }
};

static Pair Sample(const Child &child,HWND window,const Item &item)
{
    RequireOwned(child,window);
    // Both probes are inside the row's top padding, away from text, icons and the
    // split divider. These read actual screen pixels; they do not paint or edit.
    bool rtl=(GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)!=0;
    POINT label={(item.rect.left+item.rect.right)/2,item.rect.top+1};
    POINT arrow={rtl?item.rect.left+3:item.rect.right-4,item.rect.top+1};
    for(POINT point:{label,arrow})
    {
        DWORD owner=0;
        GetWindowThreadProcessId(WindowFromPoint(point),&owner);
        Require(owner==child.pid,"Another window covers the native split sample.");
    }
    HDC screen=GetDC(NULL);
    Require(screen!=NULL,"Cannot read native split screen samples.");
    Pair pair={GetPixel(screen,label.x,label.y),GetPixel(screen,arrow.x,arrow.y)};
    ReleaseDC(NULL,screen);
    Require(pair.label!=CLR_INVALID && pair.arrow!=CLR_INVALID,"Native split screen sample was out of bounds.");
    return pair;
}

static Pair WaitHalf(const Child &child,HWND window,const RECT &expected,const Pair &normal,bool arrow)
{
    ULONGLONG started=GetTickCount64();
    while(GetTickCount64()-started<5000)
    {
        Item item=WaitItem(child,window,kSplit);
        Require(EqualRect(&expected,&item.rect)!=FALSE,"Split menu moved during half-state comparison.");
        if(item.state&STATE_SYSTEM_FOCUSED)
        {
            DwmFlush();
            Pair current=Sample(child,window,item);
            if(arrow?(current.label==normal.label && current.arrow!=normal.arrow)
                :(current.label!=normal.label && current.arrow==normal.arrow))return current;
        }
        Sleep(25);
    }
    throw std::runtime_error("Native split selection did not change only the intended half.");
}

struct PopupQuery { DWORD process;HWND window=NULL; };
static BOOL CALLBACK FindPopup(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<PopupQuery*>(parameter);
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    wchar_t name[80]={};GetClassNameW(window,name,_countof(name));
    if(process==query.process && IsWindowVisible(window) && wcscmp(name,L"#32768")==0)
    {
        query.window=window;return FALSE;
    }
    return TRUE;
}
static HWND Popup(DWORD process)
{
    PopupQuery query={process};
    EnumWindows(FindPopup,reinterpret_cast<LPARAM>(&query));
    return query.window;
}
static bool HasKeyboardFocus(const Child &child,HWND window)
{
    DWORD owner=0,foreground=0;
    DWORD thread=GetWindowThreadProcessId(window,&owner);
    GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
    GUITHREADINFO info={sizeof(info)};
    return owner==child.pid && foreground==child.pid && thread
        && GetGUIThreadInfo(thread,&info) && info.hwndFocus==window;
}
static void RequireForeground(const Child &child)
{
    DWORD process=0;GetWindowThreadProcessId(GetForegroundWindow(),&process);
    Require(process==child.pid,"Keyboard input refused because the native child is not foreground.");
}
static void KeyboardEscape(const Child &child)
{
    RequireForeground(child);
    INPUT input[2]={};
    input[0].type=input[1].type=INPUT_KEYBOARD;
    input[0].ki.wVk=input[1].ki.wVk=VK_ESCAPE;
    input[1].ki.dwFlags=KEYEVENTF_KEYUP;
    Require(SendInput(2,input,sizeof(INPUT))==2,"Native context-menu Escape input was not delivered.");
}

static void Capture(const Child &child,HWND window,const fs::path &output,const std::wstring &scenario,
    const wchar_t *state,std::ostringstream &captures,int &count,const std::vector<HWND> *cascade=NULL)
{
    RequireOwned(child,window);
    EnumWindows(DismissTooltip,child.pid);
    std::wstring file=scenario+L"-"+state+L".png";
    int width=0,height=0;
    std::string failure;
    const bool captured=CaptureWindow(window,output/file,width,height,failure,cascade);
    Require(captured,failure.c_str());
    if(count++)captures<<',';
    captures<<"{\"scenario\":"<<ExtremeEvidence::Quote(scenario.c_str())<<",\"state\":"<<ExtremeEvidence::Quote(state)
        <<",\"path\":"<<ExtremeEvidence::Quote(file.c_str())<<",\"width\":"<<width<<",\"height\":"<<height
        <<",\"windowCount\":"<<(cascade?cascade->size():1)
        <<",\"kind\":\"native-window\",\"method\":\"screen BitBlt of visible process-owned native window(s)\""
        <<",\"positionedForCapture\":true,\"captureBackdrop\":"<<ExtremeEvidence::Quote(ExtremeCaptureBackdrop::Description())
        <<",\"captureBackdropColor\":"<<ExtremeEvidence::Quote(ExtremeCaptureBackdrop::Color())
        <<",\"backdropTargetGeometryUnchanged\":true,\"backdropForegroundUnchanged\":true,\"backdropDestroyed\":true}";
}

struct Scenario { const wchar_t *name;int theme,style;bool gradient,system; };
static const Scenario kCases[]={
    {L"split-workshop-classic1-gradient",0,0,true,false},
    {L"split-foundry-classic2-gradient",1,1,true,false},
    {L"split-slate-win7-flat",2,2,false,false},
    {L"split-workshop-win7-system",0,2,true,true}
};

static void ConfigureFixture(const Scenario &scenario,const fs::path &directory,const fs::path &sentinel)
{
    g_Fixtures=directory/L"Fixtures";
    for(const wchar_t *folder:{L"Menu",L"Programs",L"Empty"})fs::create_directories(g_Fixtures/folder);
    for(const wchar_t *folder:{L"Alpha category",L"Beta category",L"Gamma category"})
        fs::create_directory(g_Fixtures/L"Programs"/folder);
    // Beta is exclusive to the split label command. Any other executable path
    // writes Alpha so a misrouted Enter cannot masquerade as the intended action.
    const fs::path otherSentinel=sentinel.parent_path()/L"alpha.json";
    ExtremeSearchRegression::Shortcut(g_Fixtures/L"Programs"/L"Harmless action.lnk",ExtremeSearchRegression::kAlpha,otherSentinel);
    for(const wchar_t *name:{L"Atlas reference",L"Keyboard reference",L"Layout reference"})
        ExtremeSearchRegression::Shortcut(g_Fixtures/L"Menu"/(std::wstring(name)+L".lnk"),ExtremeSearchRegression::kAlpha,otherSentinel);
    Configure(scenario.theme,0,scenario.style,96);
    RegistryKey settings(L"Software\\OpenShell\\StartMenu\\Settings");
    WriteDword(settings.key,L"MenuDelay",10000);
    WriteDword(settings.key,L"SplitMenuDelay",static_cast<DWORD>(-1));
    WriteDword(settings.key,L"EnableContextMenu",1);
    WriteDword(settings.key,L"EnableAccessibility",1);
    WriteDword(settings.key,L"OpenPrograms",0);
    const std::wstring command=QuoteArgument((g_Directory/L"ExtremeEvaluator.exe").wstring())+L" --fixture-sentinel "
        +QuoteArgument(ExtremeSearchRegression::kBeta)+L" "+QuoteArgument(sentinel.wstring());
    const std::wstring link=(g_Fixtures/L"Programs").wstring();
    std::wstring items;
    if(scenario.style==2)
    {
        items=L"Item1.Command="+command+L"\nItem1.Link="+link+L"\nItem1.Label="+kSplit
            +L"\nItem1.Settings=SPLIT,NOTRACK_RECENT\nItem2.Link="+link+L"\nItem2.Label="+kReference+L"\n";
    }
    else
    {
        items=scenario.style==1?L"Items=SplitFixture,SearchBoxItem,COLUMN_BREAK,ReferenceFolder\n":
            L"Items=SplitFixture,ReferenceFolder,SearchBoxItem\n";
        items+=L"SplitFixture.Command="+command+L"\nSplitFixture.Link="+link+L"\nSplitFixture.Label="+kSplit
            +L"\nSplitFixture.Settings=SPLIT,NOTRACK_RECENT\nReferenceFolder.Link="+link
            +L"\nReferenceFolder.Label="+kReference+L"\nSearchBoxItem.Command=search_box\n";
    }
    WriteMulti(settings.key,scenario.style==0?L"MenuItems1":scenario.style==1?L"MenuItems2":L"MenuItems7",items);
    std::wstring options=L"GRADIENTS="+std::wstring(scenario.gradient?L"1\n":L"0\n")
        +L"SYSTEM_COLORS="+(scenario.system?L"1\nTEXTURE=1\n":L"0\n");
    for(const wchar_t *suffix:{L"C1",L"C2",L"W7",L"A"})
        WriteMulti(settings.key,(std::wstring(L"SkinOptions")+suffix).c_str(),options);
}
}

static int RunSplitRegression(const fs::path &reportPath)
{
    using namespace ExtremeSplitRegression;
    Require(ExtremeEvaluation::IsDisposableMachine(),"Split regression requires a disposable environment.");
    Require(reportPath.is_absolute(),"Split report path must be absolute.");
    fs::create_directories(reportPath.parent_path());
    ExtremeRegistryFixture::SavedKey savedSettings(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremeRegistryFixture::SavedKey savedRoot(L"Software\\OpenShell\\StartMenu");
    ExtremeRegistryFixture::SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    ExtremeRegistryFixture::SavedKey savedSharedRoot(L"Software\\OpenShell\\OpenShell");
    Pointer pointer;
    FreshDirectory run;
    fs::create_directories(ExtremeSearchRegression::ProbeRoot());
    run.path=ExtremeSearchRegression::ProbeRoot()/(L"split-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    Require(fs::create_directory(run.path),"Split probe directory must be fresh.");
    run.created=true;
    Require(ExtremeEvidence::Write((run.path/L"OWNER").c_str(),std::string(EXTREME_SOURCE_ID)+"\n"),"Cannot own split probe directory.");
    const fs::path previousFixtures=g_Fixtures;
    std::ostringstream scenarios,captures,failures;
    int caseCount=0,captureCount=0,failureCount=0;
    for(const auto &scenario:kCases)
    {
        Child child;
        HWND window=NULL;
        std::string error;
        Pair normal,label,arrow;
        RECT comparisonRect={};
        bool normalObserved=false,labelFocused=false,arrowFocused=false,cascadeOpened=false,cascadeClosed=false;
        bool contextOpened=false,contextDismissed=false,defaultAction=false,childClosed=false;
        bool navigationClean=false,unrelatedAlpha=false;
        bool hiddenHostLocated=false,popupClosedForCommand=false,hostRetainedAfterCommand=false,shellMessagesAcknowledged=false;
        HWND hiddenHost=NULL;
        fs::path directory=run.path/scenario.name,sentinel=directory/L"beta.json",otherSentinel=directory/L"alpha.json";
        std::wstring adversePath;
        try
        {
            Require(fs::create_directory(directory),"Split scenario directory must be fresh.");
            Require(ExtremeEvidence::Write((directory/L"OWNER").c_str(),std::string(EXTREME_SOURCE_ID)+"\n"),"Cannot own split scenario.");
            ConfigureFixture(scenario,directory,sentinel);
            pointer.Park();
            child=Launch(g_Directory/L"StartMenu.exe",L"-nohook");
            window=WaitWindow(child,L"OpenShell.CMenuContainer");
            Require(window!=NULL,"Native split menu did not become visible.");
            WaitItem(child,window,kReference,true);
            Item item=WaitItem(child,window,kSplit);
            normalObserved=(item.state&(STATE_SYSTEM_FOCUSED|STATE_SYSTEM_EXPANDED))==0
                && (item.state&STATE_SYSTEM_HASPOPUP)!=0;
            Require(normalObserved,"Split fixture was not a normal unselected folder item.");
            // This first capture establishes final root position before any pixel
            // comparison or hover. Later root-only captures must keep that position.
            Capture(child,window,reportPath.parent_path(),scenario.name,L"normal",captures,captureCount);
            item=WaitItem(child,window,kSplit);
            comparisonRect=item.rect;
            normal=Sample(child,window,item);

            WaitItem(child,window,kSplit,true);
            label=WaitHalf(child,window,comparisonRect,normal,false);
            Capture(child,window,reportPath.parent_path(),scenario.name,L"label",captures,captureCount);
            item=WaitItem(child,window,kSplit);
            labelFocused=(item.state&STATE_SYSTEM_FOCUSED)!=0 && EqualRect(&comparisonRect,&item.rect)
                && Sample(child,window,item)==label;
            Require(labelFocused,"Label state changed while its native capture was taken.");

            bool rtl=(GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)!=0;
            POINT target={rtl?item.rect.left+5:item.rect.right-6,(item.rect.top+item.rect.bottom)/2};
            DWORD owner=0;GetWindowThreadProcessId(WindowFromPoint(target),&owner);
            Require(owner==child.pid,"Arrow hover target is not owned by the exact native menu.");
            Require(SetCursorPos(target.x,target.y)!=FALSE,"Cannot move pointer to native split arrow.");
            arrow=WaitHalf(child,window,comparisonRect,normal,true);
            Capture(child,window,reportPath.parent_path(),scenario.name,L"arrow",captures,captureCount);
            item=WaitItem(child,window,kSplit);
            POINT actual={};GetCursorPos(&actual);
            arrowFocused=(item.state&STATE_SYSTEM_FOCUSED)!=0 && EqualRect(&comparisonRect,&item.rect)
                && actual.x==target.x && actual.y==target.y && Sample(child,window,item)==arrow;
            Require(arrowFocused,"Arrow state changed while its native capture was taken.");

            pointer.Park();
            HWND submenu=OpenNativeItem(child,kSplit);
            MenuWindows cascade={child.pid,{}};
            EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&cascade));
            item=WaitItem(child,window,kSplit);
            cascadeOpened=cascade.windows.size()>=2 && (item.state&STATE_SYSTEM_EXPANDED)!=0;
            Require(cascadeOpened,"Forward key did not open the native split folder.");
            Require(!fs::exists(sentinel) && !fs::exists(otherSentinel),"Folder navigation executed a fixture command.");
            Capture(child,submenu,reportPath.parent_path(),scenario.name,L"cascade",captures,captureCount,&cascade.windows);
            PostKey(child,submenu,VK_ESCAPE);
            ULONGLONG started=GetTickCount64();
            while(GetTickCount64()-started<5000)
            {
                RequireOwned(child,window);
                Item current;
                if(!IsWindow(submenu) && Inspect(window,kSplit,current) && (current.state&STATE_SYSTEM_FOCUSED)
                    && !(current.state&STATE_SYSTEM_EXPANDED) && HasKeyboardFocus(child,window)) { cascadeClosed=true;break; }
                Sleep(25);
            }
            Require(cascadeClosed,"Escape did not close the native cascade and restore parent focus.");

            WaitItem(child,window,kSplit,true);
            Require(PostMessageW(window,WM_CONTEXTMENU,reinterpret_cast<WPARAM>(window),static_cast<LPARAM>(-1))!=FALSE,
                "Cannot post native keyboard context-menu request.");
            started=GetTickCount64();
            while(GetTickCount64()-started<5000)
            {
                RequireOwned(child,window);
                if(Popup(child.pid)) { contextOpened=true;break; }
                Sleep(25);
            }
            Require(contextOpened,"Keyboard context request did not expose an owned native popup.");
            KeyboardEscape(child);
            started=GetTickCount64();
            while(GetTickCount64()-started<5000)
            {
                RequireOwned(child,window);
                Item current;
                if(!Popup(child.pid) && Inspect(window,kSplit,current) && (current.state&STATE_SYSTEM_FOCUSED)
                    && HasKeyboardFocus(child,window))
                    { contextDismissed=true;break; }
                Sleep(25);
            }
            Require(contextDismissed,"Keyboard Escape did not dismiss native context menu and restore focus.");
            navigationClean=!fs::exists(sentinel) && !fs::exists(otherSentinel);
            Require(navigationClean,"Context-menu cancellation executed a fixture command.");

            WaitItem(child,window,kSplit,true);
            hiddenHost=HiddenHost(child);hiddenHostLocated=true;
            ExtremeCommandLifetime::Write("evaluator-post-enter",child.pid,caseCount+1);
            PostKey(child,window,VK_RETURN);
            bool diagnosticExitObserved=false;
            started=GetTickCount64();
            while(GetTickCount64()-started<10000)
            {
                if(!diagnosticExitObserved && WaitForSingleObject(child.process,0)==WAIT_OBJECT_0)
                {
                    diagnosticExitObserved=true;
                    DWORD exitCode=0;GetExitCodeProcess(child.process,&exitCode);
                    ExtremeCommandLifetime::Write("evaluator-observed-exit",child.pid,exitCode);
                    FILETIME created={},exited={},kernel={},user={};
                    if(GetProcessTimes(child.process,&created,&exited,&kernel,&user))
                    {
                        ULARGE_INTEGER time={};time.LowPart=exited.dwLowDateTime;time.HighPart=exited.dwHighDateTime;
                        ExtremeCommandLifetime::Write("evaluator-exit-filetime",child.pid,time.QuadPart);
                    }
                }
                if(fs::exists(otherSentinel))
                {
                    ExtremeCommandLifetime::Write("evaluator-alpha-observed",child.pid);
                    break;
                }
                if(ExtremeSearchRegression::ReadSmall(sentinel)==ExtremeSearchRegression::Observation(ExtremeSearchRegression::kBeta))
                {
                    ExtremeCommandLifetime::Write("evaluator-beta-observed",child.pid);
                    defaultAction=true;break;
                }
                Sleep(25);
            }
            ExtremeCommandLifetime::Write("evaluator-observation-complete",child.pid,defaultAction);
            Require(defaultAction,"Enter did not activate the exact source-bound harmless sentinel.");
            popupClosedForCommand=!IsWindow(window);
            hostRetainedAfterCommand=WaitForSingleObject(child.process,0)==WAIT_TIMEOUT && HiddenHost(child)==hiddenHost;
            Require(popupClosedForCommand && hostRetainedAfterCommand,"Plain Enter must close its popup while retaining the exact native session host.");
            shellMessagesAcknowledged=ProbeHiddenHost(child,hiddenHost);
            Require(shellMessagesAcknowledged,"Native session did not survive its hidden-window message probes.");
            ExtremeCommandLifetime::Write("evaluator-retained-host-qualified",child.pid);
        }
        catch(const std::exception &exception) { error=exception.what(); }
        if(child.process)
        {
            // A failed context-menu Escape may still leave a modal popup. This
            // owner-only cancellation is cleanup; it never counts as keyboard PASS.
            DWORD owner=0;GetWindowThreadProcessId(window,&owner);
            const bool alive=WaitForSingleObject(child.process,0)==WAIT_TIMEOUT;
            if(alive && owner==child.pid && window && IsWindow(window) && Popup(child.pid))
            {
                PostMessageW(window,WM_CANCELMODE,0,0);
                Sleep(100);
            }
            if(alive && !error.empty())
            {
                MenuWindows remaining={child.pid,{}};
                EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&remaining));
                if(!remaining.windows.empty())
                {
                    int width=0,height=0;std::string reason;
                    std::wstring file=std::wstring(scenario.name)+L"-adverse.png";
                    if(CaptureWindow(remaining.windows.front(),reportPath.parent_path()/file,width,height,reason,&remaining.windows))
                        adversePath=file;
                }
            }
            DWORD diagnosticPid=child.pid;
            ExtremeCommandLifetime::Write("evaluator-close-request",diagnosticPid);
            childClosed=CloseChild(child);
            ExtremeCommandLifetime::Write("evaluator-close-complete",diagnosticPid,childClosed);
            if(!childClosed && error.empty())error="The exact native split child did not retire cleanly.";
        }
        unrelatedAlpha=fs::exists(otherSentinel);
        if(unrelatedAlpha)
        {
            defaultAction=false;
            if(error.empty())error="An unrelated Alpha fixture was activated instead of only the split label.";
        }
        if(caseCount++)scenarios<<',';
        scenarios<<"{\"scenario\":"<<ExtremeEvidence::Quote(scenario.name)<<",\"theme\":"<<ExtremeEvidence::Quote(kThemes[scenario.theme])
            <<",\"style\":"<<scenario.style<<",\"dpi\":96,\"mode\":"<<ExtremeEvidence::Quote(scenario.system?"system-colours":scenario.gradient?"gradient":"flat")
            <<",\"normalObserved\":"<<(normalObserved?"true":"false")<<",\"labelFocused\":"<<(labelFocused?"true":"false")
            <<",\"arrowFocused\":"<<(arrowFocused?"true":"false")<<",\"cascadeOpened\":"<<(cascadeOpened?"true":"false")
            <<",\"cascadeClosed\":"<<(cascadeClosed?"true":"false")<<",\"contextOpened\":"<<(contextOpened?"true":"false")
            <<",\"contextDismissed\":"<<(contextDismissed?"true":"false")<<",\"defaultActionObserved\":"<<(defaultAction?"true":"false")
            <<",\"nativeChildClosed\":"<<(childClosed?"true":"false")
            <<",\"hiddenHostLocated\":"<<(hiddenHostLocated?"true":"false")
            <<",\"popupClosedForCommand\":"<<(popupClosedForCommand?"true":"false")
            <<",\"hostRetainedAfterCommand\":"<<(hostRetainedAfterCommand?"true":"false")
            <<",\"shellMessagesAcknowledged\":"<<(shellMessagesAcknowledged?"true":"false")
            <<",\"noSentinelsDuringNavigation\":"<<(navigationClean?"true":"false")
            <<",\"unrelatedAlphaActivated\":"<<(unrelatedAlpha?"true":"false")
            <<",\"comparisonRect\":["<<comparisonRect.left<<','<<comparisonRect.top<<','<<comparisonRect.right<<','<<comparisonRect.bottom<<']'
            <<",\"screenColorrefs\":{\"normal\":["<<normal.label<<','<<normal.arrow<<"],\"label\":["<<label.label<<','<<label.arrow
            <<"],\"arrow\":["<<arrow.label<<','<<arrow.arrow<<"]}"
            <<",\"adverseCapture\":"<<ExtremeEvidence::Quote(adversePath.c_str())<<",\"passed\":"<<(error.empty()?"true":"false")<<"}";
        if(!error.empty())
        {
            if(failureCount++)failures<<',';
            failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(scenario.name)<<",\"reason\":"<<ExtremeEvidence::Quote(error)<<"}";
        }
    }
    bool creationFailureChecked=false,creationFailureRetired=false,diagnosticEnvironmentRestored=false;
    DWORD creationFailureExitCode=STILL_ACTIVE;
    try
    {
        creationFailureChecked=ProbeHiddenCreationFailure(creationFailureExitCode,creationFailureRetired,diagnosticEnvironmentRestored);
        Require(creationFailureChecked && creationFailureRetired && diagnosticEnvironmentRestored,
            "Hidden-window creation failure did not cleanly reject the marked session.");
    }
    catch(const std::exception &exception)
    {
        if(failureCount++)failures<<',';
        failures<<"{\"scenario\":\"hidden-host-creation-failure\",\"reason\":"<<ExtremeEvidence::Quote(exception.what())<<"}";
    }
    g_Fixtures=previousFixtures;
    bool restored=savedSettings.Restore();
    restored=savedRoot.Restore() && restored;
    restored=savedShared.Restore() && restored;
    restored=savedSharedRoot.Restore() && restored;
    const bool removed=run.Remove(),pointerRestored=pointer.Restore();
    if(!restored || !removed || !pointerRestored)
    {
        if(failureCount++)failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Exact settings values, fresh fixture files, or pointer could not be restored.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"native no-hook menu, MSAA, Win32 navigation and screen pixels; not physical keyboard or shell qualification\""
        <<",\"contextInput\":\"WM_CONTEXTMENU(-1,-1); foreground-PID-verified SendInput Escape; no context verb selected\""
        <<",\"fixtureAction\":\"exclusive source-bound Beta split-label sentinel; other executable fixtures Alpha; immediate exit; no dialog or shutdown action\""
        <<",\"keyboardFocusMethod\":\"GetGUIThreadInfo hwndFocus equals the exact root menu; foreground PID also matches\""
        <<",\"hiddenHostCreationFailureChecked\":"<<(creationFailureChecked?"true":"false")
        <<",\"hiddenHostCreationFailureRetired\":"<<(creationFailureRetired?"true":"false")
        <<",\"hiddenHostCreationFailureExitCode\":"<<creationFailureExitCode
        <<",\"diagnosticEnvironmentRestored\":"<<(diagnosticEnvironmentRestored?"true":"false")
        <<",\"expectedScenarios\":4,\"expectedCaptures\":16,\"fixtureValuesRestored\":"<<(restored?"true":"false")
        <<",\"fixtureFilesRemoved\":"<<(removed?"true":"false")<<",\"pointerRestored\":"<<(pointerRestored?"true":"false")
        <<",\"scenarios\":["<<scenarios.str()<<"],\"captures\":["<<captures.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save native split report.");
    return failureCount?1:0;
}
