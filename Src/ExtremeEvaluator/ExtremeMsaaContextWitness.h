// Isolated diagnostic branch only. Never merge this probe into qualification.
// Observe actual default-action and keyboard-open COM contexts without changing
// either product activation path.
#pragma once
#include <cstdio>

namespace ExtremeMsaaWitness
{
struct TraceEnvironment
{
    std::wstring old;
    bool existed=false;
    explicit TraceEnvironment(const fs::path &path)
    {
        wchar_t buffer[32768]={};
        DWORD size=GetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_MSAA_CONTEXT_REPORT",buffer,_countof(buffer));
        existed=size>0 && size<_countof(buffer);
        if (existed) old=buffer;
        Require(SetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_MSAA_CONTEXT_REPORT",path.c_str())!=FALSE,
            "Cannot bind the process-local MSAA diagnostic report.");
    }
    ~TraceEnvironment()
    {
        SetEnvironmentVariableW(L"OPEN_SHELL_EXTREME_MSAA_CONTEXT_REPORT",existed?old.c_str():NULL);
    }
};

static std::string ReadTrace(const fs::path &path,int &count,bool &success)
{
    std::ifstream input(path,std::ios::binary);
    std::string line;
    std::ostringstream out;
    count=0;success=true;
    while (std::getline(input,line))
    {
        int submenu=0,context=0;
        unsigned long access=0,disconnect=0;
        if (sscanf_s(line.c_str(),"%d,%lu,%lu,%d",&submenu,&access,&disconnect,&context)!=4)
        {
            success=false;
            continue;
        }
        if (count++) out<<',';
        out<<"{\"submenu\":"<<(submenu?"true":"false")<<",\"accessHresult\":"<<access
            <<",\"disconnectHresult\":"<<disconnect<<",\"contextRelativeToRoot\":"<<context<<"}";
        success=success && access==S_OK && disconnect==S_OK && context==1;
    }
    if (!input.eof() || count<2) success=false;
    return out.str();
}

struct Accessible
{
    IAccessible *value=NULL;
    ~Accessible() { if (value) value->Release(); }
    Accessible()=default;
    Accessible(const Accessible &)=delete;
    Accessible &operator=(const Accessible &)=delete;
};

static void Property(std::ostringstream &out,HWND window,const wchar_t *property,const char *name,bool hresult)
{
    ULONG_PTR stored=reinterpret_cast<ULONG_PTR>(GetPropW(window,property));
    out<<",\""<<name<<"\":";
    if (!stored) out<<"null";
    else if (hresult) out<<static_cast<DWORD>(stored-1);
    else out<<stored;
}

static std::string Observe(HWND window,HWND root)
{
    Accessible accessible;
    HRESULT getHr=AccessibleObjectFromWindow(window,OBJID_CLIENT,IID_IAccessible,
        reinterpret_cast<void**>(&accessible.value));
    long count=-1;
    HRESULT countHr=accessible.value?accessible.value->get_accChildCount(&count):E_POINTER;
    BSTR name=NULL;
    VARIANT self={};self.vt=VT_I4;self.lVal=CHILDID_SELF;
    if (accessible.value) accessible.value->get_accName(self,&name);
    std::ostringstream out;
    out<<"{\"root\":"<<(window==root?"true":"false")
        <<",\"visible\":"<<(IsWindowVisible(window)?"true":"false")
        <<",\"accessibleObjectHresult\":"<<static_cast<DWORD>(getHr)
        <<",\"childCountHresult\":"<<static_cast<DWORD>(countHr)
        <<",\"childCount\":"<<count<<",\"name\":"<<ExtremeEvidence::Quote(name?name:L"");
    if (name) SysFreeString(name);
    Property(out,window,L"ExtremeWitness.CreateContext","createContextRelativeToRoot",false);
    Property(out,window,L"ExtremeWitness.CaptureUiContext","captureUiContextHresult",true);
    Property(out,window,L"ExtremeWitness.InitializeUiContext","initializeUiContextHresult",true);
    Property(out,window,L"ExtremeWitness.InitializeContext","initializeContextRelativeToRoot",false);
    Property(out,window,L"ExtremeWitness.CreateSwitcher","createSwitcherHresult",true);
    Property(out,window,L"ExtremeWitness.CreateCallback","createCallbackHresult",true);
    Property(out,window,L"ExtremeWitness.Marshal","marshalHresult",true);
    Property(out,window,L"ExtremeWitness.Unmarshal","unmarshalHresult",true);
    Property(out,window,L"ExtremeWitness.CallbackContext","callbackContextRelativeToRoot",false);
    Property(out,window,L"ExtremeWitness.HasAccessible","hasAccessibleEncoded",false);
    Property(out,window,L"ExtremeWitness.GetObjectContext","getObjectContextRelativeToRoot",false);
    Property(out,window,L"ExtremeWitness.GetObjectResult","getObjectResultLow32",true);
    out<<",\"entries\":[";
    bool first=true;
    if (accessible.value && count>0 && count<=2048)
        for (long index=1;index<=count;++index)
        {
            VARIANT child={};child.vt=VT_I4;child.lVal=index;
            BSTR label=NULL;
            if (SUCCEEDED(accessible.value->get_accName(child,&label)) && label)
            {
                if (!first) out<<',';
                first=false;
                out<<ExtremeEvidence::Quote(label);
            }
            if (label) SysFreeString(label);
        }
    out<<"]}";
    return out.str();
}

static long Programs(IAccessible *accessible)
{
    long count=0;
    if (FAILED(accessible->get_accChildCount(&count)) || count<=0 || count>2048) return 0;
    for (long index=1;index<=count;++index)
    {
        VARIANT child={};child.vt=VT_I4;child.lVal=index;
        BSTR label=NULL;
        bool match=SUCCEEDED(accessible->get_accName(child,&label)) && label
            && (_wcsicmp(label,L"Programs")==0 || _wcsicmp(label,L"All Programs")==0);
        if (label) SysFreeString(label);
        if (match) return index;
    }
    return 0;
}

static bool HasAccessibleChildren(HWND window)
{
    Accessible accessible;
    if (FAILED(AccessibleObjectFromWindow(window,OBJID_CLIENT,IID_IAccessible,
        reinterpret_cast<void**>(&accessible.value))) || !accessible.value) return false;
    long count=0;
    return SUCCEEDED(accessible.value->get_accChildCount(&count)) && count>0;
}
}

static int RunMsaaContextWitness(const fs::path &reportPath)
{
    using namespace ExtremeMsaaWitness;
    Require(ExtremeEvaluation::IsDisposableMachine(),"MSAA context witness requires a disposable machine.");
    Require(reportPath.is_absolute(),"MSAA witness report must be absolute.");
    fs::create_directories(reportPath.parent_path());
    ExtremePresetRegression::SavedKey settings(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremePresetRegression::SavedKey rootSettings(L"Software\\OpenShell\\StartMenu");
    ExtremePresetRegression::SavedKey shared(L"Software\\OpenShell\\OpenShell\\Settings");
    PrepareFixtures();
    std::ostringstream observations,failures;
    int scenarios=0,failed=0;
    for (int style=0;style<3;++style)
        for (int keyboard=0;keyboard<2;++keyboard)
        {
            std::wstring name=L"layout-"+std::to_wstring(style+1)+(keyboard?L"-posted-forward":L"-direct-msaa-default");
            Child child;
            HWND root=NULL;
            HRESULT actionHr=E_UNEXPECTED;
            bool focused=false,hasNewWindow=false,childAccessible=false,retired=false;
            std::string initial,windows,error;
            fs::path teardownPath=reportPath.parent_path()/(name+L"-teardown.csv");
            Require(!fs::exists(teardownPath),"MSAA teardown evidence must be fresh.");
            try
            {
                Configure(1,0,style,96);
                {
                    RegistryKey key(L"Software\\OpenShell\\StartMenu\\Settings");
                    WriteDword(key.key,L"ProgramsStyle",0);
                    WriteDword(key.key,L"OpenPrograms",0);
                    WriteDword(key.key,L"EnableAccessibility",1);
                }
                {
                    TraceEnvironment trace(teardownPath);
                child=Launch(g_Directory/L"StartMenu.exe",L"-nohook"); 
                }
                root=WaitWindow(child,L"OpenShell.CMenuContainer");
                Require(root!=NULL,"Actual native menu not visible.");
                initial=Observe(root,root);
                {
                    Accessible accessible;
                    Require(SUCCEEDED(AccessibleObjectFromWindow(root,OBJID_CLIENT,IID_IAccessible,
                        reinterpret_cast<void**>(&accessible.value))) && accessible.value,"Root MSAA missing.");
                    long index=Programs(accessible.value);
                    Require(index!=0,"Programs folder absent from actual root MSAA.");
                    VARIANT entry={};entry.vt=VT_I4;entry.lVal=index;
                    Require(SUCCEEDED(accessible.value->accSelect(SELFLAG_TAKEFOCUS,entry)),"MSAA selection failed.");
                    VARIANT state={};
                    if (SUCCEEDED(accessible.value->get_accState(entry,&state)) && state.vt==VT_I4)
                        focused=(state.lVal&STATE_SYSTEM_FOCUSED)!=0 && (state.lVal&STATE_SYSTEM_HASPOPUP)!=0
                            && (state.lVal&(STATE_SYSTEM_UNAVAILABLE|STATE_SYSTEM_INVISIBLE))==0;
                    VariantClear(&state);
                    Require(focused,"Selected Programs folder state is not actionable.");
                    if (!keyboard) actionHr=accessible.value->accDoDefaultAction(entry);
                }
                if (keyboard)
                {
                    UINT forward=(GetWindowLongPtrW(root,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)?VK_LEFT:VK_RIGHT;
                    actionHr=PostMessageW(root,WM_KEYDOWN,forward,0)?S_OK:HRESULT_FROM_WIN32(GetLastError());
                }
                Require(SUCCEEDED(actionHr),"Actual default action or posted forward failed.");
                MenuWindows query={child.pid,{}};
                ULONGLONG begin=GetTickCount64();
                while (GetTickCount64()-begin<10000)
                {
                    query.windows.clear();
                    EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&query));
                    for (HWND window:query.windows)
                        if (window!=root) hasNewWindow=true;
                    if (hasNewWindow) break;
                    Require(WaitForSingleObject(child.process,50)!=WAIT_OBJECT_0,"Native child exited during action.");
                }
                Sleep(400);
                query.windows.clear();
                EnumWindows(CollectMenuWindows,reinterpret_cast<LPARAM>(&query));
                std::ostringstream observed;
                bool first=true;
                for (HWND window:query.windows)
                {
                    if (!first) observed<<',';
                    first=false;
                    observed<<Observe(window,root);
                    if (window!=root && HasAccessibleChildren(window)) childAccessible=true;
                }
                windows=observed.str();
                if (!query.windows.empty())
                {
                    int width=0,height=0;std::string captureError;
                    CaptureWindow(query.windows.front(),reportPath.parent_path()/(name+L".png"),width,height,captureError,&query.windows);
                }
                Require(hasNewWindow,"No new process-owned native submenu appeared.");
                Require(childAccessible,"Visible submenu has no accessible children after action.");
            }
            catch (const std::exception &exception) { error=exception.what(); }
            if (child.process) retired=CloseChild(child);
            if (!retired && error.empty()) error="Native child did not retire cleanly.";
            int teardownCount=0;bool teardownPassed=false;
            std::string teardown=ReadTrace(teardownPath,teardownCount,teardownPassed);
            if (!teardownPassed && error.empty()) error="Native accessible teardown did not report clean UI-context access and disconnect.";

            if (scenarios++) observations<<',';
            observations<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())
                <<",\"menuStyle\":"<<style<<",\"programsStyle\":0"
                <<",\"actionHresult\":"<<static_cast<DWORD>(actionHr)
                <<",\"programsFocused\":"<<(focused?"true":"false")
                <<",\"newNativeWindow\":"<<(hasNewWindow?"true":"false")
                <<",\"submenuChildrenAccessible\":"<<(childAccessible?"true":"false")
                <<",\"childRetiredCleanly\":"<<(retired?"true":"false")
                <<",\"teardownObservationCount\":"<<teardownCount
                <<",\"teardownPassed\":"<<(teardownPassed?"true":"false")
                <<",\"teardown\":["<<teardown<<"]"
                <<",\"initialRoot\":"<<(initial.empty()?"null":initial)
                <<",\"nativeWindows\":["<<windows<<"]}";
            if (!error.empty())
            {
                if (failed++) failures<<',';
                failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())
                    <<",\"reason\":"<<ExtremeEvidence::Quote(error)<<"}";
            }
        }
    bool restored=settings.Restore();
    restored=rootSettings.Restore() && restored;
    restored=shared.Restore() && restored;
    if (!restored)
    {
        if (failed++) failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Registry values did not restore.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"diagnostic-only branch; not distributable product qualification\""
        <<",\"contextLegend\":\"1=root UI context, 2=different context, 3=context query failed; null=stage not observed; hasAccessibleEncoded 2=true, 1=false\""
        <<",\"expectedScenarios\":6,\"fixtureValuesRestored\":"<<(restored?"true":"false")
        <<",\"scenarios\":["<<observations.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save MSAA context observations.");
    return failed?1:0;
}
