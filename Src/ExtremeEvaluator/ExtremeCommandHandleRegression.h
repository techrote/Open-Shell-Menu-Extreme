// UXUI-Extreme: source-bound persistent-menu command handle ownership witness.
// Include after ExtremeSplitRegression.h. This never changes command scheduling.
// SPDX-License-Identifier: MIT
#pragma once

namespace ExtremeCommandHandleRegression
{
static DWORD StableHandles(const Child &child)
{
    DWORD previous=MAXDWORD;
    int repeats=0;
    ULONGLONG begin=GetTickCount64();
    do
    {
        Require(WaitForSingleObject(child.process,0)==WAIT_TIMEOUT,"Native command host exited while its handles were sampled.");
        DWORD count=0;
        Require(GetProcessHandleCount(child.process,&count)!=FALSE,"Cannot count exact native command-host handles.");
        if (count==previous) ++repeats;
        else { previous=count;repeats=0; }
        if (repeats>=5) return count;
        WaitForSingleObject(child.process,100);
    } while (GetTickCount64()-begin<5000);
    throw std::runtime_error("Native command-host handles did not settle for five consecutive samples.");
}
static DWORD Invoke(const Child &child,HWND window,const fs::path &sentinel,const fs::path &other,ULONGLONG began)
{
    using namespace ExtremeSplitRegression;
    Require(GetTickCount64()-began<180000,"Native command handle witness exceeded its bounded exercise time.");
    RequireOwned(child,window);
    std::error_code error;
    fs::remove(sentinel,error);
    Require(!error && !fs::exists(sentinel),"Cannot clear the exact prior command sentinel.");
    Require(!fs::exists(other),"An unrelated Alpha fixture was activated.");
    SetForegroundWindow(window);
    WaitItem(child,window,kSplit,true);
    KeepOpenCommand(child,window);
    ULONGLONG start=GetTickCount64();
    bool observed=false;
    do
    {
        RequireOwned(child,window);
        Require(!fs::exists(other),"Keep-open command activated an unrelated Alpha fixture.");
        if (ExtremeSearchRegression::ReadSmall(sentinel)==ExtremeSearchRegression::Observation(ExtremeSearchRegression::kBeta))
        {
            observed=true;break;
        }
        WaitForSingleObject(child.process,25);
    } while (GetTickCount64()-start<10000);
    Require(observed,"Keep-open command did not produce its fresh exact source-bound Beta sentinel.");
    RequireOwned(child,window);
    return StableHandles(child);
}
}

static int RunCommandHandleRegression(const fs::path &reportPath)
{
    using namespace ExtremeSplitRegression;
    using namespace ExtremeCommandHandleRegression;
    Require(ExtremeEvaluation::IsDisposableMachine(),"Command handle witness requires a disposable environment.");
    Require(reportPath.is_absolute(),"Command handle report path must be absolute.");
    fs::create_directories(reportPath.parent_path());
    ExtremeRegistryFixture::SavedKey savedSettings(L"Software\\OpenShell\\StartMenu\\Settings");
    ExtremeRegistryFixture::SavedKey savedRoot(L"Software\\OpenShell\\StartMenu");
    ExtremeRegistryFixture::SavedKey savedShared(L"Software\\OpenShell\\OpenShell\\Settings");
    ExtremeRegistryFixture::SavedKey savedSharedRoot(L"Software\\OpenShell\\OpenShell");
    Pointer pointer;
    FreshDirectory run;
    fs::create_directories(ExtremeSearchRegression::ProbeRoot());
    run.path=ExtremeSearchRegression::ProbeRoot()/(L"command-handles-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    Require(fs::create_directory(run.path),"Command handle fixture directory must be fresh.");
    run.created=true;
    Require(ExtremeEvidence::Write((run.path/L"OWNER").c_str(),std::string(EXTREME_SOURCE_ID)+"\n"),
        "Cannot own command handle fixture directory.");
    fs::path priorFixtures=g_Fixtures;
    Child child;
    HWND window=NULL;
    DWORD pid=0,initial=0,baseline=0,after=0;
    int warmups=0,commands=0,rounds=0;
    bool commandContract=false,childClosed=false,unrelatedAlpha=false;
    bool repeatedGrowth=false,bounded=false;
    long netGrowth=0;
    std::ostringstream observations,roundReport;
    std::string error;
    const fs::path sentinel=run.path/L"beta.json",other=run.path/L"alpha.json";
    try
    {
        ExtremeSplitRegression::Scenario scenario={L"command-handles-foundry-win7",1,2,true,false};
        ConfigureFixture(scenario,run.path,sentinel);
        // Exclude the separate upstream fader thread from this command-owner check.
        // This is a fixture setting only, restored with the other exact values.
        { RegistryKey settings(L"Software\\OpenShell\\StartMenu\\Settings");WriteDword(settings.key,L"MenuFadeSpeed",0); }
        pointer.Park();
        child=Launch(g_Directory/L"StartMenu.exe",L"-nohook");
        pid=child.pid;
        window=WaitWindow(child,L"OpenShell.CMenuContainer");
        Require(window!=NULL,"Actual persistent native command fixture did not become visible.");
        SetForegroundWindow(window);
        WaitItem(child,window,kSplit,true);
        initial=StableHandles(child);
        ULONGLONG began=GetTickCount64();
        for (int index=0;index<4;++index)
        {
            DWORD count=Invoke(child,window,sentinel,other,began);
            if (warmups++) observations<<',';
            observations<<"{\"phase\":\"warmup\",\"index\":"<<index+1<<",\"handles\":"<<count
                <<",\"exactSentinel\":true,\"menuRetained\":true}";
            after=count;
        }
        baseline=after;
        bool allRoundsGrow=true;
        for (int round=0;round<3;++round)
        {
            DWORD before=after;
            for (int index=0;index<16;++index)
            {
                after=Invoke(child,window,sentinel,other,began);
                ++commands;
                observations<<",{\"phase\":\"measured\",\"round\":"<<round+1<<",\"index\":"<<index+1
                    <<",\"handles\":"<<after<<",\"exactSentinel\":true,\"menuRetained\":true}";
            }
            long growth=static_cast<long>(after)-static_cast<long>(before);
            allRoundsGrow=allRoundsGrow && growth>4;
            if (rounds++) roundReport<<',';
            roundReport<<"{\"round\":"<<round+1<<",\"commands\":16,\"before\":"<<before
                <<",\"after\":"<<after<<",\"delta\":"<<growth<<"}";
        }
        unrelatedAlpha=fs::exists(other);
        Require(!unrelatedAlpha,"Unrelated Alpha sentinel appeared during the command lifetime witness.");
        commandContract=true;
        repeatedGrowth=allRoundsGrow;
        netGrowth=static_cast<long>(after)-static_cast<long>(baseline);
        bounded=!repeatedGrowth && netGrowth<=4;
    }
    catch(const std::exception &exception) { error=exception.what(); }
    std::error_code alphaStatus;
    unrelatedAlpha=fs::exists(other,alphaStatus);
    if(alphaStatus && error.empty()) error="Cannot inspect the unrelated Alpha sentinel.";
    if(child.process) childClosed=CloseChild(child);
    if(!childClosed && error.empty()) error="Native command fixture required forced retirement.";
    g_Fixtures=priorFixtures;
    bool restored=savedSettings.Restore();
    restored=savedRoot.Restore() && restored;
    restored=savedShared.Restore() && restored;
    restored=savedSharedRoot.Restore() && restored;
    bool filesRemoved=run.Remove(),pointerRestored=pointer.Restore();
    std::ostringstream failures;
    int failureCount=0;
    auto fail=[&](const char *check,const std::string &reason)
    {
        if(failureCount++) failures<<',';
        failures<<"{\"check\":"<<ExtremeEvidence::Quote(check)<<",\"reason\":"<<ExtremeEvidence::Quote(reason)<<"}";
    };
    if(!error.empty()) fail("native-command-exercise",error);
    if(!restored || !filesRemoved || !pointerRestored)
        fail("fixture-cleanup","Exact fixture values, owned files or pointer did not restore.");
    if(commandContract && !bounded)
        fail("bounded-native-command-handles","Repeated asynchronous commands retained process handles after warmup.");
    bool passed=commandContract && childClosed && restored && filesRemoved && pointerRestored && bounded && error.empty();
    std::ostringstream report;
    report<<"{\"schemaVersion\":1,\"sourceCommit\":"<<ExtremeEvidence::Quote(EXTREME_SOURCE_ID)
        <<",\"qualification\":\"GetProcessHandleCount in one persistent actual menu after source-bound Shift+Enter commands; no physical shell or plain-Enter qualification\""
        <<",\"plainEnterQualified\":false,\"menuFadeSpeedFixture\":0,\"processId\":"<<pid
        <<",\"expectedWarmups\":4,\"warmupsCompleted\":"<<warmups
        <<",\"expectedCommands\":48,\"commandsCompleted\":"<<commands
        <<",\"expectedRounds\":3,\"roundsCompleted\":"<<rounds
        <<",\"initialHandles\":"<<initial<<",\"postWarmupHandles\":"<<baseline<<",\"afterHandles\":"<<after
        <<",\"allowedNetGrowth\":4,\"netGrowth\":"<<netGrowth<<",\"repeatedGrowth\":"<<(repeatedGrowth?"true":"false")
        <<",\"commandContractPassed\":"<<(commandContract?"true":"false")
        <<",\"unrelatedAlphaActivated\":"<<(unrelatedAlpha?"true":"false")
        <<",\"nativeChildClosed\":"<<(childClosed?"true":"false")
        <<",\"fixtureValuesRestored\":"<<(restored?"true":"false")
        <<",\"fixtureFilesRemoved\":"<<(filesRemoved?"true":"false")<<",\"pointerRestored\":"<<(pointerRestored?"true":"false")
        <<",\"contractPassed\":"<<(passed?"true":"false")
        <<",\"rounds\":["<<roundReport.str()<<"],\"observations\":["<<observations.str()<<"],\"failures\":["<<failures.str()<<"]}";
    Require(ExtremeEvidence::Write(reportPath.c_str(),report.str()),"Cannot save native command handle report.");
    return passed?0:1;
}
