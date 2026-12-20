#include "Modules/ModuleManager.h"
#if UE_BUILD_SHIPPING && PLATFORM_WINDOWS
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Windows/WindowsHWrapper.h"
#endif

class FHonglouModule final : public FDefaultGameModuleImpl
{
#if UE_BUILD_SHIPPING && PLATFORM_WINDOWS
    HANDLE Instance=nullptr;
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("RambleProbe"));
        const wchar_t* Name=Probe ? L"Local\\Honglou.Test.Walk.v1" : L"Local\\Honglou.Story.v1";
        Instance=::CreateMutexW(nullptr,false,Name);
        if (Instance && ::GetLastError()==ERROR_ALREADY_EXISTS)
        {
            ::CloseHandle(Instance);
            Instance=nullptr;
            if (!Probe)
            {
                if (HWND Existing=::FindWindowW(nullptr,L"紅樓入夢"))
                {
                    if (::IsIconic(Existing))::ShowWindowAsync(Existing,SW_RESTORE);
                    ::SetForegroundWindow(Existing);
                }
            }
            FPlatformMisc::RequestExitWithStatus(false,Probe?8:0);
        }
    }
    virtual void ShutdownModule() override
    {
        if (Instance) ::CloseHandle(Instance);
        Instance=nullptr;
        FDefaultGameModuleImpl::ShutdownModule();
    }
#endif
};
IMPLEMENT_PRIMARY_GAME_MODULE(FHonglouModule, Honglou, "Honglou");

