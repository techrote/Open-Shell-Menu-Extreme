// UXUI-Extreme: real native workbench resize, scroll and Tab-focus qualification.
// This changes evaluator window geometry, never Windows display scaling.
// SPDX-License-Identifier: MIT
#pragma once
#include "ExtremeRegistryFixture.h"

namespace ExtremeWorkbenchRegression
{
static const int kFocusOrder[]={ID_THEME,ID_VARIATION,ID_STYLE,ID_DPI,ID_DENSITY,ID_TYPE,
    ID_APPLY,ID_SETTINGS,ID_EXPLORER,ID_CAPTURE,ID_PROBE,ID_REOPEN,ID_EVIDENCE};

static void Alive(const Child &child)
{
    Require(WaitForSingleObject(child.process,0)==WAIT_TIMEOUT,"Native workbench exited during layout qualification.");
}
static RECT ChildRect(HWND window,HWND control)
{
    RECT rectangle={};
    Require(control && GetWindowRect(control,&rectangle),"Cannot read native workbench control geometry.");
    MapWindowPoints(NULL,window,reinterpret_cast<POINT*>(&rectangle),2);
    return rectangle;
}
static HWND FocusWindow(HWND window)
{
    DWORD thread=GetWindowThreadProcessId(window,NULL);
    GUITHREADINFO info={sizeof(info)};
    return GetGUIThreadInfo(thread,&info)?info.hwndFocus:NULL;
}
static HWND WaitFocus(const Child &child,HWND window,int id)
{
    HWND expected=GetDlgItem(window,id);
    ULONGLONG begin=GetTickCount64();
    do
    {
        Alive(child);
        if (FocusWindow(window)==expected)
        {
            DWORD_PTR ignored=0;
            Require(SendMessageTimeoutW(window,WM_NULL,0,0,SMTO_ABORTIFHUNG,1000,&ignored)!=0,
                "Native workbench stopped responding during focus navigation.");
            Sleep(30);
            return expected;
        }
        WaitForSingleObject(child.process,25);
    } while (GetTickCount64()-begin<5000);
    throw std::runtime_error("Native Tab focus did not reach control "+std::to_string(id)+".");
}
static bool FocusVisible(HWND window,HWND control)
{
    RECT client={},rectangle=ChildRect(window,control);
    GetClientRect(window,&client);
    return rectangle.left>=0 && rectangle.top>=0 && rectangle.right<=client.right
        && rectangle.bottom<=client.bottom && rectangle.right>rectangle.left && rectangle.bottom>rectangle.top;
}
static int ScrollPosition(HWND window)
{
    SCROLLINFO scroll={sizeof(scroll)};scroll.fMask=SIF_POS;
    Require(GetScrollInfo(window,SB_VERT,&scroll)!=FALSE,"Native workbench has no vertical scroll state.");
    return scroll.nPos;
}
static bool FitsWorkArea(HWND window)
{
    RECT rectangle={};GetWindowRect(window,&rectangle);
    RECT work=ExtremeWorkbenchLayout::WorkArea(window);
    return rectangle.left>=work.left && rectangle.top>=work.top
        && rectangle.right<=work.right && rectangle.bottom<=work.bottom;
}
static void Resize(HWND window,int width,int height,UINT dpi)
{
    RECT rectangle={0,0,MulDiv(width,dpi,96),MulDiv(height,dpi,96)};
    DWORD style=static_cast<DWORD>(GetWindowLongPtrW(window,GWL_STYLE));
    DWORD extended=static_cast<DWORD>(GetWindowLongPtrW(window,GWL_EXSTYLE));
    Require(AdjustWindowRectExForDpi(&rectangle,style,FALSE,extended,dpi)!=FALSE,"Cannot calculate native workbench frame.");
    if (style&WS_VSCROLL) rectangle.right+=GetSystemMetricsForDpi(SM_CXVSCROLL,dpi);
    int outerWidth=rectangle.right-rectangle.left,outerHeight=rectangle.bottom-rectangle.top;
    RECT work=ExtremeWorkbenchLayout::WorkArea(window);
    rectangle={work.left+24,work.top+24,work.left+24+outerWidth,work.top+24+outerHeight};
    ExtremeWorkbenchLayout::ClampToWorkArea(window,rectangle);
    Require(SetWindowPos(window,HWND_TOP,rectangle.left,rectangle.top,rectangle.right-rectangle.left,
        rectangle.bottom-rectangle.top,SWP_SHOWWINDOW)!=FALSE,"Cannot resize the native workbench.");
    DWORD_PTR ignored=0;
    Require(SendMessageTimeoutW(window,WM_NULL,0,0,SMTO_ABORTIFHUNG,2000,&ignored)!=0,"Native workbench resize did not settle.");
}
static int ColumnCount(HWND window)
{
    RECT first=ChildRect(window,GetDlgItem(window,ID_THEME));
    int columns=0;
    for (int id=ID_THEME;id<=ID_TYPE;++id)
        if (ChildRect(window,GetDlgItem(window,id)).top==first.top) ++columns;
    return columns;
}
struct Geometry
{
    HWND window;
    RECT client;
    RECT interactive[13]={};
    int interactiveCount=0;
    int controls=0;
    bool horizontal=true,overlap=false;
};
static BOOL CALLBACK InspectControl(HWND control,LPARAM parameter)
{
    auto &geometry=*reinterpret_cast<Geometry*>(parameter);
    if (GetParent(control)!=geometry.window) return TRUE;
    RECT rectangle={};
    if (!GetWindowRect(control,&rectangle)) { geometry.horizontal=false;return FALSE; }
    MapWindowPoints(NULL,geometry.window,reinterpret_cast<POINT*>(&rectangle),2);
    ++geometry.controls;
    geometry.horizontal=geometry.horizontal && rectangle.left>=0 && rectangle.right<=geometry.client.right
        && rectangle.right>rectangle.left;
    if (GetWindowLongPtrW(control,GWL_STYLE)&WS_TABSTOP)
    {
        for (int index=0;index<geometry.interactiveCount;++index)
        {
            RECT intersection={};
            if (IntersectRect(&intersection,&geometry.interactive[index],&rectangle)) geometry.overlap=true;
        }
        if (geometry.interactiveCount>=_countof(geometry.interactive)) { geometry.overlap=true;return FALSE; }
        geometry.interactive[geometry.interactiveCount++]=rectangle;
    }
    return TRUE;
}
static void PostTab(HWND control)
{
    LPARAM scan=static_cast<LPARAM>(MapVirtualKeyW(VK_TAB,MAPVK_VK_TO_VSC)<<16)|1;
    Require(PostMessageW(control,WM_KEYDOWN,VK_TAB,scan)!=FALSE,"Cannot post native Tab key.");
    Require(PostMessageW(control,WM_KEYUP,VK_TAB,scan|(static_cast<LPARAM>(3)<<30))!=FALSE,"Cannot release native Tab key.");
}
static std::string Capture(HWND window,const fs::path &root,const std::wstring &name)
{
    int width=0,height=0;std::string failure;
    if (!CaptureWindow(window,root/name,width,height,failure))
        throw std::runtime_error(failure.empty()?"Native workbench capture failed.":failure);
    std::ostringstream image;
    image<<"{\"path\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"kind\":\"native-window\",\"width\":"
        <<width<<",\"height\":"<<height<<",\"method\":\"screen BitBlt of visible process-owned native workbench\"}";
    return image.str();
}
}

static int RunWorkbenchRegression(const fs::path &reportPath)
{
    using namespace ExtremeWorkbenchRegression;
    Require(ExtremeEvaluation::IsDisposableMachine(),"Workbench qualification requires a disposable environment.");
    Require(reportPath.is_absolute(),"Workbench report path must be absolute.");
    fs::create_directories(reportPath.parent_path());
    ExtremeRegistryFixture::SavedKey savedMenu(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremeRegistryFixture::SavedKey savedMenuRoot(L"Software\\OpenShell\\StartMenu");
    ExtremeRegistryFixture::SavedKey savedExplorer(L"Software\\OpenShell\\ClassicExplorer\\Settings");
    ExtremeRegistryFixture::SavedKey savedExplorerRoot(L"Software\\OpenShell\\ClassicExplorer");
    ExtremeRegistryFixture::SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    ExtremeRegistryFixture::SavedKey savedSharedRoot(L"Software\\OpenShell\\OpenShell");
    struct Case { const wchar_t *name;int width,height,columns;bool scrolling; };
    const Case scenarios[]={
        {L"three-columns",900,560,3,false},
        {L"three-columns-short",900,260,3,true},
        {L"two-columns",600,380,2,true},
        {L"one-column",360,300,1,true}
    };
    ParkedPointer pointer;
    std::ostringstream cases,failures;
    int caseCount=0,failureCount=0,captureCount=0;
    for (const auto &scenario:scenarios)
    {
        Child child;std::string error;std::ostringstream captures;
        int columns=0,controls=0,focusChecks=0,tabTransitions=0,maxScroll=0;
        int clientWidth=0,clientHeight=0;
        UINT dpi=0;
        bool initialFits=false,resizedFits=false,resizable=false,horizontal=false,nonoverlap=false;
        bool allFocusVisible=true,wrapped=false,retired=false;
        try
        {
            child=Launch(g_Directory/L"ExtremeEvaluator.exe",L"");
            HWND window=WaitWindow(child,L"OpenShellExtreme.Evaluator");
            Require(window!=NULL,"Actual native workbench did not open.");
            dpi=GetDpiForWindow(window);
            initialFits=FitsWorkArea(window);
            Require(initialFits,"Initial workbench exceeded the monitor work area.");
            LONG_PTR style=GetWindowLongPtrW(window,GWL_STYLE);
            resizable=(style&WS_THICKFRAME)!=0 && (style&WS_MAXIMIZEBOX)!=0 && (style&WS_VSCROLL)!=0;
            Require(resizable,"Workbench does not expose native resize and scroll controls.");
            Resize(window,scenario.width,scenario.height,dpi);
            resizedFits=FitsWorkArea(window);
            Require(resizedFits,"Resized workbench exceeded the monitor work area.");
            RECT client={};GetClientRect(window,&client);
            clientWidth=client.right;clientHeight=client.bottom;
            columns=ColumnCount(window);
            Require(columns==scenario.columns,"Native workbench chose the wrong responsive column count.");
            Geometry geometry={};geometry.window=window;geometry.client=client;
            EnumChildWindows(window,InspectControl,reinterpret_cast<LPARAM>(&geometry));
            controls=geometry.controls;horizontal=geometry.horizontal;nonoverlap=!geometry.overlap;
            Require(controls==23 && geometry.interactiveCount==13 && horizontal && nonoverlap,
                "Native workbench controls overlap or clip horizontally.");
            SetForegroundWindow(window);
            DWORD_PTR ignored=0;
            HWND first=GetDlgItem(window,ID_THEME);
            Require(SendMessageTimeoutW(window,WM_NEXTDLGCTL,reinterpret_cast<WPARAM>(first),TRUE,
                SMTO_ABORTIFHUNG,2000,&ignored)!=0,"Cannot select the first native tab control.");
            HWND focus=WaitFocus(child,window,ID_THEME);
            Require(FocusVisible(window,focus),"First native tab control is outside the viewport.");
            ++focusChecks;
            captures<<Capture(window,reportPath.parent_path(),std::wstring(L"workbench-")+scenario.name+L"-top.png");
            ++captureCount;
            for (size_t index=1;index<_countof(kFocusOrder);++index)
            {
                PostTab(focus);++tabTransitions;
                focus=WaitFocus(child,window,kFocusOrder[index]);
                bool visible=FocusVisible(window,focus);
                allFocusVisible=visible && allFocusVisible;
                Require(visible,"Tab focus moved to a workbench control outside the viewport.");
                ++focusChecks;
                maxScroll=std::max(maxScroll,ScrollPosition(window));
            }
            Require(!scenario.scrolling || maxScroll>0,"Short workbench viewport did not scroll to its lower controls.");
            std::string lastCapture=Capture(window,reportPath.parent_path(),std::wstring(L"workbench-")+scenario.name+L"-last-focus.png");
            captures<<','<<lastCapture;
            ++captureCount;
            PostTab(focus);++tabTransitions;
            focus=WaitFocus(child,window,ID_THEME);
            wrapped=FocusVisible(window,focus);
            Require(wrapped,"Tab wrap did not restore visible focus to the first control.");
            ++focusChecks;
        }
        catch (const std::exception &exception) { error=exception.what(); }
        if (child.process) retired=CloseChild(child);
        if (!retired && error.empty()) error="Native workbench required forced retirement.";
        if (caseCount++) cases<<',';
        cases<<"{\"scenario\":"<<ExtremeEvidence::Quote(scenario.name)<<",\"expectedColumns\":"<<scenario.columns
            <<",\"columns\":"<<columns<<",\"requestedClientDip\":{\"width\":"<<scenario.width<<",\"height\":"<<scenario.height
            <<"},\"clientPixels\":{\"width\":"<<clientWidth<<",\"height\":"<<clientHeight<<"},\"windowsDpi\":"<<dpi
            <<",\"initialWindowFitsWorkArea\":"<<(initialFits?"true":"false")
            <<",\"resizedWindowFitsWorkArea\":"<<(resizedFits?"true":"false")
            <<",\"nativeResizable\":"<<(resizable?"true":"false")<<",\"controls\":"<<controls
            <<",\"horizontalBoundsPassed\":"<<(horizontal?"true":"false")<<",\"interactiveNonoverlap\":"<<(nonoverlap?"true":"false")
            <<",\"tabFocusChecks\":"<<focusChecks<<",\"tabTransitions\":"<<tabTransitions
            <<",\"allTabFocusVisible\":"<<(allFocusVisible?"true":"false")<<",\"focusWrappedVisible\":"<<(wrapped?"true":"false")
            <<",\"scrollRequired\":"<<(scenario.scrolling?"true":"false")<<",\"maximumScrollPixels\":"<<maxScroll
            <<",\"childRetiredCleanly\":"<<(retired?"true":"false")<<",\"passed\":"<<(error.empty()?"true":"false")
            <<",\"captures\":["<<captures.str()<<"]}";
        if (!error.empty())
        {
            if (failureCount++) failures<<',';
            failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(scenario.name)<<",\"reason\":"<<ExtremeEvidence::Quote(error)<<"}";
        }
    }
    bool restored=savedMenu.Restore();
    restored=savedMenuRoot.Restore() && restored;
    restored=savedExplorer.Restore() && restored;
    restored=savedExplorerRoot.Restore() && restored;
    restored=savedShared.Restore() && restored;
    restored=savedSharedRoot.Restore() && restored;
    if (!restored)
    {
        if (failureCount++) failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Disposable registry values did not restore.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"actual native window resize, posted Tab navigation and owned-window captures at runner DPI; not a physical display-DPI transition\""
        <<",\"expectedScenarios\":4,\"expectedCaptures\":8,\"captureCount\":"<<captureCount
        <<",\"fixtureValuesRestored\":"<<(restored?"true":"false")
        <<",\"scenarios\":["<<cases.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save native workbench report.");
    return failureCount?1:0;
}
