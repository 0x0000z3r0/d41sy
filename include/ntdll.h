#pragma once

#include <windows.h>
#include <winternl.h>

#define STATUS_INFO_LENGTH_MISMATCH ((LONG)0xC0000004)

typedef LONG (NTAPI *PNtQuerySystemInformation)(
    ULONG                    SystemInformationClass,
    PVOID                    SystemInformation,
    ULONG                    SystemInformationLength,
    PULONG                   ReturnLength
);

extern PNtQuerySystemInformation g_NtQuerySystemInformation;

BOOL NtdllStartup(void);
