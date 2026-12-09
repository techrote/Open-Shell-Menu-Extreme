// UXUI-Extreme: exercise the actual MenuSkin parser/resources, never a visual mockup.
#include "stdafx.h"
#include "StartMenuDLL.h"
#include "SkinManager.h"
#include "ItemManager.h"
#include "Settings.h"
#include "ExtremeEvaluation.h"
#include "ExtremeEvidence.h"
#include "ExtremeUpstreamSkinProbe.h"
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

    struct SplitStateChecks
    {
        int items=0,states=0;
        bool geometry=true,alpha=true,flat=true,gradient=true,systemSelection=true;
        bool Passed() const { return geometry && alpha && flat && gradient && systemSelection; }
    };

    // UXUI-Extreme: MenuPaint offsets each half by state * sum(selSlicesY).
    // Check the native colourized, premultiplied DIB, including states that a
    // static menu image cannot exercise. This does not invoke a shutdown action.
    void CheckSplitAtlas(const MenuSkin::ItemDrawSettings &item,int dpi,bool shutdown,
        bool gradient,bool system,SplitStateChecks &checks)
    {
        checks.items++;
        const int third=ArrowScale(3,dpi),cell=third*3;
        DIBSECTION dib={0};
        bool geometry=item.bmpSelection.bIs32 && item.bmpSelection.GetBitmap()!=NULL
            && GetObject(item.bmpSelection.GetBitmap(),sizeof(dib),&dib)==sizeof(dib)
            && dib.dsBm.bmBits!=NULL && dib.dsBm.bmBitsPixel==32
            && dib.dsBm.bmWidth==cell*2 && dib.dsBm.bmHeight==cell*3;
        for (int slice:item.selSlicesX) geometry=geometry && slice==third;
        for (int slice:item.selSlicesY) geometry=geometry && slice==third;
        checks.geometry=checks.geometry && geometry;
        if (!geometry) return; // No sampling outside a malformed atlas.
        const BYTE *bits=static_cast<const BYTE*>(dib.dsBm.bmBits);
        auto pixel=[&](int x,int y) -> DWORD
        {
            const int row=dib.dsBmih.biHeight<0?y:dib.dsBm.bmHeight-1-y;
            return *reinterpret_cast<const DWORD*>(bits+row*dib.dsBm.bmWidthBytes+x*4);
        };
        for (int state=0;state<3;state++)
        {
            checks.states++;
            const bool transparent=!shutdown && state==0;
            for (int y=0;y<cell;y++)
                for (int x=0;x<cell*2;x++)
                {
                    const DWORD value=pixel(x,state*cell+y);
                    checks.alpha=checks.alpha && (transparent?value==0:(value>>24)==255);
                    if (!gradient) checks.flat=checks.flat && value==pixel(x,state*cell);
                }
            if (gradient && !transparent)
                for (int x:{cell/2,cell+cell/2})
                    checks.gradient=checks.gradient && pixel(x,state*cell)!=pixel(x,(state+1)*cell-1);
        }
        if (system)
        {
            const COLORREF color=GetSysColor(COLOR_HIGHLIGHT);
            const DWORD expected=0xFF000000u|(static_cast<DWORD>(GetRValue(color))<<16)
                |(static_cast<DWORD>(GetGValue(color))<<8)|GetBValue(color);
            for (int x:{cell/2,cell+cell/2})
                checks.systemSelection=checks.systemSelection && pixel(x,cell+cell/2)==expected;
        }
    }

    bool SplitStateRegression(const wchar_t *const *names,std::ostringstream &report)
    {
        const wchar_t *options[]={L"GRADIENTS=0\n",L"GRADIENTS=1\n",L"SYSTEM_COLORS=1\nGRADIENTS=1\nTEXTURE=1\n"};
        const wchar_t *modes[]={L"flat",L"gradient",L"system-colours"};
        int count=0,failed=0,itemCount=0,stateCount=0;
        std::ostringstream cases;
        for (int family=0;family<3;family++)
            for (int type=0;type<MenuSkin::SKIN_TYPE_COUNT;type++)
                for (int dpi:{96,120,144,168,192,216,240})
                    for (int mode=0;mode<3;mode++)
                    {
                        MenuSkin skin;
                        const bool loaded=skin.LoadMenuSkin(names[family],L"",options[mode],
                            static_cast<MenuSkin::TSkinType>(type),LOADMENU_RESOURCES,dpi);
                        SplitStateChecks checks;
                        if (loaded)
                        {
                            auto check=[&](int item,bool shutdown=false)
                            {
                                CheckSplitAtlas(skin.ItemSettings[item],dpi,shutdown,mode==1,mode==2,checks);
                            };
                            check(MenuSkin::SUBMENU_SPLIT);
                            check(MenuSkin::SUBMENU_SEPARATOR_SPLIT);
                            if (type!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
                            {
                                check(MenuSkin::COLUMN1_SPLIT);
                                check(MenuSkin::COLUMN2_SPLIT);
                            }
                            if (type==MenuSkin::SKIN_TYPE_WIN7)
                            {
                                check(MenuSkin::LIST_SPLIT);
                                check(MenuSkin::LIST_SEPARATOR_SPLIT);
                                check(MenuSkin::SHUTDOWN_BUTTON,true);
                                check(MenuSkin::SHUTDOWN_BUTTON_SEARCH,true);
                                check(MenuSkin::SHUTDOWN_BUTTON_JUMP,true);
                            }
                        }
                        const int expectedItems=type==MenuSkin::SKIN_TYPE_ALL_PROGRAMS?2:type==MenuSkin::SKIN_TYPE_WIN7?9:4;
                        const bool ok=loaded && skin.Dpi==dpi && checks.Passed()
                            && checks.items==expectedItems && checks.states==expectedItems*3;
                        itemCount+=checks.items;
                        stateCount+=checks.states;
                        if (!ok) failed++;
                        if (count++) cases<<',';
                        cases<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])
                            <<",\"style\":"<<type<<",\"dpi\":"<<dpi<<",\"mode\":"<<ExtremeEvidence::Quote(modes[mode])
                            <<",\"loaded\":"<<(loaded?"true":"false")<<",\"items\":"<<checks.items<<",\"states\":"<<checks.states
                            <<",\"geometryPassed\":"<<(checks.geometry?"true":"false")
                            <<",\"alphaPassed\":"<<(checks.alpha?"true":"false")
                            <<",\"flatPassed\":"<<(checks.flat?"true":"false")
                            <<",\"gradientPassed\":"<<(checks.gradient?"true":"false")
                            <<",\"systemSelectionPassed\":"<<(checks.systemSelection?"true":"false")
                            <<",\"contractPassed\":"<<(ok?"true":"false")
                            <<",\"error\":"<<ExtremeEvidence::Quote(MenuSkin::s_SkinError)<<"}";
                    }
        report<<"{\"method\":\"native loaded split DIB extents, alpha, flat/gradient rows and system selected colour\","
            <<"\"halvesPerAtlas\":2,\"statesPerAtlas\":3,\"normalMenuState\":\"transparent\",\"normalShutdownState\":\"opaque\","
            <<"\"resultCount\":"<<count<<",\"failureCount\":"<<failed<<",\"itemCount\":"<<itemCount<<",\"stateCount\":"<<stateCount
            <<",\"contractPassed\":"<<(failed==0?"true":"false")<<",\"results\":["<<cases.str()<<"]}";
        return failed==0;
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

    // UXUI-Extreme: exercise repeated use of one object. Fresh-object resource tests
    // cannot detect a cache key that omits the requested layout or load flags.
    bool CacheTransitionRegression(const wchar_t *const *names,std::ostringstream &report)
    {
        std::ostringstream cases;
        int count=0,failed=0;
        const int styles[]={MenuSkin::SKIN_TYPE_CLASSIC1,MenuSkin::SKIN_TYPE_CLASSIC1,
            MenuSkin::SKIN_TYPE_CLASSIC2,MenuSkin::SKIN_TYPE_CLASSIC2,
            MenuSkin::SKIN_TYPE_ALL_PROGRAMS,MenuSkin::SKIN_TYPE_CLASSIC1};
        for (int family=0;family<3;family++)
            for (int dpi:{96,192})
            {
                MenuSkin skin;
                for (int style:styles)
                {
                    bool loaded=skin.LoadMenuSkin(names[family],L"",L"",static_cast<MenuSkin::TSkinType>(style),LOADMENU_RESOURCES,dpi);
                    bool ok=loaded && skin.SkinType==style && skin.Dpi==dpi
                        && NativeArrowContract(skin,style,dpi);
                    if (ok && style!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
                        ok=skin.TwoColumns==(style==MenuSkin::SKIN_TYPE_CLASSIC2);
                    if (ok && style==MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
                        ok=skin.Main_bitmap.GetBitmap()==NULL;
                    if (!ok) failed++;
                    if (count++) cases<<',';
                    cases<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])
                        <<",\"sequence\":\"reuse-layout\",\"requestedStyle\":"<<style
                        <<",\"actualStyle\":"<<(loaded?static_cast<int>(skin.SkinType):-1)
                        <<",\"dpi\":"<<dpi<<",\"loaded\":"<<(loaded?"true":"false")
                        <<",\"contractPassed\":"<<(ok?"true":"false")<<"}";
                }
                MenuSkin flags;
                for (unsigned int requested:{0u,static_cast<unsigned int>(LOADMENU_RESOURCES),0u})
                {
                    bool loaded=flags.LoadMenuSkin(names[family],L"",L"",MenuSkin::SKIN_TYPE_CLASSIC1,requested,dpi);
                    bool resources=flags.Main_bitmap.GetBitmap()!=NULL
                        && flags.ItemSettings[MenuSkin::COLUMN1_ITEM].font!=NULL;
                    bool ok=loaded && flags.SkinType==MenuSkin::SKIN_TYPE_CLASSIC1 && flags.Dpi==dpi
                        && (requested?resources:!resources);
                    if (ok && requested) ok=NativeArrowContract(flags,MenuSkin::SKIN_TYPE_CLASSIC1,dpi);
                    if (!ok) failed++;
                    if (count++) cases<<',';
                    cases<<"{\"skin\":"<<ExtremeEvidence::Quote(names[family])
                        <<",\"sequence\":\"reuse-load-flags\",\"requestedFlags\":"<<requested
                        <<",\"resourcesPresent\":"<<(resources?"true":"false")
                        <<",\"dpi\":"<<dpi<<",\"loaded\":"<<(loaded?"true":"false")
                        <<",\"contractPassed\":"<<(ok?"true":"false")<<"}";
                }
            }
        report<<"{\"method\":\"same MenuSkin object across layouts and metadata/resource requests\","
            <<"\"resultCount\":"<<count<<",\"failureCount\":"<<failed
            <<",\"contractPassed\":"<<(failed==0?"true":"false")<<",\"results\":["<<cases.str()<<"]}";
        return failed==0;
    }

    struct TemporarySkinCopy
    {
        std::wstring path;
        bool created=false;
        ~TemporarySkinCopy() { if (created) DeleteFileW(path.c_str()); }
        bool Remove()
        {
            if (!created) return true;
            if (!DeleteFileW(path.c_str())) return false;
            created=false;
            return true;
        }
    };

    // The only mutated resource is a freshly copied, GUID-named DLL inside the
    // disposable evaluator. The original compiled six skins are never opened for writing.
    bool MissingMaskRegression(std::ostringstream &report,DWORD &samplingError)
    {
        TemporarySkinCopy fixture;
        std::wstring name,stage=L"create-guid",nativeError;
        DWORD fixtureError=ERROR_SUCCESS,gdiBefore=0,gdiAfter=0;
        bool patched=false,baseVerified=false,missingVerified=false,warmupFailedAsExpected=false;
        int expectedFailures=0;
        const int iterations=64;
        auto run=[&]() -> bool
        {
            GUID guid;
            HRESULT hr=CoCreateGuid(&guid);
            if (FAILED(hr)) { fixtureError=static_cast<DWORD>(hr); return false; }
            wchar_t guidText[40]={0};
            if (!StringFromGUID2(guid,guidText,_countof(guidText))) { fixtureError=ERROR_INVALID_DATA; return false; }
            name=std::wstring(L"Extreme Probe Missing Mask ")+guidText;
            wchar_t skinDirectory[_MAX_PATH]={0};
            GetSkinsPath(skinDirectory);
            const std::wstring source=std::wstring(skinDirectory)+L"Extreme Workshop.skin";
            fixture.path=std::wstring(skinDirectory)+name+L".skin";
            stage=L"copy-fresh-fixture";
            if (fixture.path.size()>=_MAX_PATH) { fixtureError=ERROR_FILENAME_EXCED_RANGE; return false; }
            if (!CopyFileW(source.c_str(),fixture.path.c_str(),TRUE)) { fixtureError=GetLastError(); return false; }
            fixture.created=true;
            if (!SetFileAttributesW(fixture.path.c_str(),FILE_ATTRIBUTE_NORMAL)) { fixtureError=GetLastError(); return false; }

            stage=L"verify-resource-identities";
            HMODULE resources=LoadLibraryExW(fixture.path.c_str(),NULL,LOAD_LIBRARY_AS_DATAFILE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
            if (!resources) { fixtureError=GetLastError(); return false; }
            baseVerified=FindResourceW(resources,MAKEINTRESOURCEW(501),RT_BITMAP)!=NULL;
            missingVerified=FindResourceW(resources,MAKEINTRESOURCEW(65535),RT_BITMAP)==NULL
                && FindResourceW(resources,MAKEINTRESOURCEW(65535),L"IMAGE")==NULL;
            const bool englishSkin=FindResourceExW(resources,L"SKIN",MAKEINTRESOURCEW(1),MAKELANGID(LANG_ENGLISH,SUBLANG_ENGLISH_US))!=NULL;
            FreeLibrary(resources);
            if (!baseVerified || !missingVerified || !englishSkin) { fixtureError=ERROR_INVALID_DATA; return false; }

            stage=L"patch-copied-skin-text";
            HANDLE update=BeginUpdateResourceW(fixture.path.c_str(),FALSE);
            if (!update) { fixtureError=GetLastError(); return false; }
            static const wchar_t text[]=L"\xFEFF" L"Version=3\r\nMain_bitmap=501\r\nMain_bitmap_mask=65535\r\n";
            if (!UpdateResourceW(update,L"SKIN",MAKEINTRESOURCEW(1),MAKELANGID(LANG_ENGLISH,SUBLANG_ENGLISH_US),
                const_cast<wchar_t*>(text),static_cast<DWORD>(sizeof(text)-sizeof(wchar_t))))
            {
                fixtureError=GetLastError();
                EndUpdateResourceW(update,TRUE);
                return false;
            }
            if (!EndUpdateResourceW(update,FALSE)) { fixtureError=GetLastError(); return false; }
            patched=true;

            auto expectedFailure=[&]() -> bool
            {
                MenuSkin skin;
                const bool loaded=skin.LoadMenuSkin(name.c_str(),L"",L"",MenuSkin::SKIN_TYPE_CLASSIC1,LOADMENU_RESOURCES,96);
                nativeError=MenuSkin::s_SkinError;
                skin.Reset();
                return !loaded && nativeError.find(L"65535")!=std::wstring::npos;
            };
            stage=L"warm-invalid-mask-path";
            warmupFailedAsExpected=expectedFailure();
            if (!warmupFailedAsExpected) { fixtureError=ERROR_INVALID_DATA; return false; }
            gdiBefore=SampleGdiObjects(samplingError);
            stage=L"repeat-invalid-mask-path";
            for (int i=0;i<iterations;i++)
                if (expectedFailure()) expectedFailures++;
            gdiAfter=SampleGdiObjects(samplingError);
            stage=L"completed";
            return expectedFailures==iterations
                && static_cast<long>(gdiAfter)-static_cast<long>(gdiBefore)<=4;
        };
        bool passed=run();
        const bool cleaned=fixture.Remove();
        if (!cleaned) { fixtureError=GetLastError(); stage=L"delete-fresh-fixture"; }
        passed=passed && cleaned && samplingError==ERROR_SUCCESS;
        report<<"{\"method\":\"copy compiled skin; patch only copied SKIN text to existing bitmap501 plus absent mask65535; native load/reset\","
            <<"\"fixture\":"<<ExtremeEvidence::Quote(name.c_str())
            <<",\"fixturePatched\":"<<(patched?"true":"false")
            <<",\"baseBitmapVerified\":"<<(baseVerified?"true":"false")
            <<",\"missingMaskVerified\":"<<(missingVerified?"true":"false")
            <<",\"warmupFailedAsExpected\":"<<(warmupFailedAsExpected?"true":"false")
            <<",\"iterations\":"<<iterations<<",\"expectedFailures\":"<<expectedFailures
            <<",\"gdiBefore\":"<<gdiBefore<<",\"gdiAfter\":"<<gdiAfter
            <<",\"gdiDelta\":"<<static_cast<long>(gdiAfter)-static_cast<long>(gdiBefore)
            <<",\"allowedGdiGrowth\":4,\"cleanupSucceeded\":"<<(cleaned?"true":"false")
            <<",\"stage\":"<<ExtremeEvidence::Quote(stage.c_str())<<",\"errorCode\":"<<fixtureError
            <<",\"nativeError\":"<<ExtremeEvidence::Quote(nativeError.c_str())
            <<",\"contractPassed\":"<<(passed?"true":"false")<<"}";
        return passed;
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
    std::ostringstream cacheTransitions,missingMask,splitStates;
    bool splitStatesPassed=SplitStateRegression(names,splitStates);
    if (!splitStatesPassed)
    {
        if (failCount++) failures<<',';
        failures<<"{\"check\":\"split-selection-state-atlases\",\"reason\":\"native split state geometry, alpha, flat/gradient fill, or system selected colour contract failed\"}";
    }
    bool cacheTransitionsPassed=CacheTransitionRegression(names,cacheTransitions);
    if (!cacheTransitionsPassed)
    {
        if (failCount++) failures<<',';
        failures<<"{\"check\":\"reused-skin-cache-transitions\",\"reason\":\"layout or metadata/resource request reused incompatible native skin state\"}";
    }
    bool missingMaskPassed=MissingMaskRegression(missingMask,gdiSamplingError);
    if (!missingMaskPassed)
    {
        if (failCount++) failures<<',';
        failures<<"{\"check\":\"invalid-mask-recovery\",\"reason\":\"native bad-mask failure, GDI release, or fresh-fixture cleanup contract failed\"}";
    }
    // Retained original resources share the same loader as the authored Extreme skins.
    std::ostringstream upstreamCompatibility;
    bool upstreamCompatibilityPassed=ExtremeUpstreamSkinProbe::Run(upstreamCompatibility);
    if (!upstreamCompatibilityPassed)
    {
        if (failCount++) failures<<',';
        failures<<"{\"check\":\"retained-upstream-skin-compatibility\",\"reason\":\"supported original resource loading, reset/reload equivalence, or bounded GDI lifetime failed\"}";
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
        <<",\"cacheTransitions\":"<<cacheTransitions.str()<<",\"invalidMask\":"<<missingMask.str()
        <<",\"splitStates\":"<<splitStates.str()
        <<",\"upstreamCompatibility\":"<<upstreamCompatibility.str()
        <<",\"results\":["<<results.str()<<"],\"failures\":["<<failures.str()<<"]}";
    if (!ExtremeEvidence::Write(reportPath,report.str())) return 3;
    return failCount?1:0;
}

