// UXUI-Extreme: actual native MSAA submenu and disconnect qualification.
// Included after the evaluator's owned child, native-window and COM helpers.
// SPDX-License-Identifier: MIT
#pragma once
#include "ExtremeRegistryFixture.h"
#include <oleacc.h>

namespace ExtremeAccessibilityRegression
{
struct Node
{
    HWND window=NULL;
    IAccessible *accessible=NULL;
    long children=0;
    HRESULT queryResult=E_UNEXPECTED;
    Node()=default;
    Node(const Node &)=delete;
    Node &operator=(const Node &)=delete;
    ~Node() { Reset(); }
    void Reset()
    {
        if (accessible) accessible->Release();
        accessible=NULL;window=NULL;children=0;
    }
    bool Query(HWND candidate)
    {
        Reset();window=candidate;
        queryResult=AccessibleObjectFromWindow(candidate,OBJID_CLIENT,IID_IAccessible,
            reinterpret_cast<void**>(&accessible));
        if (FAILED(queryResult) || !accessible) return false;
        queryResult=accessible->get_accChildCount(&children);
        if (FAILED(queryResult) || children<=0 || children>2048) return false;
        VARIANT self={},role={};self.vt=VT_I4;self.lVal=CHILDID_SELF;
        queryResult=accessible->get_accRole(self,&role);
        bool menu=SUCCEEDED(queryResult) && role.vt==VT_I4 && role.lVal==ROLE_SYSTEM_MENUPOPUP;
        VariantClear(&role);
        if (!menu && SUCCEEDED(queryResult)) queryResult=E_NOINTERFACE;
        return menu;
    }
};

struct Windows
{
    DWORD process;
    std::vector<HWND> handles;
};
static BOOL CALLBACK Collect(HWND window,LPARAM parameter)
{
    Windows &query=*reinterpret_cast<Windows*>(parameter);
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    wchar_t name[80]={};GetClassNameW(window,name,_countof(name));
    if (process==query.process && IsWindowVisible(window) && wcscmp(name,L"OpenShell.CMenuContainer")==0)
        query.handles.push_back(window);
    return TRUE;
}
static Windows OwnedWindows(const Child &child)
{
    Windows result={child.pid,{}};
    EnumWindows(Collect,reinterpret_cast<LPARAM>(&result));
    return result;
}
static void RequireAlive(const Child &child)
{
    Require(WaitForSingleObject(child.process,0)==WAIT_TIMEOUT,"Native menu exited during accessibility interaction.");
}
static void WaitAccessible(const Child &child,HWND window,Node &node)
{
    ULONGLONG begin=GetTickCount64();
    do
    {
        RequireAlive(child);
        DWORD owner=0;GetWindowThreadProcessId(window,&owner);
        Require(IsWindow(window) && owner==child.pid,"Accessible menu lost its owned native window.");
        if (node.Query(window)) return;
        WaitForSingleObject(child.process,25);
    } while (GetTickCount64()-begin<10000);
    throw std::runtime_error("Actual menu did not expose accessible children; HRESULT="+std::to_string(static_cast<DWORD>(node.queryResult)));
}
static long FindItem(Node &node,const wchar_t *name)
{
    long count=0;
    Require(node.accessible && SUCCEEDED(node.accessible->get_accChildCount(&count)) && count>0 && count<=2048,
        "Parent accessible menu is unavailable.");
    for (long index=1;index<=count;++index)
    {
        VARIANT child={};child.vt=VT_I4;child.lVal=index;
        BSTR label=NULL;
        bool match=SUCCEEDED(node.accessible->get_accName(child,&label)) && label
            && (_wcsicmp(label,name)==0
                || (_wcsicmp(name,L"Programs")==0 && _wcsicmp(label,L"All Programs")==0));
        if (label) SysFreeString(label);
        if (match) return index;
    }
    throw std::runtime_error("Actual accessible menu item is missing: "+ExtremeEvidence::Utf8(name));
}
static void Open(const Child &child,Node &parent,const wchar_t *name,bool keyboard,Node &opened)
{
    RequireAlive(child);
    Windows before=OwnedWindows(child);
    VARIANT entry={};entry.vt=VT_I4;entry.lVal=FindItem(parent,name);
    Require(SUCCEEDED(parent.accessible->accSelect(SELFLAG_TAKEFOCUS,entry)),"Native MSAA item selection failed.");
    VARIANT state={};
    bool ready=false;
    if (SUCCEEDED(parent.accessible->get_accState(entry,&state)) && state.vt==VT_I4)
        ready=(state.lVal&STATE_SYSTEM_FOCUSED)!=0 && (state.lVal&STATE_SYSTEM_HASPOPUP)!=0
            && (state.lVal&(STATE_SYSTEM_UNAVAILABLE|STATE_SYSTEM_INVISIBLE))==0;
    VariantClear(&state);
    Require(ready,"Native submenu item is not focused, visible and actionable.");
    if (keyboard)
    {
        UINT forward=(GetWindowLongPtrW(parent.window,GWL_EXSTYLE)&WS_EX_LAYOUTRTL)?VK_LEFT:VK_RIGHT;
        Require(PostMessageW(parent.window,WM_KEYDOWN,forward,0)!=FALSE,"Cannot post the native forward key.");
    }
    else
        Require(SUCCEEDED(parent.accessible->accDoDefaultAction(entry)),"Native MSAA default action failed.");
    ULONGLONG begin=GetTickCount64();
    HRESULT lastResult=E_UNEXPECTED;
    do
    {
        RequireAlive(child);
        Windows after=OwnedWindows(child);
        for (HWND window:after.handles)
        {
            if (std::find(before.handles.begin(),before.handles.end(),window)!=before.handles.end()) continue;
            if (opened.Query(window)) return;
            lastResult=opened.queryResult;
        }
        WaitForSingleObject(child.process,25);
    } while (GetTickCount64()-begin<10000);
    throw std::runtime_error("New native submenu did not expose accessible children; HRESULT="+std::to_string(static_cast<DWORD>(lastResult)));
}
static HRESULT CloseLeaf(const Child &child,Node &leaf)
{
    RequireAlive(child);
    VARIANT self={};self.vt=VT_I4;self.lVal=CHILDID_SELF;
    Require(leaf.accessible && SUCCEEDED(leaf.accessible->accDoDefaultAction(self)),
        "Native accessible leaf-close action failed.");
    ULONGLONG begin=GetTickCount64();
    while (IsWindow(leaf.window) && GetTickCount64()-begin<5000)
    {
        RequireAlive(child);
        WaitForSingleObject(child.process,25);
    }
    RequireAlive(child);
    Require(!IsWindow(leaf.window),"Native leaf did not close within five seconds.");
    long count=0;
    return leaf.accessible->get_accChildCount(&count);
}
static bool StillAccessible(Node &node)
{
    long count=0;
    return IsWindow(node.window) && node.accessible
        && SUCCEEDED(node.accessible->get_accChildCount(&count)) && count>0;
}
}

static int RunAccessibilityRegression(const fs::path &reportPath)
{
    using namespace ExtremeAccessibilityRegression;
    Require(ExtremeEvaluation::IsDisposableMachine(),"Accessibility regression requires a disposable environment.");
    Require(reportPath.is_absolute(),"Accessibility report path must be absolute.");
    fs::create_directories(reportPath.parent_path());
    ExtremeRegistryFixture::SavedKey savedSettings(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremeRegistryFixture::SavedKey savedRoot(L"Software\\OpenShell\\StartMenu");
    ExtremeRegistryFixture::SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    ExtremeRegistryFixture::SavedKey savedSharedRoot(L"Software\\OpenShell\\OpenShell");
    PrepareFixtures();
    std::ostringstream cases,failures;
    int caseCount=0,failureCount=0;
    for (int style=0;style<3;++style)
        for (int keyboard=0;keyboard<2;++keyboard)
        {
            std::wstring name=L"layout-"+std::to_wstring(style+1)+(keyboard?L"-posted-forward":L"-direct-msaa-default");
            Child child;
            long programsChildren=0,leafChildren=0,reopenedChildren=0;
            HRESULT disconnected=E_UNEXPECTED,stillDisconnected=E_UNEXPECTED;
            bool parentsRetained=false,retired=false;
            std::string error;
            try
            {
                Configure(1,0,style,96);
                {
                    RegistryKey settings(L"Software\\OpenShell\\StartMenu\\Settings");
                    WriteDword(settings.key,L"ProgramsStyle",0);
                    WriteDword(settings.key,L"OpenPrograms",0);
                    WriteDword(settings.key,L"EnableAccessibility",1);
                }
                child=Launch(g_Directory/L"StartMenu.exe",L"-nohook");
                HWND window=WaitWindow(child,L"OpenShell.CMenuContainer");
                Require(window!=NULL,"Actual native menu did not become visible.");
                Node root,programs,leaf,reopened;
                WaitAccessible(child,window,root);
                Open(child,root,L"Programs",keyboard!=0,programs);
                programsChildren=programs.children;
                Open(child,programs,L"Typography",keyboard!=0,leaf);
                leafChildren=leaf.children;
                // Opening a sibling destroys the old popup synchronously. In
                // direct-MSAA cases this happens inside the parent's COM
                // context, exercising a different teardown path from WM_CLOSE.
                Node sibling;
                Open(child,programs,L"Empty category",keyboard!=0,sibling);
                long oldCount=0;
                disconnected=leaf.accessible->get_accChildCount(&oldCount);
                Require(disconnected==RPC_E_DISCONNECTED,"Replaced leaf proxy did not disconnect while its process remained live.");
                Require(sibling.children==1,"The native empty sibling did not expose its placeholder.");
                parentsRetained=StillAccessible(root) && StillAccessible(programs);
                Require(parentsRetained,"Replacing the leaf invalidated a live parent accessible object.");
                Open(child,programs,L"Typography",keyboard!=0,reopened);
                reopenedChildren=reopened.children;
                stillDisconnected=leaf.accessible->get_accChildCount(&oldCount);
                Require(stillDisconnected==RPC_E_DISCONNECTED,"A retired accessible proxy reattached to a reopened native menu.");
                Require(sibling.accessible->get_accChildCount(&oldCount)==RPC_E_DISCONNECTED,
                    "Replaced empty sibling proxy did not disconnect.");
                Require(StillAccessible(root) && StillAccessible(programs),"Reopening the leaf invalidated a parent.");
                Require(CloseLeaf(child,reopened)==RPC_E_DISCONNECTED,"Reopened leaf proxy did not disconnect cleanly.");
            }
            catch (const std::exception &exception) { error=exception.what(); }
            if (child.process) retired=CloseChild(child);
            if (!retired && error.empty()) error="Native menu required forced retirement after accessibility checks.";
            if (caseCount++) cases<<',';
            cases<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"menuStyle\":"<<style
                <<",\"programsStyle\":0,\"programsChildren\":"<<programsChildren
                <<",\"leafChildren\":"<<leafChildren<<",\"reopenedLeafChildren\":"<<reopenedChildren
                <<",\"closedLeafHresult\":"<<static_cast<DWORD>(disconnected)
                <<",\"retiredLeafAfterReopenHresult\":"<<static_cast<DWORD>(stillDisconnected)
                <<",\"liveParentsRetained\":"<<(parentsRetained?"true":"false")
                <<",\"childRetiredCleanly\":"<<(retired?"true":"false")
                <<",\"passed\":"<<(error.empty()?"true":"false")<<"}";
            if (!error.empty())
            {
                if (failureCount++) failures<<',';
                failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"reason\":"<<ExtremeEvidence::Quote(error)<<"}";
            }
        }
    bool restored=savedSettings.Restore();
    restored=savedRoot.Restore() && restored;
    restored=savedShared.Restore() && restored;
    restored=savedSharedRoot.Restore() && restored;
    if (!restored)
    {
        if (failureCount++) failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Disposable registry fixture restoration failed.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"actual native MSAA default actions, keyboard control, synchronous sibling replacement and live-process proxy disconnection; not Narrator/NVDA or physical-shell acceptance\""
        <<",\"expectedScenarios\":6,\"fixtureValuesRestored\":"<<(restored?"true":"false")
        <<",\"scenarios\":["<<cases.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save native accessibility report.");
    return failureCount?1:0;
}
