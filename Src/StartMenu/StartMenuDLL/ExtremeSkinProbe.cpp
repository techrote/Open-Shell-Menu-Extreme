// UXUI-Extreme: exercise the actual MenuSkin parser/resources, never a visual mockup.
#include "stdafx.h"
#include "StartMenuDLL.h"
#include "SkinManager.h"
#include "ItemManager.h"
#include "Settings.h"
#include "ExtremeEvaluation.h"
#include "ExtremeEvidence.h"
#include <sstream>


namespace
{
    int ArrowScale(int value,int dpi) { return (value*dpi+48)/96; }

    bool BitmapExtent(const MenuBitmap &bitmap,int width,int height)
    {
        BITMAP info={0};
        return bitmap.GetBitmap()!=NULL && GetObject(bitmap.GetBitmap(),sizeof(info),&info)==sizeof(info)
            && info.bmWidth==width && info.bmHeight==height;
    }

    bool ArrowExtent(const MenuSkin::ItemDrawSettings &item,int width,int height)
    {
        return item.arrSize.cx==width && item.arrSize.cy==height
            && BitmapExtent(item.bmpArrow,width,height*2);
    }

    // UXUI-Extreme: check the authored integer DPI resources, not the upstream 96/144 fallback.
    bool NativeArrowContract(const MenuSkin &skin,int type,int dpi)
    {
        const int width=ArrowScale(6,dpi),height=ArrowScale(8,dpi),pager=ArrowScale(8,dpi);
        bool ok=ArrowExtent(skin.ItemSettings[MenuSkin::SUBMENU_ITEM],width,height)
            && skin.Submenu_pager_arrow_Size.cx==pager && skin.Submenu_pager_arrow_Size.cy==pager
            && BitmapExtent(skin.Submenu_pager_arrows,pager*2,pager*2);
        if (type!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
        {
            ok=ok && ArrowExtent(skin.ItemSettings[MenuSkin::COLUMN1_ITEM],width,height)
                && ArrowExtent(skin.ItemSettings[MenuSkin::COLUMN2_ITEM],width,height)
                && skin.Search_arrow_size.cx==width && skin.Search_arrow_size.cy==height
                && BitmapExtent(skin.Search_arrow,width,height*2)
                && skin.Main_pager_arrow_Size.cx==pager && skin.Main_pager_arrow_Size.cy==pager
                && BitmapExtent(skin.Main_pager_arrows,pager*2,pager*2)
                // MenuPaint deliberately selects fixed 16/20 px search-icon cells at every DPI.
                && BitmapExtent(skin.Search_bitmap,80,36);
        }
        if (type==MenuSkin::SKIN_TYPE_WIN7)
        {
            ok=ok && ArrowExtent(skin.ItemSettings[MenuSkin::SHUTDOWN_BUTTON],width,height)
                && ArrowExtent(skin.ItemSettings[MenuSkin::SHUTDOWN_BUTTON_SEARCH],width,height)
                && ArrowExtent(skin.ItemSettings[MenuSkin::SHUTDOWN_BUTTON_JUMP],width,height)
                && skin.Scrollbar_arrows_size.cx==pager && skin.Scrollbar_arrows_size.cy==pager
                && BitmapExtent(skin.Scrollbar_arrows,pager*2,pager*3);
        }
        return ok;
    }

    DWORD SampleGdiObjects(DWORD &samplingError)
    {
        GdiFlush();
        SetLastError(ERROR_SUCCESS);
        const DWORD count=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        const DWORD error=GetLastError();
        if (count==0 && error!=ERROR_SUCCESS) samplingError=error;
        return count;
    }
}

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
    DWORD gdiSamplingError=ERROR_SUCCESS;
    DWORD gdiBefore=SampleGdiObjects(gdiSamplingError);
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
                bool arrows=loaded && NativeArrowContract(skin,type,dpi);
                bool ok=loaded && metrics && arrows && skin.Variations.size()==3;
                if (resultCount++) results<<',';
                results<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])
                    <<",\"style\":"<<type<<",\"dpi\":"<<dpi<<",\"variation\":\"default\",\"loaded\":"
                    <<(loaded?"true":"false")<<",\"contractPassed\":"<<(ok?"true":"false")
                    <<",\"arrowContractPassed\":"<<(arrows?"true":"false")
                    <<",\"variationCount\":"<<skin.Variations.size()
                    <<",\"backgroundColorref\":"<<(type==MenuSkin::SKIN_TYPE_ALL_PROGRAMS?0:skin.Main_background)
                    <<",\"error\":"<<ExtremeEvidence::Quote(error.c_str())<<"}";
                if (!ok)
                {
                    if (failCount++) failures<<',';
                    failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type
                        <<",\"dpi\":"<<dpi<<",\"reason\":"<<ExtremeEvidence::Quote(error.empty()?L"native metrics, palette, arrow DPI, or variation contract failed":error.c_str())<<"}";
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
                    bool variantArrows=variantLoaded && NativeArrowContract(variant,type,dpi);
                    bool variantOk=variantLoaded && variantArrows && variationIndex>=0 && variant.Dpi==dpi;
                    if (variantOk && type!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
                        variantOk=variant.Main_background==variationBackgrounds[family][variationIndex];
                    if (resultCount++) results<<',';
                    results<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"style\":"<<type<<",\"dpi\":"<<dpi
                        <<",\"variation\":"<<ExtremeEvidence::Quote(variation.second.labelEn)
                        <<",\"loaded\":"<<(variantLoaded?"true":"false")<<",\"contractPassed\":"<<(variantOk?"true":"false")
                        <<",\"arrowContractPassed\":"<<(variantArrows?"true":"false")
                        <<",\"error\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError)<<"}";
                    if (!variantOk)
                    {
                        if (failCount++) failures<<',';
                        failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])<<",\"reason\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError[0]?MenuSkin::s_SkinError:L"native variation palette, identity, or arrow DPI mismatch")<<"}";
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
    DWORD gdiAfter=SampleGdiObjects(gdiSamplingError);
    // UXUI-Extreme: InitManagers owns asynchronous icon caches. One initial before/after
    // sample cannot distinguish those from skin lifetime. Warm the entire exact matrix,
    // then repeat it three times without mutating settings or accepting a cached skin.
    DWORD gdiRounds[4]={0};
    int lifetimeLoadCount=0,lifetimeLoadFailures=0;
    std::ostringstream lifetimeRounds;
    for (int round=0;round<4;round++)
    {
        const int roundStartLoads=lifetimeLoadCount,roundStartFailures=lifetimeLoadFailures;
        for (int family=0;family<3;family++)
            for (int type=0;type<MenuSkin::SKIN_TYPE_COUNT;type++)
                for (int dpi:dpis)
                    for (int variation=-1;variation<3;variation++)
                    {
                        // Both an explicit Reset and the destructor run before the sample.
                        MenuSkin skin;
                        const wchar_t *name=variation<0?L"":variationNames[family][variation];
                        bool loaded=skin.LoadMenuSkin(names[family],name,L"",static_cast<MenuSkin::TSkinType>(type),LOADMENU_RESOURCES,dpi);
                        lifetimeLoadCount++;
                        if (!loaded)
                        {
                            lifetimeLoadFailures++;
                            if (failCount++) failures<<',';
                            failures<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])
                                <<",\"style\":"<<type<<",\"dpi\":"<<dpi
                                <<",\"variation\":"<<ExtremeEvidence::Quote(variation<0?L"default":name)
                                <<",\"lifetimeRound\":"<<round<<",\"reason\":"
                                <<ExtremeEvidence::Quote(MenuSkin::s_SkinError[0]?MenuSkin::s_SkinError:L"native lifetime load failed")<<"}";
                        }
                        skin.Reset();
                    }
        gdiRounds[round]=SampleGdiObjects(gdiSamplingError);
        if (round) lifetimeRounds<<',';
        lifetimeRounds<<"{\"round\":"<<round<<",\"warmup\":"<<(round==0?"true":"false")
            <<",\"loads\":"<<lifetimeLoadCount-roundStartLoads
            <<",\"loadFailures\":"<<lifetimeLoadFailures-roundStartFailures
            <<",\"gdiObjects\":"<<gdiRounds[round];
        if (round) lifetimeRounds<<",\"deltaFromPrevious\":"<<static_cast<long>(gdiRounds[round])-static_cast<long>(gdiRounds[round-1]);
        lifetimeRounds<<"}";
    }
    // This is a bounded regression gate, not a proof of zero lifetime leaks. Four
    // handles per round are tolerated for asynchronous shell-cache activity; growth
    // beyond that allowance in every measured round fails and requires investigation.
    const long gdiRoundTolerance=4;
    bool repeatedGrowth=true;
    for (int round=1;round<4;round++)
    {
        repeatedGrowth=repeatedGrowth
            && static_cast<long>(gdiRounds[round])-static_cast<long>(gdiRounds[round-1])>gdiRoundTolerance;
    }
    CloseManagers(true);
    DWORD gdiAfterManagers=SampleGdiObjects(gdiSamplingError);
    const bool samplesValid=gdiSamplingError==ERROR_SUCCESS;
    if (!samplesValid || repeatedGrowth)
    {
        if (failCount++) failures<<',';
        failures<<"{\"check\":\"bounded-skin-gdi-lifetime\",\"reason\":"
            <<ExtremeEvidence::Quote(!samplesValid?L"GetGuiResources failed; see lifetime.sampleErrorCode":
                L"GDI objects grew beyond tolerance in all three identical post-warmup rounds")<<"}";
    }
    if (SUCCEEDED(com)) CoUninitialize();
    const bool lifetimePassed=samplesValid && !repeatedGrowth && lifetimeLoadFailures==0;
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"method\":\"native MenuSkin::LoadMenuSkin with resources; no fallback\","
        <<"\"resultCount\":"<<resultCount<<",\"gdiBefore\":"<<gdiBefore<<",\"gdiAfter\":"<<gdiAfter
        <<",\"gdiAfterCloseManagers\":"<<gdiAfterManagers
        <<",\"lifetime\":{\"method\":\"one complete warmup and three identical fresh-object load/reset rounds\","
        <<"\"measuredRounds\":3,\"loadsPerRound\":336,\"totalLoads\":"<<lifetimeLoadCount
        <<",\"loadFailures\":"<<lifetimeLoadFailures<<",\"roundGrowthTolerance\":"<<gdiRoundTolerance
        <<",\"samplesValid\":"<<(samplesValid?"true":"false")
        <<",\"sampleErrorCode\":"<<gdiSamplingError
        <<",\"repeatedGrowth\":"<<(repeatedGrowth?"true":"false")
        <<",\"postWarmupNetGrowth\":"<<static_cast<long>(gdiRounds[3])-static_cast<long>(gdiRounds[0])
        <<",\"contractPassed\":"<<(lifetimePassed?"true":"false")
        <<",\"limitation\":\"bounded load/reset regression only; background shell caches remain active; physical shell lifecycle is separate\","
        <<"\"rounds\":["<<lifetimeRounds.str()<<"]}"
        <<",\"results\":["<<results.str()<<"],\"failures\":["<<failures.str()<<"]}";
    if (!ExtremeEvidence::Write(reportPath,report.str())) return 3;
    return failCount?1:0;
}
