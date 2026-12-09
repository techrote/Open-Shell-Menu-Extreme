// Diagnostic observer for retained upstream resources; no renderer behavior changes.
// Includes and manager lifetime are owned by ExtremeSkinProbe.cpp.
// SPDX-License-Identifier: MIT
#pragma once
#include <sstream>
#include <string>
#include <vector>

namespace ExtremeUpstreamSkinProbe
{
struct Resource
{
    const wchar_t *name;
    const wchar_t *file;
    int styles;
    int version;
    int variations;
};
static const Resource kResources[]={
    {L"Classic Skin",L"Classic Skin.skin",11,2,0},
    {L"Full Glass",L"Full Glass.skin",11,2,0},
    {L"Immersive",L"Immersive.skin",11,3,0},
    {L"Metro",L"Metro.skin",11,3,0},
    {L"Smoked Glass",L"Smoked Glass.skin",11,2,0},
    {L"Windows Aero",L"Windows Aero.skin",11,2,0},
    {L"Windows Basic",L"Windows Basic.skin",11,2,0},
    {L"Windows 8",L"Windows 8.skin",11,2,0},
    {L"Windows XP Luna",L"Windows XP Luna.skin",11,2,3},
    {L"Classic Skin",L"Classic Skin.skin7",4,2,0},
    {L"Immersive",L"Immersive.skin7",4,3,0},
    {L"Metallic",L"Metallic.skin7",4,2,0},
    {L"Metro",L"Metro.skin7",4,3,0},
    {L"Midnight",L"Midnight.skin7",4,3,0},
    {L"Windows Aero",L"Windows Aero.skin7",4,2,0},
    {L"Windows 8",L"Windows 8.skin7",4,2,0}
};
static const Resource kDefault={L"",L"<built-in>",15,1,0};
static const int kDpis[]={96,144,192};

struct Signature
{
    bool valid=false;
    std::wstring face;
    std::vector<long> values;
    bool operator==(const Signature &other) const { return valid && other.valid && face==other.face && values==other.values; }
};
static void WriteSignature(std::ostream &out,const Signature &value)
{
    out<<"{\"valid\":"<<(value.valid?"true":"false")<<",\"face\":"<<ExtremeEvidence::Quote(value.face.c_str())<<",\"values\":[";
    for(size_t i=0;i<value.values.size();++i) { if(i) out<<',';out<<value.values[i]; }
    out<<"]}";
}
static void BitmapFields(const MenuBitmap &bitmap,Signature &value)
{
    HBITMAP handle=bitmap.GetBitmap();
    BITMAP bits={};
    const bool present=handle!=NULL;
    const bool valid=!present || GetObject(handle,sizeof(bits),&bits)==sizeof(bits);
    value.valid=value.valid && valid;
    value.values.push_back(present?1:0);
    value.values.push_back(present?bits.bmWidth:0);
    value.values.push_back(present?bits.bmHeight:0);
    if(present) value.valid=value.valid && bits.bmWidth>0 && bits.bmHeight>0;
}
static Signature Describe(const MenuSkin &skin,int style,int dpi,int version)
{
    Signature value;
    const auto &item=skin.ItemSettings[style==MenuSkin::SKIN_TYPE_ALL_PROGRAMS?MenuSkin::SUBMENU_ITEM:MenuSkin::COLUMN1_ITEM];
    LOGFONT font={};
    value.valid=skin.SkinType==style && skin.Dpi==dpi && skin.Version==version
        && item.font!=NULL && GetObject(item.font,sizeof(font),&font)==sizeof(font)
        && item.textMetrics.tmHeight>0;
    value.face=font.lfFaceName;
    value.values={static_cast<long>(skin.SkinType),skin.Dpi,skin.Version,
        font.lfHeight,font.lfWidth,font.lfWeight,font.lfItalic,font.lfCharSet,font.lfQuality,
        item.textMetrics.tmHeight,item.textMetrics.tmAscent,item.textMetrics.tmDescent,
        item.textPadding.left,item.textPadding.top,item.textPadding.right,item.textPadding.bottom,
        static_cast<long>(skin.Submenu_background)};
    for(COLORREF color:item.textColors) value.values.push_back(static_cast<long>(color));
    BitmapFields(skin.Submenu_bitmap,value);
    BitmapFields(item.bmpSelection,value);
    if(style!=MenuSkin::SKIN_TYPE_ALL_PROGRAMS)
    {
        value.values.push_back(skin.TwoColumns?1:0);
        value.values.push_back(static_cast<long>(skin.Main_background));
        BitmapFields(skin.Main_bitmap,value);
    }
    return value;
}
static DWORD Gdi(DWORD &error)
{
    GdiFlush();
    SetLastError(ERROR_SUCCESS);
    DWORD count=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    DWORD current=GetLastError();
    if(!count && current!=ERROR_SUCCESS && error==ERROR_SUCCESS) error=current;
    return count;
}
static bool ResolvedFile(const Resource &resource,int style,std::wstring &resolved)
{
    if(!*resource.name) { resolved=style==MenuSkin::SKIN_TYPE_WIN7?L"<StartMenuDLL:SKIN#2>":L"<StartMenuDLL:SKIN#1>";return true; }
    resolved=resource.name;
    resolved+=style==MenuSkin::SKIN_TYPE_WIN7?L".skin7":L".skin";
    if(resolved!=resource.file) return false;
    wchar_t directory[_MAX_PATH]={};
    GetSkinsPath(directory);
    std::wstring path=directory;path+=resolved;
    DWORD attributes=GetFileAttributes(path.c_str());
    return attributes!=INVALID_FILE_ATTRIBUTES && (attributes&FILE_ATTRIBUTE_DIRECTORY)==0;
}
struct State
{
    std::ostringstream results,failures,rounds,metadata,transitions;
    int resultCount=0,failuresCount=0,nativeCalls=0,metadataCount=0,transitionCount=0;
    void Fail(const wchar_t *file,int style,const char *check,const std::wstring &error)
    {
        if(failuresCount++) failures<<',';
        failures<<"{\"resource\":"<<ExtremeEvidence::Quote(file)<<",\"style\":"<<style
            <<",\"check\":"<<ExtremeEvidence::Quote(check)<<",\"error\":"<<ExtremeEvidence::Quote(error.c_str())<<"}";
    }
    bool Load(MenuSkin &skin,const Resource &resource,const wchar_t *variation,int style,unsigned flags,int dpi)
    {
        ++nativeCalls;
        return skin.LoadMenuSkin(resource.name,variation,L"",static_cast<MenuSkin::TSkinType>(style),flags,dpi);
    }
    void Result(const Resource &resource,int style,int dpi,int round,const wchar_t *variation,int resourceId,MenuSkin &skin,bool loaded)
    {
        const std::wstring nativeError=MenuSkin::s_SkinError;
        std::wstring resolved;
        bool path=ResolvedFile(resource,style,resolved);
        Signature signature;
        if(loaded) signature=Describe(skin,style,dpi,resource.version);
        bool passed=loaded && path && nativeError.empty() && signature.valid && skin.Variations.size()==static_cast<size_t>(resource.variations);
        if(resultCount++) results<<',';
        results<<"{\"resource\":"<<ExtremeEvidence::Quote(resource.file)<<",\"resolvedResource\":"<<ExtremeEvidence::Quote(resolved.c_str())
            <<",\"builtIn\":"<<(!*resource.name?"true":"false")<<",\"style\":"<<style<<",\"dpi\":"<<dpi<<",\"round\":"<<round
            <<",\"variation\":"<<ExtremeEvidence::Quote(variation)<<",\"resourceId\":"<<resourceId
            <<",\"loaded\":"<<(loaded?"true":"false")<<",\"resolvedFileVerified\":"<<(path?"true":"false")
            <<",\"version\":"<<(loaded?skin.Version:0)<<",\"variationCount\":"<<skin.Variations.size()
            <<",\"nativeErrorEmpty\":"<<(nativeError.empty()?"true":"false")<<",\"nativeResourceFieldsValid\":"<<(signature.valid?"true":"false")<<",\"passed\":"<<(passed?"true":"false")
            <<",\"error\":"<<ExtremeEvidence::Quote(nativeError.c_str())<<"}";
        if(!passed) Fail(resource.file,style,"native-resource-load",nativeError);
    }
    void Batch(const Resource &resource,int round)
    {
        for(int style=0;style<MenuSkin::SKIN_TYPE_COUNT;++style)
            if(resource.styles&(1<<style))
                for(int dpi:kDpis)
                {
                    MenuSkin skin;
                    bool loaded=Load(skin,resource,L"",style,LOADMENU_RESOURCES,dpi);
                    Result(resource,style,dpi,round,L"default",!*resource.name && style==MenuSkin::SKIN_TYPE_WIN7?2:1,skin,loaded);
                    auto variations=skin.Variations;
                    skin.Reset();
                    for(const auto &variation:variations)
                    {
                        MenuSkin alternative;
                        bool success=Load(alternative,resource,variation.second.labelEn,style,LOADMENU_RESOURCES,dpi);
                        Result(resource,style,dpi,round,variation.second.labelEn,variation.first,alternative,success);
                        alternative.Reset();
                    }
                }
    }
    void MetadataTransition(const Resource &resource,int style)
    {
        MenuSkin reused,fresh;
        bool metadataLoaded=Load(reused,resource,L"",style,0,96);
        const std::wstring metadataError=MenuSkin::s_SkinError;
        const int item=style==MenuSkin::SKIN_TYPE_ALL_PROGRAMS?MenuSkin::SUBMENU_ITEM:MenuSkin::COLUMN1_ITEM;
        bool metadataValid=metadataLoaded && metadataError.empty() && reused.SkinType==style && reused.Dpi==96 && reused.Version==resource.version && reused.ItemSettings[item].font==NULL;
        bool reusedLoaded=Load(reused,resource,L"",style,LOADMENU_RESOURCES,96);
        const std::wstring reusedError=MenuSkin::s_SkinError;
        bool freshLoaded=Load(fresh,resource,L"",style,LOADMENU_RESOURCES,96);
        const std::wstring freshError=MenuSkin::s_SkinError;
        Signature reusedSignature,freshSignature;
        if(reusedLoaded) reusedSignature=Describe(reused,style,96,resource.version);
        if(freshLoaded) freshSignature=Describe(fresh,style,96,resource.version);
        bool equivalent=reusedLoaded && freshLoaded && reusedSignature==freshSignature;
        bool passed=metadataValid && reusedLoaded && freshLoaded && reusedError.empty() && freshError.empty() && equivalent;
        if(metadataCount++) metadata<<',';
        metadata<<"{\"resource\":"<<ExtremeEvidence::Quote(resource.file)<<",\"style\":"<<style
            <<",\"route\":"<<ExtremeEvidence::Quote(!*resource.name?"built-in-reset-and-reload":"named-resource-cache-key-transition")
            <<",\"nativeErrorsEmpty\":"<<(metadataError.empty() && reusedError.empty() && freshError.empty()?"true":"false")
            <<",\"metadataLoadedWithoutFont\":"<<(metadataValid?"true":"false")
            <<",\"resourceReloaded\":"<<(reusedLoaded?"true":"false")<<",\"freshResourceLoaded\":"<<(freshLoaded?"true":"false")
            <<",\"recordedFieldsEquivalent\":"<<(equivalent?"true":"false")<<",\"passed\":"<<(passed?"true":"false");
        if(!equivalent) { metadata<<",\"reusedSignature\":";WriteSignature(metadata,reusedSignature);metadata<<",\"freshSignature\":";WriteSignature(metadata,freshSignature); }
        metadata<<"}";
        if(!passed) Fail(resource.file,style,"metadata-to-resources",metadataError+L" | "+reusedError+L" | "+freshError);
        reused.Reset();fresh.Reset();
    }
    void StyleSequence(const Resource &resource)
    {
        MenuSkin reused;
        int prior=-1;
        for(int style:{0,1,3,0})
        {
            MenuSkin fresh;
            bool reusedLoaded=Load(reused,resource,L"",style,LOADMENU_RESOURCES,96);
            const std::wstring reusedError=MenuSkin::s_SkinError;
            bool freshLoaded=Load(fresh,resource,L"",style,LOADMENU_RESOURCES,96);
            const std::wstring freshError=MenuSkin::s_SkinError;
            Signature reusedSignature,freshSignature;
            if(reusedLoaded) reusedSignature=Describe(reused,style,96,resource.version);
            if(freshLoaded) freshSignature=Describe(fresh,style,96,resource.version);
            bool equivalent=reusedLoaded && freshLoaded && reusedSignature==freshSignature;
            bool passed=reusedLoaded && freshLoaded && reusedError.empty() && freshError.empty() && equivalent;
            if(transitionCount++) transitions<<',';
            transitions<<"{\"resource\":"<<ExtremeEvidence::Quote(resource.file)<<",\"fromStyle\":"<<prior<<",\"style\":"<<style
                <<",\"route\":"<<ExtremeEvidence::Quote(!*resource.name?"built-in-reset-and-reload":"named-resource-cache-key-transition")
                <<",\"nativeErrorsEmpty\":"<<(reusedError.empty() && freshError.empty()?"true":"false")
                <<",\"reusedLoaded\":"<<(reusedLoaded?"true":"false")<<",\"freshLoaded\":"<<(freshLoaded?"true":"false")
                <<",\"recordedFieldsEquivalent\":"<<(equivalent?"true":"false")<<",\"passed\":"<<(passed?"true":"false");
            if(!equivalent) { transitions<<",\"reusedSignature\":";WriteSignature(transitions,reusedSignature);transitions<<",\"freshSignature\":";WriteSignature(transitions,freshSignature); }
            transitions<<"}";
            if(!passed) Fail(resource.file,style,"reused-style-sequence",reusedError+L" | "+freshError);
            prior=style;fresh.Reset();
        }
        reused.Reset();
    }
};

static bool Run(std::ostringstream &report)
{
    State state;
    DWORD error=ERROR_SUCCESS,gdiBefore=Gdi(error),rounds[4]={};
    for(int round=0;round<4;++round)
    {
        const int before=state.resultCount,failures=state.failuresCount;
        for(const Resource &resource:kResources) state.Batch(resource,round);
        state.Batch(kDefault,round);
        rounds[round]=Gdi(error);
        if(round) state.rounds<<',';
        state.rounds<<"{\"round\":"<<round<<",\"warmup\":"<<(round==0?"true":"false")
            <<",\"loads\":"<<state.resultCount-before<<",\"failures\":"<<state.failuresCount-failures<<",\"gdiObjects\":"<<rounds[round];
        if(round) state.rounds<<",\"delta\":"<<static_cast<long>(rounds[round])-static_cast<long>(rounds[round-1]);
        state.rounds<<"}";
    }
    for(const Resource &resource:kResources)
    {
        for(int style=0;style<MenuSkin::SKIN_TYPE_COUNT;++style)
            if(resource.styles&(1<<style)) state.MetadataTransition(resource,style);
        if(resource.styles==11) state.StyleSequence(resource);
    }
    for(int style=0;style<MenuSkin::SKIN_TYPE_COUNT;++style) state.MetadataTransition(kDefault,style);
    state.StyleSequence(kDefault);
    DWORD gdiAfter=Gdi(error);
    bool repeatedGrowth=true;
    for(int i=1;i<4;++i) repeatedGrowth=repeatedGrowth && static_cast<long>(rounds[i])-static_cast<long>(rounds[i-1])>4;
    const long net=static_cast<long>(rounds[3])-static_cast<long>(rounds[0]);
    const long cacheGrowth=static_cast<long>(gdiAfter)-static_cast<long>(rounds[3]);
    bool lifetime=error==ERROR_SUCCESS && !repeatedGrowth && net<=4 && cacheGrowth<=4;
    if(!lifetime) state.Fail(L"<all>",-1,"bounded-gdi-lifetime",L"Sampling failed or post-warmup/reset GDI growth exceeded four objects.");
    if(state.resultCount!=564 || state.metadataCount!=38 || state.transitionCount!=40 || state.nativeCalls!=758)
        state.Fail(L"<all>",-1,"coverage-count",L"The supported default/variation/cache matrix is incomplete.");
    std::ostringstream inventory;
    int index=0;
    for(const Resource &resource:kResources)
    {
        if(index++) inventory<<',';
        inventory<<"{\"resource\":"<<ExtremeEvidence::Quote(resource.file)<<",\"name\":"<<ExtremeEvidence::Quote(resource.name)
            <<",\"version\":"<<resource.version<<",\"nativeVariations\":"<<resource.variations<<",\"supportedStyles\":[";
        bool comma=false;
        for(int style=0;style<4;++style) if(resource.styles&(1<<style)) { if(comma) inventory<<',';inventory<<style;comma=true; }
        inventory<<"],\"notApplicableStyles\":[";
        comma=false;
        for(int style=0;style<4;++style) if(!(resource.styles&(1<<style))) { if(comma) inventory<<',';inventory<<style;comma=true; }
        inventory<<"],\"notApplicableReason\":\"Named loader selects .skin7 only for style 2 and .skin for styles 0/1/3; unsupported file/style combinations were not attempted.\"}";
    }
    bool passed=state.failuresCount==0;
    report<<"{\"schemaVersion\":1,\"method\":\"direct native MenuSkin::LoadMenuSkin; named failures never replaced by a default skin\""
        <<",\"diskResources\":16,\"supportedDiskPairs\":34,\"builtInContexts\":4,\"notApplicableDiskPairs\":30"
        <<",\"dpis\":[96,144,192],\"dpiQualification\":\"requested loader DPI fixtures, not physical monitor transitions\""
        <<",\"builtInMethod\":\"Empty-name requests reset and reload; actual fields/font and immediate empty parser error are checked. No built-in cache-hit claim.\""
        <<",\"inventory\":["<<inventory.str()<<"],\"resultCount\":"<<state.resultCount<<",\"nativeLoadCalls\":"<<state.nativeCalls
        <<",\"results\":["<<state.results.str()<<"],\"metadataTransitions\":["<<state.metadata.str()<<"]"
        <<",\"styleSequenceResults\":["<<state.transitions.str()<<"]"
        <<",\"equivalenceFields\":\"identity, DPI, version, selected active LOGFONT and text-metric fields, text padding/colours, active bitmap presence/extents, and main columns/background only where applicable\""
        <<",\"signatureFieldOrder\":[\"SkinType\",\"Dpi\",\"Version\",\"lfHeight\",\"lfWidth\",\"lfWeight\",\"lfItalic\",\"lfCharSet\",\"lfQuality\",\"tmHeight\",\"tmAscent\",\"tmDescent\",\"textPadding.left\",\"textPadding.top\",\"textPadding.right\",\"textPadding.bottom\",\"Submenu_background\",\"textColors.normal\",\"textColors.selected\",\"textColors.disabled\",\"textColors.disabledSelected\",\"Submenu_bitmap.present\",\"Submenu_bitmap.width\",\"Submenu_bitmap.height\",\"bmpSelection.present\",\"bmpSelection.width\",\"bmpSelection.height\",\"TwoColumns\",\"Main_background\",\"Main_bitmap.present\",\"Main_bitmap.width\",\"Main_bitmap.height\"]"
        <<",\"signatureOptionalTail\":\"Indices 27 through 31 appear only outside AllPrograms; face records lfFaceName. Failed loads have valid=false and an empty vector.\""
        <<",\"lifetime\":{\"warmupRounds\":1,\"measuredRounds\":3,\"loadsPerRound\":141,\"rounds\":["<<state.rounds.str()<<"]"
        <<",\"gdiBefore\":"<<gdiBefore<<",\"gdiAfterProbe\":"<<gdiAfter<<",\"samplingError\":"<<error
        <<",\"allowedGrowth\":4,\"postWarmupNetGrowth\":"<<net<<",\"cacheStageGrowth\":"<<cacheGrowth
        <<",\"repeatedGrowth\":"<<(repeatedGrowth?"true":"false")<<",\"passed\":"<<(lifetime?"true":"false")<<"}"
        <<",\"failures\":["<<state.failures.str()<<"],\"passed\":"<<(passed?"true":"false")
        <<",\"limitation\":\"Bounded resource loading and recorded fresh/reused equivalence only; no full visual, physical DPI, all-option, shell lifecycle or arbitrary third-party skin qualification.\"}";
    return passed;
}
}
