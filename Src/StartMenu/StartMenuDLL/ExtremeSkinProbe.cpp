// Diagnostic branch only: final2304 loader plus retained-upstream resource observer.
#include "stdafx.h"
#include "StartMenuDLL.h"
#include "SkinManager.h"
#include "ItemManager.h"
#include "Settings.h"
#include "ExtremeEvaluation.h"
#include "ExtremeEvidence.h"
#include "ExtremeUpstreamSkinProbe.h"

extern "C" __declspec(dllexport) int WINAPI ExtremeProbeSkins(const wchar_t *reportPath)
{
    if(!ExtremeEvaluation::IsDisposableMachine() || !reportPath || !*reportPath) return 2;
    WaitDllInitThread();
    HRESULT com=CoInitialize(NULL);
    InitManagers(true);
    std::ostringstream compatibility;
    bool passed=ExtremeUpstreamSkinProbe::Run(compatibility);
    CloseManagers(true);
    DWORD error=ERROR_SUCCESS;
    DWORD gdiAfter=ExtremeUpstreamSkinProbe::Gdi(error);
    if(SUCCEEDED(com)) CoUninitialize();
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"productSourceCommit\":\"2304b86b70465c832a708cf37615c9d6fa5c0209\""
        <<",\"productSourceTree\":\"190d87f97590cc6b483cc0ae3f8ef63762b2c260\""
        <<",\"diagnosticSourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"Diagnostic DLL observer over unchanged final2304 loader/parser and delivered original resource bytes; not the delivered DLL binary.\""
        <<",\"closeManagersCalled\":true,\"gdiAfterCloseManagers\":"<<gdiAfter<<",\"gdiAfterCloseSamplingError\":"<<error
        <<",\"compatibility\":"<<compatibility.str()<<"}";
    if(!ExtremeEvidence::Write(reportPath,report.str())) return 3;
    return passed && error==ERROR_SUCCESS?0:1;
}
