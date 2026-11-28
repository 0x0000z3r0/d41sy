#pragma once

#include <windows.h>
#include <stddef.h>

#pragma pack(push, 1)
typedef struct _PS_PROTECTION {
    union {
        UCHAR Level;
        struct {
            UCHAR Type   : 3;
            UCHAR Audit  : 1;
            UCHAR Signer : 4;
        };
    };
} PS_PROTECTION, *PPS_PROTECTION;

// Windows 10 21H2 (19044) x64
typedef struct _KPROCESS_19044 {
    UCHAR Padding_0x00[0x28];
    ULONG64 DirectoryTableBase; // 0x28
    UCHAR Padding_0x30[0x2F4];
    ULONG UserTime;             // 0x324
    ULONG KernelTime;           // 0x328
    UCHAR Padding_0x32C[0x10C];
} KPROCESS_19044;

typedef struct _EPROCESS_19044 {
    KPROCESS_19044 Pcb;                     // 0x000
    UCHAR Padding_0x438[0x8];               // 0x438
    ULONG64 UniqueProcessId;                // 0x440
    LIST_ENTRY ActiveProcessLinks;          // 0x448
    UCHAR Padding_0x458[0x60];              // 0x458
    ULONG64 Token;                          // 0x4b8 (EX_FAST_REF)
    UCHAR Padding_0x4C0[0xE0];              // 0x4c0
    LARGE_INTEGER CreateTime;               // 0x5a0
    UCHAR ImageFileName[15];                // 0x5a8
    UCHAR Padding_0x5B7[0x39];              // 0x5b7
    ULONG ActiveThreads;                    // 0x5f0
    UCHAR Padding_0x5F4[0x286];             // 0x5f4
    PS_PROTECTION Protection;               // 0x87a
} EPROCESS_19044;
#pragma pack(pop)

BOOL DkomDumpProcess(ULONG64 kernelBase, DWORD targetPid);
