#include "sysinfo.h"
#include "report.h"
#include "ntdll.h"

typedef struct _SYSTEM_MODULE {
    HANDLE               Section;
    PVOID                MappedBase;
    PVOID                ImageBaseAddress;
    ULONG                ImageSize;
    ULONG                Flags;
    USHORT               LoadOrderIndex;
    USHORT               InitOrderIndex;
    USHORT               LoadCount;
    USHORT               OffsetToFileName;
    UCHAR                Name[256];
} SYSTEM_MODULE, *PSYSTEM_MODULE;

typedef struct _SYSTEM_MODULE_INFORMATION {
    ULONG                ModulesCount;
    SYSTEM_MODULE        Modules[1];
} SYSTEM_MODULE_INFORMATION, *PSYSTEM_MODULE_INFORMATION;

ULONG64 SysinfoGetKernelBase(void)
{
    if (!g_NtQuerySystemInformation)
    {
        ReportFail(L"NtQuerySystemInformation is not initialized.");
        return 0;
    }

    static const ULONG SystemModuleInformation = 11;
    ULONG size = 0;
    LONG status = g_NtQuerySystemInformation(SystemModuleInformation, NULL, 0, &size);
    
    if (status != STATUS_INFO_LENGTH_MISMATCH) 
    {
        ReportFail(L"Initial NtQuerySystemInformation failed with status: 0x%X", status);
        return 0;
    }
    
    size += 1024;
    PSYSTEM_MODULE_INFORMATION pModInfo = (PSYSTEM_MODULE_INFORMATION)VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pModInfo) 
    {
        ReportFail(L"Failed to allocate memory for module information.");
        return 0;
    }

    status = g_NtQuerySystemInformation(SystemModuleInformation, pModInfo, size, &size);
    if (status != 0) 
    {
        ReportFail(L"Failed to get kernel base address. Status: 0x%X", status);
        VirtualFree(pModInfo, 0, MEM_RELEASE);
        return 0;
    }

    ULONG64 baseAddress = (ULONG64)pModInfo->Modules[0].ImageBaseAddress;
    
    char name[256];
    memset(name, 0, sizeof(name));
    memcpy(name, pModInfo->Modules[0].Name, 255);
    
    WCHAR wName[256];
    MultiByteToWideChar(CP_ACP, 0, name, -1, wName, 256);

    ReportSuccess(L"kernel name: %ws", wName);
    ReportSuccess(L"kernel base: 0x%llX", baseAddress);
    
    VirtualFree(pModInfo, 0, MEM_RELEASE);
    return baseAddress;
}
