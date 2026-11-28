#include <windows.h>
#include "report.h"
#include "dkom.h"
#include "sysinfo.h"
#include "ntdll.h"

DWORD WINAPI DaisyThread(LPVOID lpParam)
{
    if (!ReportOpen())
    {
        return 0;
    }

    ReportBlossom(L"d41sy.dll injected into PID %lu", GetCurrentProcessId());

    if (!NtdllStartup())
    {
        ReportFail(L"d41sy.dll: ntdll startup failed");
        ReportClose();
        return 0;
    }

    ULONG64 kernelBase = SysinfoGetKernelBase();
    if (kernelBase != 0)
    {
        DkomDumpProcess(kernelBase, GetCurrentProcessId());
    }

    ReportClose();
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
    if (fdwReason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hinstDLL);
        CreateThread(NULL, 0, DaisyThread, NULL, 0, NULL);
    }
    return TRUE;
}
