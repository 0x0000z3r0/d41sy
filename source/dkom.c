#include "dkom.h"
#include "driver.h"
#include "report.h"
#include <stdio.h>

BOOL DkomDumpProcess(ULONG64 kernelBase, DWORD targetPid)
{
    if (kernelBase == 0)
    {
        ReportFail(L"invalid kernel base");
        return FALSE;
    }

    if (!DriverOpen())
    {
        return FALSE;
    }

    // 1. Load ntoskrnl.exe locally to find the offset of PsInitialSystemProcess
    HMODULE hNtoskrnl = LoadLibraryExW(L"ntoskrnl.exe", NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!hNtoskrnl)
    {
        ReportFail(L"failed to load ntoskrnl.exe locally: %lu", GetLastError());
        DriverClose();
        return FALSE;
    }

    FARPROC pPsInitialSystemProcess = GetProcAddress(hNtoskrnl, "PsInitialSystemProcess");
    if (!pPsInitialSystemProcess)
    {
        ReportFail(L"failed to find PsInitialSystemProcess in ntoskrnl.exe");
        FreeLibrary(hNtoskrnl);
        DriverClose();
        return FALSE;
    }

    // Calculate the actual address in the live kernel
    ULONG64 offsetPsInitialSystemProcess = (ULONG64)pPsInitialSystemProcess - (ULONG64)hNtoskrnl;
    ULONG64 livePsInitialSystemProcess = kernelBase + offsetPsInitialSystemProcess;
    FreeLibrary(hNtoskrnl);

    ReportInfo(L"PsInitialSystemProcess pointer at 0x%llX", livePsInitialSystemProcess);

    // 2. Read the pointer to get the System EPROCESS
    ULONG64 systemEProcess = 0;
    if (!DriverReadUint64(livePsInitialSystemProcess, &systemEProcess) || systemEProcess == 0)
    {
        ReportFail(L"failed to read System EPROCESS address");
        DriverClose();
        return FALSE;
    }

    ReportSuccess(L"System EPROCESS at 0x%llX", systemEProcess);

    // 3. Walk the ActiveProcessLinks list
    ULONG64 currentEProcess = systemEProcess;
    ULONG64 startEProcess = systemEProcess;

    int count = 0;
    do
    {
        // Read the entire EPROCESS structure in one go for efficiency
        EPROCESS_19044 eprocess;
        if (!DriverReadMemory(currentEProcess, &eprocess, sizeof(EPROCESS_19044)))
        {
            ReportFail(L"failed to read EPROCESS at 0x%llX", currentEProcess);
            break;
        }

        if (eprocess.UniqueProcessId == targetPid)
        {
            WCHAR wImageName[32];
            MultiByteToWideChar(CP_ACP, 0, (LPCCH)eprocess.ImageFileName, -1, wImageName, 32);

            // EX_FAST_REF masks out the lower 4 bits (which are used for the reference count)
            ULONG64 actualToken = eprocess.Token & ~0xF;

        ReportBlossom(L"found target process in EPROCESS list!");
        ReportBlossom(L"PID: %4llu | %-15ws | Tkn: 0x%llX | CR3: 0x%llX | Thds: %lu | PPL: %u",
            eprocess.UniqueProcessId,
            wImageName,
            actualToken,
            eprocess.Pcb.DirectoryTableBase,
            eprocess.ActiveThreads,
            eprocess.Protection.Level);

            DriverClose();
            return TRUE;
        }

        count++;

        // Stop if we've read an unreasonable number of processes (prevent infinite loop on corrupted list)
        if (count > 1000)
        {
            ReportFail(L"too many processes, list might be corrupted");
            break;
        }

        // Get the next EPROCESS address from ActiveProcessLinks.Flink
        ULONG64 nextListEntry = (ULONG64)eprocess.ActiveProcessLinks.Flink;
        if (nextListEntry == 0)
        {
            ReportFail(L"next list entry is null");
            break;
        }

        // Calculate the next EPROCESS address
        currentEProcess = nextListEntry - offsetof(EPROCESS_19044, ActiveProcessLinks);

    } while (currentEProcess != startEProcess);

    ReportFail(L"target process %lu not found in EPROCESS list", targetPid);

    DriverClose();
    return FALSE;
}
