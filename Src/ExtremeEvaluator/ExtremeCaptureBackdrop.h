// UXUI-Extreme: a temporary native background for honest screen captures.
// It paints only its own Win32 window. Target content and BitBlt remain untouched.
#pragma once
#include <windows.h>
#include <dwmapi.h>
#include <algorithm>
#include <string>
#include <vector>
#include "ExtremeEvaluation.h"

namespace ExtremeCaptureBackdrop
{
inline const char *Description()
{
    return "temporary opaque evaluator-owned Win32 window behind targets; screen BitBlt, no image compositing";
}
inline const char *Color() { return "#303030"; }

class Scope
{
public:
    Scope() = default;
    Scope(const Scope &) = delete;
    Scope &operator=(const Scope &) = delete;
    ~Scope() { Release(); }

    bool ShowBehind(const RECT &bounds,const std::vector<HWND> &targets,std::string &failure)
    {
        if (m_Window || m_ClassOwned)
            return Fail(failure,"A capture backdrop is already active.");
        if (!ExtremeEvaluation::IsDisposableMachine() || !ExtremeEvaluation::IsEvaluatorProcess()
            || !ExtremeEvaluation::EnvironmentEquals(L"OPEN_SHELL_EXTREME_DISPOSABLE_SESSION",L"1"))
            return Fail(failure,"Capture backdrop requires the disposable evaluator session.");
        const long long width=static_cast<long long>(bounds.right)-bounds.left;
        const long long height=static_cast<long long>(bounds.bottom)-bounds.top;
        if (width<=0 || height<=0 || width>8192 || height>8192 || targets.empty() || targets.size()>64)
            return Fail(failure,"Invalid capture backdrop bounds or target count.");

        const HWND foreground=GetForegroundWindow();
        DWORD targetProcess=0;
        std::vector<RECT> original;
        original.reserve(targets.size());
        for (size_t i=0;i<targets.size();++i)
        {
            DWORD process=0;
            RECT rectangle={};
            GetWindowThreadProcessId(targets[i],&process);
            if (!process || process==GetCurrentProcessId() || !IsWindowVisible(targets[i])
                || !GetWindowRect(targets[i],&rectangle)
                || std::find(targets.begin(),targets.begin()+i,targets[i])!=targets.begin()+i)
                return Fail(failure,"Backdrop target is hidden, duplicated or not a separate process-owned window.");
            if (!targetProcess) targetProcess=process;
            if (process!=targetProcess)
                return Fail(failure,"Backdrop targets do not belong to one evaluated process.");
            original.push_back(rectangle);
        }

        // Bounded Z-order walk: insert behind the lowest target without reordering it.
        HWND lowest=NULL;
        size_t seen=0;
        unsigned int steps=0;
        for (HWND current=GetTopWindow(NULL);current && steps<4096;current=GetWindow(current,GW_HWNDNEXT),++steps)
            if (std::find(targets.begin(),targets.end(),current)!=targets.end())
            {
                lowest=current;
                ++seen;
            }
        if (!lowest || seen!=targets.size())
            return Fail(failure,"Cannot locate every backdrop target in the desktop Z order.");

        m_Instance=GetModuleHandleW(NULL);
        WNDCLASSW windowClass={};
        windowClass.lpfnWndProc=WindowProc;
        windowClass.hInstance=m_Instance;
        windowClass.lpszClassName=ClassName();
        SetLastError(ERROR_SUCCESS);
        m_ClassOwned=RegisterClassW(&windowClass)!=0;
        if (!m_ClassOwned)
        {
            WNDCLASSW existing={};
            if (GetLastError()!=ERROR_CLASS_ALREADY_EXISTS
                || !GetClassInfoW(m_Instance,ClassName(),&existing)
                || existing.lpfnWndProc!=WindowProc)
                return Fail(failure,"Cannot register the private capture backdrop class.");
        }

        // No Win32 owner relationship with a target: owned windows must stay above
        // their owner. This private top-level window belongs to the evaluator process.
        m_Window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,ClassName(),L"",
            WS_POPUP|WS_DISABLED,bounds.left,bounds.top,static_cast<int>(width),static_cast<int>(height),
            NULL,NULL,m_Instance,NULL);
        if (!m_Window)
            return Fail(failure,"Cannot create the native capture backdrop.");
        if (!SetWindowPos(m_Window,lowest,bounds.left,bounds.top,static_cast<int>(width),static_cast<int>(height),
            SWP_NOACTIVATE|SWP_NOOWNERZORDER|SWP_SHOWWINDOW))
            return Fail(failure,"Cannot place the native backdrop behind the captured windows.");
        if (!RedrawWindow(m_Window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_UPDATENOW))
            return Fail(failure,"Cannot paint the native capture backdrop.");
        GdiFlush();
        DwmFlush();

        // Verify that the background did not cover, activate or resize any target.
        seen=0;
        steps=0;
        HWND current=GetTopWindow(NULL);
        for (;current && current!=m_Window && steps<4096;current=GetWindow(current,GW_HWNDNEXT),++steps)
            if (std::find(targets.begin(),targets.end(),current)!=targets.end()) ++seen;
        if (current!=m_Window || seen!=targets.size() || GetForegroundWindow()!=foreground)
            return Fail(failure,"Backdrop changed activation or did not remain behind every target.");
        for (size_t i=0;i<targets.size();++i)
        {
            RECT after={};
            if (!IsWindowVisible(targets[i]) || !GetWindowRect(targets[i],&after)
                || !EqualRect(&original[i],&after))
                return Fail(failure,"A target changed visibility or geometry while placing the backdrop.");
        }
        return true;
    }

    // Explicit close makes cleanup failure part of the capture gate.
    // The destructor also releases on every early return or exception.
    bool Close(std::string &failure)
    {
        const HWND foreground=GetForegroundWindow();
        if (!Release())
        {
            failure="Cannot release the native capture backdrop.";
            return false;
        }
        if (GetForegroundWindow()!=foreground)
        {
            failure="Capture backdrop cleanup changed the foreground window.";
            return false;
        }
        return true;
    }

private:
    HWND m_Window=NULL;
    HINSTANCE m_Instance=NULL;
    bool m_ClassOwned=false;

    static const wchar_t *ClassName() { return L"OpenShellExtreme.CaptureBackdrop"; }
    static void Paint(HWND window,HDC dc)
    {
        RECT rectangle={};
        GetClientRect(window,&rectangle);
        COLORREF previous=SetDCBrushColor(dc,RGB(48,48,48));
        FillRect(dc,&rectangle,reinterpret_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        SetDCBrushColor(dc,previous);
    }
    static LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
    {
        if (message==WM_ERASEBKGND)
        {
            Paint(window,reinterpret_cast<HDC>(wParam));
            return 1;
        }
        if (message==WM_PAINT)
        {
            PAINTSTRUCT paint={};
            HDC dc=BeginPaint(window,&paint);
            Paint(window,dc);
            EndPaint(window,&paint);
            return 0;
        }
        if (message==WM_MOUSEACTIVATE) return MA_NOACTIVATEANDEAT;
        if (message==WM_NCHITTEST) return HTTRANSPARENT;
        return DefWindowProcW(window,message,wParam,lParam);
    }
    bool Release() noexcept
    {
        if (m_Window)
        {
            if (IsWindow(m_Window) && !DestroyWindow(m_Window)) return false;
            m_Window=NULL;
        }
        if (m_ClassOwned)
        {
            if (!UnregisterClassW(ClassName(),m_Instance)) return false;
            m_ClassOwned=false;
        }
        return true;
    }
    bool Fail(std::string &failure,const char *message)
    {
        failure=message;
        if (!Release()) failure+=" Backdrop cleanup also failed.";
        return false;
    }
};
}
