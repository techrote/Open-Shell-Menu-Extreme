// UXUI-Extreme: actual settings-session checks in the disposable evaluator.
// Included after ExtremeSearchRegression.h and the workbench launch helpers.
// SPDX-License-Identifier: MIT
#pragma once
#include "../StartMenu/StartMenuDLL/ExtremeMenuPresets.h"
#include "../StartMenu/StartMenuDLL/ExtremeMenuResources.h"
#include <map>
#include <array>

namespace ExtremePresetRegression
{
static const wchar_t *kSettings=L"Software\\OpenShell\\StartMenu\\Settings";
static const wchar_t *kPolicy=L"Software\\Policies\\OpenShell\\StartMenu";
static constexpr int kRows=ExtremeMenuPresets::FIELD_COUNT+2;

struct Value
{
    DWORD type=0;
    std::vector<BYTE> bytes;
    bool operator==(const Value &other) const { return type==other.type && bytes==other.bytes; }
};
using Values=std::map<std::wstring,Value>;

static Values ReadValues(const wchar_t *path)
{
    HKEY key=NULL;
    LONG result=RegOpenKeyExW(HKEY_CURRENT_USER,path,0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&key);
    if (result==ERROR_FILE_NOT_FOUND) return {};
    Require(result==ERROR_SUCCESS,"Cannot inspect disposable registry fixture.");
    Values values;
    try
    {
        DWORD count=0,maxName=0,maxBytes=0;
        Require(RegQueryInfoKeyW(key,NULL,NULL,NULL,NULL,NULL,NULL,&count,&maxName,&maxBytes,NULL,NULL)==ERROR_SUCCESS,
            "Cannot enumerate disposable registry fixture.");
        Require(count<2048 && maxName<32768 && maxBytes<16*1024*1024,"Unexpected registry fixture size.");
        std::vector<wchar_t> name(static_cast<size_t>(maxName)+2);
        std::vector<BYTE> bytes(static_cast<size_t>(maxBytes)+2);
        for (DWORD index=0;index<count;++index)
        {
            DWORD length=static_cast<DWORD>(name.size()),size=static_cast<DWORD>(bytes.size()),type=0;
            Require(RegEnumValueW(key,index,name.data(),&length,NULL,&type,bytes.data(),&size)==ERROR_SUCCESS,
                "Cannot read disposable registry fixture value.");
            values.emplace(std::wstring(name.data(),length),Value{type,std::vector<BYTE>(bytes.begin(),bytes.begin()+size)});
        }
    }
    catch (...) { RegCloseKey(key);throw; }
    RegCloseKey(key);
    return values;
}

// The test owns this disposable profile. Restore all values in these exact
// evaluator keys, including absent values, after every child has retired.
class SavedKey
{
public:
    explicit SavedKey(const wchar_t *path):m_Path(path),m_Values(ReadValues(path)) {}
    ~SavedKey() { if (!m_Restored) Restore(); }
    SavedKey(const SavedKey &)=delete;
    SavedKey &operator=(const SavedKey &)=delete;
    bool Restore()
    {
        if (m_Restored) return true;
        try
        {
            Values current=ReadValues(m_Path.c_str());
            RegistryKey key(m_Path.c_str());
            for (const auto &entry:current)
            {
                LONG result=RegDeleteValueW(key.key,entry.first.c_str());
                if (result!=ERROR_SUCCESS && result!=ERROR_FILE_NOT_FOUND) return false;
            }
            for (const auto &entry:m_Values)
                if (RegSetValueExW(key.key,entry.first.c_str(),0,entry.second.type,entry.second.bytes.data(),
                    static_cast<DWORD>(entry.second.bytes.size()))!=ERROR_SUCCESS) return false;
            m_Restored=ReadValues(m_Path.c_str())==m_Values;
        }
        catch (...) { return false; }
        return m_Restored;
    }
private:
    std::wstring m_Path;
    Values m_Values;
    bool m_Restored=false;
};

static const wchar_t *kPreserved[]={
    L"PinnedItemsPath",L"MenuItems1",L"MenuItems2",L"MenuItems7",
    L"SkinC1",L"SkinVariationC1",L"SkinOptionsC1",
    L"SkinC2",L"SkinVariationC2",L"SkinOptionsC2",
    L"SkinW7",L"SkinVariationW7",L"SkinOptionsW7",
    L"CSMHotkey",L"WSMHotkey",L"WinKey",L"ShiftWin",
    L"SearchPrograms",L"SearchFiles",L"SearchPath",L"SearchTrack",
    L"AutoStart",L"EnableStartButton",L"CustomTaskbar"
};

static Values PreservedValues(const Values &values)
{
    Values result;
    for (const wchar_t *name:kPreserved)
    {
        auto found=values.find(name);
        result[name]=found==values.end()?Value{}:found->second;
    }
    return result;
}

static Values WatchedValues(const Values &values)
{
    Values result=PreservedValues(values);
    for (const auto &field:ExtremeMenuPresets::Fields)
    {
        auto found=values.find(field.key);
        result[field.key]=found==values.end()?Value{}:found->second;
    }
    for (const wchar_t *name:{L"PinnedPrograms",L"RecentPrograms"})
    {
        auto found=values.find(name);
        result[name]=found==values.end()?Value{}:found->second;
    }
    return result;
}

static void Seed(bool implicitModes,bool locked)
{
    Configure(2,2,2,96);
    RegistryKey settings(kSettings);
    for (const auto &field:ExtremeMenuPresets::Fields)
        WriteDword(settings.key,field.key,field.minimum);
    WriteDword(settings.key,L"MenuStyle",2);
    WriteDword(settings.key,L"SearchBox",1);
    WriteDword(settings.key,L"SearchDelay",137);
    WriteDword(settings.key,L"ProgramsWidth",37);
    WriteDword(settings.key,L"MinMainHeight",17);
    WriteDword(settings.key,L"MenuDelay",313);
    WriteDword(settings.key,L"MaxRecentPrograms",11);
    if (implicitModes)
    {
        RegDeleteValueW(settings.key,L"PinnedPrograms");
        RegDeleteValueW(settings.key,L"RecentPrograms");
    }
    else
    {
        WriteText(settings.key,L"PinnedPrograms",L"FastItems");
        WriteText(settings.key,L"RecentPrograms",L"Recent");
    }
    WriteMulti(settings.key,L"MenuItems1",L"Items=Fixture\nFixture.Command=computer\nFixture.Label=Preset preservation fixture\n");
    WriteMulti(settings.key,L"MenuItems2",L"Items=Fixture\nFixture.Command=computer\nFixture.Label=Preset preservation fixture\n");
    WriteMulti(settings.key,L"MenuItems7",L"Item1.Command=computer\nItem1.Settings=NOEXPAND\n");
    WriteText(settings.key,L"WinKey",L"Nothing");
    WriteText(settings.key,L"ShiftWin",L"Nothing");
    WriteDword(settings.key,L"CSMHotkey",MAKEWORD(VK_F11,HOTKEYF_CONTROL|HOTKEYF_ALT));
    WriteDword(settings.key,L"WSMHotkey",MAKEWORD(VK_F12,HOTKEYF_CONTROL|HOTKEYF_ALT));
    RegistryKey policy(kPolicy);
    if (locked)
    {
        WriteDword(policy.key,L"MenuStyle_State",0); // existing upstream "locked to value" contract
        WriteDword(policy.key,L"MenuStyle",2);
    }
    else
    {
        RegDeleteValueW(policy.key,L"MenuStyle_State");
        RegDeleteValueW(policy.key,L"MenuStyle");
    }
}

static DWORD_PTR Send(HWND window,UINT message,WPARAM wParam=0,LPARAM lParam=0)
{
    DWORD_PTR result=0;
    Require(SendMessageTimeoutW(window,message,wParam,lParam,SMTO_ABORTIFHUNG|SMTO_BLOCK|SMTO_ERRORONEXIT,5000,&result)!=0,
        "Native preset control did not respond.");
    return result;
}

struct ControlQuery { int id;HWND result=NULL; };
static BOOL CALLBACK FindControl(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<ControlQuery*>(parameter);
    if (GetDlgCtrlID(window)==query.id) { query.result=window;return FALSE; }
    return TRUE;
}

struct Panel
{
    HWND window=NULL,dialog=NULL,combo=NULL,list=NULL,stage=NULL,status=NULL;
};
static Panel GetPanel(HWND window,DWORD process)
{
    Panel panel;
    panel.window=window;
    struct Binding { int id;HWND *target; };
    Binding bindings[]={{IDC_EXTREME_PRESET,&panel.combo},{IDC_EXTREME_PRESET_VALUES,&panel.list},
        {IDC_EXTREME_PRESET_APPLY,&panel.stage},{IDC_EXTREME_PRESET_STATUS,&panel.status}};
    for (const auto &binding:bindings)
    {
        ControlQuery query={binding.id};
        EnumChildWindows(window,FindControl,reinterpret_cast<LPARAM>(&query));
        DWORD owner=0;
        GetWindowThreadProcessId(query.result,&owner);
        Require(query.result && owner==process && IsWindowVisible(query.result),"Native workspace control was not visible in the owned process.");
        *binding.target=query.result;
    }
    panel.dialog=GetParent(panel.combo);
    Require(panel.dialog && Send(panel.combo,CB_GETCOUNT)==ExtremeMenuPresets::PresetCount,"Native preset choices were incomplete.");
    Require(Send(panel.list,LVM_GETITEMCOUNT)==kRows,"Native preview did not expose every owned and retained field.");
    return panel;
}

// LVM_GETITEMTEXT is above WM_USER: Windows does not marshal LVITEM pointers
// between processes. Allocate data-only buffers in this exact owned child.
// No code is injected and no other process is inspected.
class RemoteText
{
public:
    explicit RemoteText(const Child &child):m_Process(child.process)
    {
        BOOL selfWow=FALSE,childWow=FALSE;
        Require(IsWow64Process(GetCurrentProcess(),&selfWow) && IsWow64Process(child.process,&childWow) && selfWow==childWow,
            "Preset evaluator and menu must have matching architecture.");
        m_Data=VirtualAllocEx(m_Process,NULL,sizeof(LVITEMW)+sizeof(wchar_t)*512,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        Require(m_Data!=NULL,"Cannot allocate native list-view read buffer.");
    }
    ~RemoteText() { if(m_Data) VirtualFreeEx(m_Process,m_Data,0,MEM_RELEASE); }
    RemoteText(const RemoteText &)=delete;
    RemoteText &operator=(const RemoteText &)=delete;

    std::wstring Read(HWND list,int row,int column)
    {
        wchar_t buffer[512]={};
        LVITEMW item={};
        item.mask=LVIF_TEXT;item.iSubItem=column;item.cchTextMax=_countof(buffer);
        item.pszText=reinterpret_cast<wchar_t*>(static_cast<BYTE*>(m_Data)+sizeof(item));
        SIZE_T bytes=0;
        Require(WriteProcessMemory(m_Process,item.pszText,buffer,sizeof(buffer),&bytes) && bytes==sizeof(buffer) &&
            WriteProcessMemory(m_Process,m_Data,&item,sizeof(item),&bytes) && bytes==sizeof(item),
            "Cannot prepare native list-view read buffer.");
        DWORD_PTR length=Send(list,LVM_GETITEMTEXTW,row,reinterpret_cast<LPARAM>(m_Data));
        Require(length<_countof(buffer),"Native preview text exceeded read buffer.");
        Require(ReadProcessMemory(m_Process,item.pszText,buffer,sizeof(buffer),&bytes) && bytes==sizeof(buffer),
            "Cannot read native workspace preview text.");
        return std::wstring(buffer,std::find(buffer,buffer+_countof(buffer),L'\0'));
    }
private:
    HANDLE m_Process;
    void *m_Data=NULL;
};

using Column=std::array<std::wstring,kRows>;
static Column ReadColumn(const Child &child,const Panel &panel,int column)
{
    RemoteText text(child);
    Column result;
    for (int row=0;row<kRows;++row)
    {
        result[row]=text.Read(panel.list,row,column);
        Require(!result[row].empty(),"Native workspace preview contained an empty field.");
    }
    return result;
}

static std::wstring Status(const Panel &panel)
{
    wchar_t text[1024]={};
    Send(panel.status,WM_GETTEXT,_countof(text),reinterpret_cast<LPARAM>(text));
    return text;
}

struct PromptQuery { DWORD process;HWND result=NULL; };
static BOOL CALLBACK FindPrompt(HWND window,LPARAM parameter)
{
    auto &query=*reinterpret_cast<PromptQuery*>(parameter);
    DWORD process=0;
    GetWindowThreadProcessId(window,&process);
    if (process==query.process && IsWindowVisible(window) && GetDlgItem(window,IDYES) && GetDlgItem(window,IDNO))
    {
        query.result=window;return FALSE;
    }
    return TRUE;
}

static bool Finish(Child &child,HWND window,bool save,bool expectPrompt)
{
    Require(PostMessageW(window,WM_COMMAND,save?IDOK:IDCANCEL,0)!=0,"Cannot close native settings dialog.");
    bool observed=false;
    if (expectPrompt)
    {
        ULONGLONG begin=GetTickCount64();
        while (GetTickCount64()-begin<10000)
        {
            PromptQuery query={child.pid};
            EnumWindows(FindPrompt,reinterpret_cast<LPARAM>(&query));
            if (query.result)
            {
                observed=true;
                Require(PostMessageW(query.result,WM_COMMAND,IDNO,0)!=0,"Cannot decline saving staged native settings.");
                break;
            }
            if (WaitForSingleObject(child.process,50)==WAIT_OBJECT_0) break;
        }
        Require(observed,"Cancel did not present the upstream unsaved-changes prompt.");
    }
    Require(WaitForSingleObject(child.process,10000)==WAIT_OBJECT_0,"Native settings did not close within deadline.");
    Require(CloseChild(child),"Native settings process did not retire cleanly.");
    return observed;
}

static void AppendColumn(std::ostringstream &out,const Column &column)
{
    out<<'[';
    for (int i=0;i<kRows;++i)
    {
        if(i)out<<',';
        out<<ExtremeEvidence::Quote(column[i].c_str());
    }
    out<<']';
}
}

static int RunPresetRegression(const fs::path &reportPath)
{
    using namespace ExtremePresetRegression;
    Require(ExtremeEvaluation::IsDisposableMachine(),"Preset regression requires a disposable environment.");
    Require(reportPath.is_absolute(),"Preset report path must be absolute.");
    fs::create_directories(reportPath.parent_path());
    SavedKey savedSettings(kSettings);
    SavedKey savedRoot(L"Software\\OpenShell\\StartMenu");
    SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    SavedKey savedPolicy(kPolicy);
    PrepareFixtures();
    std::ostringstream scenarios,failures;
    int count=0,failed=0;
    for (int scenario=0;scenario<9;++scenario)
    {
        const bool policy=scenario==8;
        const bool save=!policy && (scenario&1)!=0;
        const int preset=policy?0:scenario/2;
        const bool implicitModes=(preset&1)==0;
        std::wstring name=policy?L"policy-lock-rejects-all":
            L"preset-"+std::to_wstring(preset+1)+(save?L"-save-reopen":L"-cancel-reopen");
        Child child;
        Column before={},proposed={},after={},reopened={};
        bool staged=false,previewUnchanged=false,stageUnpersisted=false,retained=false,restored=false,preserved=false;
        bool prompt=false,policyDisabled=false,policyRejected=false,ownedPersisted=false;
        std::string error;
        try
        {
            Seed(implicitModes,policy);
            Values seeded=ReadValues(kSettings);
            Values watched=WatchedValues(seeded),unrelated=PreservedValues(seeded);
            child=Launch(g_Directory/L"StartMenu.exe",L"-testworkspace");
            HWND window=WaitWindow(child,L"#32770");
            Require(window!=NULL,"Native workspace dialog did not open.");
            Panel panel=GetPanel(window,child.pid);
            before=ReadColumn(child,panel,1);
            Require(Send(panel.combo,CB_SETCURSEL,preset)==static_cast<DWORD_PTR>(preset),"Cannot select native workspace preset.");
            Send(panel.dialog,WM_COMMAND,MAKEWPARAM(IDC_EXTREME_PRESET,CBN_SELCHANGE),reinterpret_cast<LPARAM>(panel.combo));
            proposed=ReadColumn(child,panel,2);
            previewUnchanged=ReadColumn(child,panel,1)==before && WatchedValues(ReadValues(kSettings))==watched;
            Require(previewUnchanged,"Selecting a preset changed settings before staging.");
            if (policy)
            {
                policyDisabled=!IsWindowEnabled(panel.stage);
                Require(policyDisabled,"Policy-locked field did not disable native staging.");
                // Exercise adapter preflight even if a command bypasses the disabled button.
                Send(panel.dialog,WM_COMMAND,MAKEWPARAM(IDC_EXTREME_PRESET_APPLY,BN_CLICKED),reinterpret_cast<LPARAM>(panel.stage));
                after=ReadColumn(child,panel,1);
                policyRejected=after==before && WatchedValues(ReadValues(kSettings))==watched &&
                    Status(panel).find(L"Preset blocked.")==0;
                Require(policyRejected,"Policy-locked native stage was not rejected atomically.");
                Finish(child,window,false,false);
            }
            else
            {
                Require(IsWindowEnabled(panel.stage)!=FALSE,"Synthetic fixture unexpectedly blocked staging.");
                Require(before!=proposed,"Fixture did not differ from the selected preset.");
                Send(panel.stage,BM_CLICK);
                after=ReadColumn(child,panel,1);
                // A menu-style change posts a host tab refresh, which may replace
                // the status text before this process reads it. Verify actual
                // table values; the pre-stage table must already differ.
                staged=true;
                for (int row=0;row<ExtremeMenuPresets::FIELD_COUNT;++row) staged=staged && after[row]==proposed[row];
                Require(staged,"Native staging did not apply the values shown in its own preview.");
                retained=after[ExtremeMenuPresets::FIELD_COUNT]==before[ExtremeMenuPresets::FIELD_COUNT] &&
                    after[ExtremeMenuPresets::FIELD_COUNT+1]==before[ExtremeMenuPresets::FIELD_COUNT+1];
                Require(retained,"Native staging changed the retained pinned/recent modes.");
                stageUnpersisted=WatchedValues(ReadValues(kSettings))==watched;
                Require(stageUnpersisted,"Staging saved settings before the user chose OK.");
                prompt=Finish(child,window,save,!save);
                Values closed=ReadValues(kSettings);
                preserved=PreservedValues(closed)==unrelated;
                Require(preserved,"Save/cancel altered an unrelated custom menu, skin, pinned path, hotkey or scope.");
                if (save)
                {
                    ownedPersisted=true;
                    for (const auto &field:ExtremeMenuPresets::Fields)
                        ownedPersisted=ownedPersisted && closed.find(field.key)!=closed.end();
                    Require(ownedPersisted,"OK did not persist every staged native setting.");
                }
                else Require(WatchedValues(closed)==watched,"Cancel/No changed a pre-dialog registry value.");

                child=Launch(g_Directory/L"StartMenu.exe",L"-testworkspace");
                window=WaitWindow(child,L"#32770");
                Require(window!=NULL,"Native workspace dialog did not reopen.");
                panel=GetPanel(window,child.pid);
                reopened=ReadColumn(child,panel,1);
                restored=reopened==(save?after:before);
                Require(restored,save?"Reopened native values differed from the saved preset.":"Cancel/No did not restore the pre-dialog effective values.");
                Finish(child,window,false,false);
                preserved=PreservedValues(ReadValues(kSettings))==unrelated;
                Require(preserved,"Reopening changed unrelated preserved settings.");
            }
        }
        catch (const std::exception &exception) { error=exception.what(); }
        if (child.process && !CloseChild(child) && error.empty()) error="Native preset child cleanup was not graceful.";
        if(count++)scenarios<<',';
        scenarios<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"presetIndex\":"<<preset
            <<",\"mode\":"<<ExtremeEvidence::Quote(policy?"policy":save?"save":"cancel")
            <<",\"retainedModesInitiallyDefault\":"<<(implicitModes?"true":"false")
            <<",\"previewUnchanged\":"<<(previewUnchanged?"true":"false")
            <<",\"nativeStageApplied\":"<<(staged?"true":"false")
            <<",\"stageNotPersisted\":"<<(stageUnpersisted?"true":"false")
            <<",\"retainedModesPreserved\":"<<(retained?"true":"false")
            <<",\"cancelPromptObserved\":"<<(prompt?"true":"false")
            <<",\"ownedValuesPersisted\":"<<(ownedPersisted?"true":"false")
            <<",\"reopenedValuesMatch\":"<<(restored?"true":"false")
            <<",\"unrelatedValuesPreserved\":"<<(preserved?"true":"false")
            <<",\"policyDisabledButton\":"<<(policyDisabled?"true":"false")
            <<",\"policyRejectedAtomically\":"<<(policyRejected?"true":"false")
            <<",\"beforeCurrent\":";
        AppendColumn(scenarios,before);
        scenarios<<",\"proposed\":";AppendColumn(scenarios,proposed);
        scenarios<<",\"stagedCurrent\":";AppendColumn(scenarios,after);
        scenarios<<",\"reopenedCurrent\":";AppendColumn(scenarios,reopened);
        scenarios<<",\"passed\":"<<(error.empty()?"true":"false")<<"}";
        if(!error.empty())
        {
            if(failed++)failures<<',';
            failures<<"{\"scenario\":"<<ExtremeEvidence::Quote(name.c_str())<<",\"reason\":"<<ExtremeEvidence::Quote(error)<<"}";
        }
    }
    bool cleanup=savedSettings.Restore();
    cleanup=savedRoot.Restore() && cleanup;
    cleanup=savedShared.Restore() && cleanup;
    cleanup=savedPolicy.Restore() && cleanup;
    if(!cleanup)
    {
        if(failed++)failures<<',';
        failures<<"{\"scenario\":\"fixture-cleanup\",\"reason\":\"Disposable registry fixture restoration failed.\"}";
    }
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"native settings controls, registry persistence and reopen; not physical shell acceptance\""
        <<",\"expectedScenarios\":9,\"ownedFieldCount\":"<<ExtremeMenuPresets::FIELD_COUNT
        <<",\"retainedFieldCount\":2,\"unrelatedFieldCount\":"<<_countof(kPreserved)
        <<",\"fixtureValuesRestored\":"<<(cleanup?"true":"false")
        <<",\"scenarios\":["<<scenarios.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save native preset regression report.");
    return failed?1:0;
}
