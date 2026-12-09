// UXUI-Extreme: responsive native workbench geometry and vertical navigation.
// Included after the evaluator's control IDs, Control and g_Controls.
// SPDX-License-Identifier: MIT
#pragma once

namespace ExtremeWorkbenchLayout
{
struct State
{
    int scroll=0;
    int content=0;
    int columns=3;
    int wheelRemainder=0;
    bool arranging=false;
    HWND lastFocus=NULL;
};
static State state;

static int Scale(int value) { return MulDiv(value,g_Dpi,96); }
static RECT WorkArea(HWND window,const RECT *candidate=NULL)
{
    MONITORINFO monitor={sizeof(monitor)};
    HMONITOR handle=candidate?MonitorFromRect(candidate,MONITOR_DEFAULTTONEAREST):
        MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST);
    if (GetMonitorInfoW(handle,&monitor)) return monitor.rcWork;
    RECT work={};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    return work;
}
static void ClampToWorkArea(HWND window,RECT &rectangle)
{
    RECT work=WorkArea(window,&rectangle);
    int width=std::min(rectangle.right-rectangle.left,work.right-work.left);
    int height=std::min(rectangle.bottom-rectangle.top,work.bottom-work.top);
    rectangle.left=std::clamp(rectangle.left,work.left,work.right-width);
    rectangle.top=std::clamp(rectangle.top,work.top,work.bottom-height);
    rectangle.right=rectangle.left+width;rectangle.bottom=rectangle.top+height;
}
static int TextHeight(int id,int width,int minimum)
{
    wchar_t text[2048]={};
    GetWindowTextW(GetDlgItem(g_Window,id),text,_countof(text));
    RECT rectangle={0,0,std::max(1,Scale(width)),0};
    HDC dc=GetDC(g_Window);
    if (!dc) return minimum;
    HGDIOBJ old=SelectObject(dc,id==ID_TITLE?g_TitleFont:g_Font);
    DrawTextW(dc,text,-1,&rectangle,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
    SelectObject(dc,old);ReleaseDC(g_Window,dc);
    int logical=(rectangle.bottom*96+static_cast<int>(g_Dpi)-1)/static_cast<int>(g_Dpi);
    return std::max(minimum,logical+2);
}
static void Place(int id,int x,int y,int width,int height)
{
    for (auto &control:g_Controls)
        if (control.id==id)
        {
            control.x=x;control.y=y;control.width=width;control.height=height;
            return;
        }
}
static void PositionControls()
{
    for (const auto &control:g_Controls)
        MoveWindow(control.window,Scale(control.x),Scale(control.y)-state.scroll,
            Scale(control.width),Scale(control.height),FALSE);
    RedrawWindow(g_Window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
static void ScrollTo(int position)
{
    RECT client={};GetClientRect(g_Window,&client);
    int maximum=std::max(0,state.content-static_cast<int>(client.bottom));
    state.scroll=std::clamp(position,0,maximum);
    SCROLLINFO scroll={sizeof(scroll)};
    // A stable scrollbar gutter avoids a column breakpoint changing itself.
    scroll.fMask=SIF_RANGE|SIF_PAGE|SIF_POS|SIF_DISABLENOSCROLL;
    scroll.nMin=0;scroll.nMax=std::max(0,state.content-1);
    scroll.nPage=static_cast<UINT>(std::max(0,static_cast<int>(client.bottom)));scroll.nPos=state.scroll;
    SetScrollInfo(g_Window,SB_VERT,&scroll,TRUE);
    PositionControls();
}
static void EnsureFocusVisible()
{
    HWND focus=GetFocus();
    if (!focus || !IsChild(g_Window,focus)) return;
    state.lastFocus=focus;
    RECT rectangle={},client={};
    if (!GetWindowRect(focus,&rectangle) || !GetClientRect(g_Window,&client)) return;
    MapWindowPoints(NULL,g_Window,reinterpret_cast<POINT*>(&rectangle),2);
    int padding=Scale(8);
    if (rectangle.top<padding) ScrollTo(state.scroll+rectangle.top-padding);
    else if (rectangle.bottom>client.bottom-padding)
        ScrollTo(state.scroll+rectangle.bottom-client.bottom+padding);
}
static void Arrange()
{
    if (state.arranging || g_Controls.empty()) return;
    state.arranging=true;
    RECT client={};GetClientRect(g_Window,&client);
    int width=std::max(1,MulDiv(client.right,96,g_Dpi));
    int margin=width<480?16:24,gap=20;
    int inner=std::max(1,width-margin*2);
    state.columns=inner>=760?3:(inner>=500?2:1);
    int columnWidth=std::max(1,(inner-gap*(state.columns-1))/state.columns);
    int y=20;
    int height=TextHeight(ID_TITLE,inner,40);
    Place(ID_TITLE,margin,y,inner,height);y+=height+8;
    height=TextHeight(ID_DESCRIPTION,inner,22);
    Place(ID_DESCRIPTION,margin,y,inner,height);y+=height+20;
    const int choices[]={ID_THEME,ID_VARIATION,ID_STYLE,ID_DPI,ID_DENSITY,ID_TYPE};
    for (int i=0;i<6;++i)
    {
        int x=margin+(i%state.columns)*(columnWidth+gap);
        int row=y+(i/state.columns)*76;
        Place(500+i,x,row,columnWidth,22);
        // A combo's height specifies its native dropdown, not its closed field.
        Place(choices[i],x,row+24,columnWidth,260);
    }
    y+=((6+state.columns-1)/state.columns)*76+4;
    const int actions[]={ID_APPLY,ID_SETTINGS,ID_EXPLORER,ID_CAPTURE,ID_PROBE,ID_REOPEN};
    for (int i=0;i<6;++i)
        Place(actions[i],margin+(i%state.columns)*(columnWidth+gap),
            y+(i/state.columns)*52,columnWidth,40);
    y+=((6+state.columns-1)/state.columns)*52+12;
    height=TextHeight(ID_STATUS,inner,52);
    Place(ID_STATUS,margin,y,inner,height);y+=height+16;
    Place(ID_EVIDENCE,margin,y,columnWidth,40);
    if (state.columns>1)
    {
        int remaining=inner-columnWidth-gap;
        height=TextHeight(520,remaining,44);
        Place(520,margin+columnWidth+gap,y,remaining,height);
        y+=std::max(40,height);
    }
    else
    {
        y+=52;
        height=TextHeight(520,inner,52);
        Place(520,margin,y,inner,height);y+=height;
    }
    state.content=Scale(y+24);
    ScrollTo(state.scroll);
    state.arranging=false;
}
static void VerticalScroll(WPARAM request)
{
    RECT client={};GetClientRect(g_Window,&client);
    int next=state.scroll;
    switch (LOWORD(request))
    {
    case SB_TOP: next=0;break;
    case SB_BOTTOM: next=state.content;break;
    case SB_LINEUP: next-=Scale(36);break;
    case SB_LINEDOWN: next+=Scale(36);break;
    case SB_PAGEUP: next-=std::max(Scale(36),static_cast<int>(client.bottom)-Scale(36));break;
    case SB_PAGEDOWN: next+=std::max(Scale(36),static_cast<int>(client.bottom)-Scale(36));break;
    case SB_THUMBPOSITION:
    case SB_THUMBTRACK:
    {
        SCROLLINFO scroll={sizeof(scroll)};scroll.fMask=SIF_TRACKPOS;
        if (GetScrollInfo(g_Window,SB_VERT,&scroll)) next=scroll.nTrackPos;
        break;
    }
    default:return;
    }
    ScrollTo(next);
}
static void Wheel(WPARAM request)
{
    state.wheelRemainder+=static_cast<short>(HIWORD(request));
    int notches=state.wheelRemainder/WHEEL_DELTA;
    state.wheelRemainder%=WHEEL_DELTA;
    if (!notches) return;
    UINT lines=3;SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&lines,0);
    RECT client={};GetClientRect(g_Window,&client);
    int distance=lines==WHEEL_PAGESCROLL?std::max(Scale(36),static_cast<int>(client.bottom)-Scale(36)):
        Scale(18)*static_cast<int>(std::min(lines,20U));
    ScrollTo(state.scroll-notches*distance);
}
static void MinimumTrackSize(HWND window,MINMAXINFO *limits)
{
    RECT minimum={0,0,Scale(320),Scale(200)};
    AdjustWindowRectExForDpi(&minimum,static_cast<DWORD>(GetWindowLongPtrW(window,GWL_STYLE)),FALSE,
        static_cast<DWORD>(GetWindowLongPtrW(window,GWL_EXSTYLE)),g_Dpi);
    if (GetWindowLongPtrW(window,GWL_STYLE)&WS_VSCROLL)
        minimum.right+=GetSystemMetricsForDpi(SM_CXVSCROLL,g_Dpi);
    RECT work=WorkArea(window);
    limits->ptMinTrackSize.x=std::min(minimum.right-minimum.left,work.right-work.left);
    limits->ptMinTrackSize.y=std::min(minimum.bottom-minimum.top,work.bottom-work.top);
}
}

static void Layout(UINT dpi)
{
    if (ExtremeWorkbenchLayout::state.arranging) return;
    UINT next=dpi?dpi:96;
    if (!g_Font || !g_TitleFont || next!=g_Dpi)
    {
        HFONT font=CreateFontW(-MulDiv(10,next,72),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        HFONT title=CreateFontW(-MulDiv(20,next,72),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if (!font || !title)
        {
            if (font) DeleteObject(font);
            if (title) DeleteObject(title);
            throw std::runtime_error("Cannot allocate workbench fonts.");
        }
        UINT previous=g_Dpi;
        g_Dpi=next;
        for (const auto &control:g_Controls)
            SendMessageW(control.window,WM_SETFONT,reinterpret_cast<WPARAM>(control.title?title:font),FALSE);
        if (g_Font) DeleteObject(g_Font);
        if (g_TitleFont) DeleteObject(g_TitleFont);
        g_Font=font;g_TitleFont=title;
        ExtremeWorkbenchLayout::state.scroll=MulDiv(ExtremeWorkbenchLayout::state.scroll,g_Dpi,previous);
    }
    ExtremeWorkbenchLayout::Arrange();
    ExtremeWorkbenchLayout::EnsureFocusVisible();
}
