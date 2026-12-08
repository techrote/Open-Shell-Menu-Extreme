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
                    if (resultCount++) results<<',';
                    results<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type<<",\"dpi\":"<<dpi
                        <<",\"variation\":"<<ExtremeEvidence::Quote(variation.second.labelEn)
                        <<",\"loaded\":"<<(variantLoaded?"true":"false")<<",\"contractPassed\":"<<(variantLoaded?"true":"false")
                        <<",\"error\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError)<<"}";
                    if (!variantLoaded)
                    {
                        if (failCount++) failures<<',';
                        failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"reason\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError)<<"}";
                    }
                }
            }
        }
    }
    DWORD gdiAfter=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    CloseManagers(true);
    if (SUCCEEDED(com)) CoUninitialize();
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_COMMIT)
        <<",\"method\":\"native MenuSkin::LoadMenuSkin with resources; no fallback\","
        <<"\"resultCount\":"<<resultCount<<",\"gdiBefore\":"<<gdiBefore<<",\"gdiAfter\":"<<gdiAfter
        <<",\"results\":["<<results.str()<<"],\"failures\":["<<failures.str()<<"]}";
    if (!ExtremeEvidence::Write(reportPath,report.str())) return 3;
    return failCount?1:0;
}
