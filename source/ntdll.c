#include "ntdll.h"
#include "report.h"

PNtQuerySystemInformation g_NtQuerySystemInformation = NULL;

BOOL NtdllStartup(void)
{
    HMODULE hNtDll = GetModuleHandleW(L"ntdll.dll");
    if (!hNtDll)
    {
        ReportFail(L"Failed to get ntdll.dll handle.");
        return FALSE;
    }

    g_NtQuerySystemInformation = (PNtQuerySystemInformation)GetProcAddress(hNtDll, "NtQuerySystemInformation");
    if (!g_NtQuerySystemInformation)
    {
        ReportFail(L"Failed to resolve NtQuerySystemInformation.");
        return FALSE;
    }

    ReportSuccess(L"ntdll module started");
    return TRUE;
}
