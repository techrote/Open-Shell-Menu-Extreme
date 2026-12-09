// UXUI-Extreme: inspect the actual native empty-folder placeholder through MSAA.
// Include after the evaluator's launch helpers and <oleacc.h>.
// SPDX-License-Identifier: MIT
#pragma once

static DWORD RequireUnavailableNativeEntry(const Child &child,HWND window)
{
    DWORD process=0;
    GetWindowThreadProcessId(window,&process);
    wchar_t className[80]={};
    GetClassNameW(window,className,_countof(className));
    Require(process==child.pid && IsWindowVisible(window) && wcscmp(className,L"OpenShell.CMenuContainer")==0,
        "Empty-state accessibility check requires an owned native menu window.");
    struct AccessibleHandle
    {
        IAccessible *pointer=NULL;
        ~AccessibleHandle() { if(pointer)pointer->Release(); }
    } accessible;
    Require(SUCCEEDED(AccessibleObjectFromWindow(window,OBJID_CLIENT,IID_IAccessible,
        reinterpret_cast<void**>(&accessible.pointer))) && accessible.pointer,
        "Cannot inspect native empty-submenu accessibility.");
    long count=0;
    Require(SUCCEEDED(accessible.pointer->get_accChildCount(&count)) && count==1,
        "Empty fixture submenu did not contain exactly one native placeholder.");
    VARIANT item={};item.vt=VT_I4;item.lVal=1;
    BSTR name=NULL;
    HRESULT result=accessible.pointer->get_accName(item,&name);
    bool named=SUCCEEDED(result) && name && SysStringLen(name)>0;
    if(name)SysFreeString(name);
    Require(named,"Native empty placeholder has no accessible name.");
    VARIANT role={};
    result=accessible.pointer->get_accRole(item,&role);
    bool menuItem=SUCCEEDED(result) && role.vt==VT_I4 && role.lVal==ROLE_SYSTEM_MENUITEM;
    VariantClear(&role);
    Require(menuItem,"Empty fixture did not expose the expected native menu item role.");
    VARIANT state={};
    result=accessible.pointer->get_accState(item,&state);
    DWORD flags=(SUCCEEDED(result) && state.vt==VT_I4)?static_cast<DWORD>(state.lVal):0;
    VariantClear(&state);
    Require((flags&STATE_SYSTEM_UNAVAILABLE)!=0 && (flags&STATE_SYSTEM_INVISIBLE)==0,
        "Rendered empty placeholder was not exposed as visibly unavailable.");
    BSTR action=NULL;
    result=accessible.pointer->get_accDefaultAction(item,&action);
    bool noAction=SUCCEEDED(result) && (!action || SysStringLen(action)==0);
    if(action)SysFreeString(action);
    Require(noAction,"Unavailable empty placeholder exposed an executable default action.");
    // Upstream intentionally permits focus/highlight for folder context and
    // drop operations. The test does not demand removal of that capability.
    return flags;
}
