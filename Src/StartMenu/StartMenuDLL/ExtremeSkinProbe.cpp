// UXUI-Extreme: exercise the actual MenuSkin parser/resources, never a visual mockup.
#include "stdafx.h"
#include "StartMenuDLL.h"
#include "SkinManager.h"
#include "ItemManager.h"
#include "Settings.h"
#include "ExtremeEvaluation.h"
#include "ExtremeEvidence.h"
#include <sstream>

// C ABI is used only by the isolated, separate-process evaluator.
extern "C" __declspec(dllexport) int WINAPI ExtremeProbeSkins(const wchar_t *reportPath)
{
    if (!ExtremeEvaluation::IsDisposableMachine() || !reportPath || !*reportPath) return 2;
    WaitDllInitThread();
    HRESULT com=CoInitialize(NULL);
    InitManagers(true);
    const wchar_t *names[]={L"Extreme Workshop",L"Extreme Foundry",L"Extreme Slate"};
    const COLORREF expected[]={RGB(238,236,229),RGB(36,41,45),RGB(232,237,241)};
    const wchar_t *variationNames[3][3]={{L"Cobalt",L"Olive",L"Oxblood"},{L"Copper",L"Patina",L"Graphite"},{L"Blue",L"Stone",L"Dusk"}};
    const COLORREF variationBackgrounds[3][3]={
        {RGB(238,236,229),RGB(236,236,221),RGB(239,232,222)},
        {RGB(36,41,45),RGB(34,44,45),RGB(40,41,45)},
        {RGB(232,237,241),RGB(237,234,227),RGB(41,44,56)}};
    const int dpis[]={96,120,144,168,192,216,240};
    std::ostringstream results, failures;
    int resultCount=0, failCount=0;
    DWORD gdiBefore=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for (int family=0;family<3;family++)
    {
        for (int type=0;type<MenuSkin::SKIN_TYPE_COUNT;type++)
        {
            for (int dpi:dpis)
            {
                MenuSkin skin;
                bool loaded=skin.LoadMenuSkin(names[family],L"",L"",static_cast<MenuSkin::TSkinType>(type),LOADMENU_RESOURCES,dpi);
                std::wstring error=MenuSkin::s_SkinError;
                bool metrics=loaded && skin.Dpi==dpi;
                if (loaded && type!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
                    metrics=metrics && skin.ItemSettings[MenuSkin::COLUMN1_ITEM].font!=NULL
                        && skin.ItemSettings[MenuSkin::COLUMN1_ITEM].textMetrics.tmHeight>0
                        && skin.Main_background==expected[family];
                bool ok=loaded && metrics && skin.Variations.size()==3;
                if (resultCount++) results<<',';
                results<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])
                    <<",\"style\":"<<type<<",\"dpi\":"<<dpi<<",\"variation\":\"default\",\"loaded\":"
                    <<(loaded?"true":"false")<<",\"contractPassed\":"<<(ok?"true":"false")
                    <<",\"variationCount\":"<<skin.Variations.size()
                    <<",\"backgroundColorref\":"<<(type==MenuSkin::SKIN_TYPE_ALL_PROGRAMS?0:skin.Main_background)
                    <<",\"error\":"<<ExtremeEvidence::Quote(error.c_str())<<"}";
                if (!ok)
                {
                    if (failCount++) failures<<',';
                    failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type
                        <<",\"dpi\":"<<dpi<<",\"reason\":"<<ExtremeEvidence::Quote(error.empty()?L"native metrics, palette, or variation contract failed":error.c_str())<<"}";
                }
                // A fresh object avoids accepting a cached resource from another style.
                auto variations=skin.Variations;
                for (const auto &variation:variations)
                {
                    MenuSkin variant;
                    bool variantLoaded=variant.LoadMenuSkin(names[family],variation.second.labelEn,L"",static_cast<MenuSkin::TSkinType>(type),LOADMENU_RESOURCES,dpi);
                    int variationIndex=-1;
                    for (int i=0;i<3;i++)
                        if (variation.second.labelEn==variationNames[family][i]) variationIndex=i;
                    bool variantOk=variantLoaded && variationIndex>=0 && variant.Dpi==dpi;
                    if (variantOk && type!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
                        variantOk=variant.Main_background==variationBackgrounds[family][variationIndex];
                    if (resultCount++) results<<',';
                    results<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type<<",\"dpi\":"<<dpi
                        <<",\"variation\":"<<ExtremeEvidence::Quote(variation.second.labelEn)
                        <<",\"loaded\":"<<(variantLoaded?"true":"false")<<",\"contractPassed\":"<<(variantOk?"true":"false")
                        <<",\"error\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError)<<"}";
                    if (!variantOk)
                    {
                        if (failCount++) failures<<',';
                        failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"reason\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError[0]?MenuSkin::s_SkinError:L"native variation palette or identity mismatch")<<"}";
                    }
                }
            }
        }
    }
    // Exercise condition ordering and combined overrides through the actual parser.
    // These cases catch resources that look correct only in their default state.
    const wchar_t *optionCases[]={
        L"COLOR_TEXT=563412\nCOLOR_ACCENTTEXT=EFCDAB\n",
        L"SYSTEM_COLORS=1\nTEXTURE=1\nGRADIENTS=1\n",
        L"TYPE_SMALL=0\nTYPE_MEDIUM=0\nTYPE_LARGE=1\nDENSITY_COMPACT=0\nDENSITY_COMFORTABLE=0\nDENSITY_TOUCH=1\n"};
    const wchar_t *optionNames[]={L"combined-colour-overrides",L"system-colour-fallback",L"large-type-touch-spacing"};
    for (int family=0;family<3;family++)
        for (int type=0;type<MenuSkin::SKIN_TYPE_COUNT;type++)
            for (int dpi:{96,144,192,240})
                for (int test=0;test<3;test++)
                {
                    MenuSkin baseline,option;
                    bool baseLoaded=baseline.LoadMenuSkin(names[family],L"",L"",static_cast<MenuSkin::TSkinType>(type),LOADMENU_RESOURCES,dpi);
                    bool loaded=option.LoadMenuSkin(names[family],L"",optionCases[test],static_cast<MenuSkin::TSkinType>(type),LOADMENU_RESOURCES,dpi);
                    int item=type==MenuSkin::SKIN_TYPE_ALL_PROGRAMS?MenuSkin::SUBMENU_ITEM:MenuSkin::COLUMN1_ITEM;
                    bool ok=baseLoaded && loaded;
                    if (ok && test==0)
                        ok=option.ItemSettings[item].textColors[0]==RGB(0x12,0x34,0x56)
                            && option.ItemSettings[item].textColors[1]==RGB(0xAB,0xCD,0xEF);
                    if (ok && test==1)
                    {
                        ok=option.ItemSettings[item].textColors[0]==GetSysColor(COLOR_MENUTEXT);
                        if (type!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS) ok=ok && option.Main_background==GetSysColor(COLOR_MENU);
                        for (const auto &state:option.Options)
                            if (state.name==L"TEXTURE" || state.name==L"GRADIENTS") ok=ok && !state.bValue;
                    }
                    if (ok && test==2)
                        ok=option.ItemSettings[item].textMetrics.tmHeight>baseline.ItemSettings[item].textMetrics.tmHeight
                            && option.ItemSettings[item].textPadding.top+option.ItemSettings[item].textPadding.bottom
                                >baseline.ItemSettings[item].textPadding.top+baseline.ItemSettings[item].textPadding.bottom;
                    if (resultCount++) results<<',';
                    results<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type<<",\"dpi\":"<<dpi
                        <<",\"optionCase\":"<<ExtremeEvidence::Quote(optionNames[test])<<",\"loaded\":"<<(loaded?"true":"false")
                        <<",\"contractPassed\":"<<(ok?"true":"false")<<"}";
                    if (!ok)
                    {
                        if (failCount++) failures<<',';
                        failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type<<",\"dpi\":"<<dpi
                            <<",\"optionCase\":"<<ExtremeEvidence::Quote(optionNames[test])<<",\"reason\":"
                            <<ExtremeEvidence::Quote(MenuSkin::s_SkinError[0]?MenuSkin::s_SkinError:L"native option-state metrics or colours differ")<<"}";
                    }
                }
    DWORD gdiAfter=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    CloseManagers(true);
    if (SUCCEEDED(com)) CoUninitialize();
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"method\":\"native MenuSkin::LoadMenuSkin with resources; no fallback\","
        <<"\"resultCount\":"<<resultCount<<",\"gdiBefore\":"<<gdiBefore<<",\"gdiAfter\":"<<gdiAfter
        <<",\"results\":["<<results.str()<<"],\"failures\":["<<failures.str()<<"]}";
    if (!ExtremeEvidence::Write(reportPath,report.str())) return 3;
    return failCount?1:0;
}
