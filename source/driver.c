#include "driver.h"
#include "report.h"

#define IOCTL_READ_ROUTINE  0x80002048
#define IOCTL_WRITE_ROUTINE 0x8000204C

typedef struct _MEMORY_OPERATION {
    uint8_t  gap1[8];
    uint64_t address;
    uint8_t  gap2[4];
    uint32_t offset;
    uint32_t size;
    uint32_t data;
    uint8_t  gap3[16];
} MEMORY_OPERATION, *PMEMORY_OPERATION;

static HANDLE g_hDevice = INVALID_HANDLE_VALUE;

BOOL DriverOpen(void)
{
    if (g_hDevice != INVALID_HANDLE_VALUE)
    {
        return TRUE;
    }

    g_hDevice = CreateFileW(
        L"\\\\.\\RTCore64",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (g_hDevice == INVALID_HANDLE_VALUE)
    {
        ReportFail(L"failed to open driver handle: %lu", GetLastError());
        return FALSE;
    }

    ReportSuccess(L"opened driver handle");
    return TRUE;
}

void DriverClose(void)
{
    if (g_hDevice != INVALID_HANDLE_VALUE)
    {
        CloseHandle(g_hDevice);
        g_hDevice = INVALID_HANDLE_VALUE;
    }
}

BOOL DriverReadUint8(uintptr_t address, uint8_t* buffer)
{
    if (g_hDevice == INVALID_HANDLE_VALUE) return FALSE;

    MEMORY_OPERATION operation;
    memset(&operation, 0, sizeof(operation));
    operation.address = address;
    operation.size = sizeof(uint8_t);
    if (!DeviceIoControl(g_hDevice, IOCTL_READ_ROUTINE, &operation, sizeof(operation), &operation, sizeof(operation), NULL, NULL))
    {
        return FALSE;
    }
    *buffer = (uint8_t)operation.data;
    return TRUE;
}

BOOL DriverReadUint16(uintptr_t address, uint16_t* buffer)
{
    if (g_hDevice == INVALID_HANDLE_VALUE) return FALSE;

    MEMORY_OPERATION operation;
    memset(&operation, 0, sizeof(operation));
    operation.address = address;
    operation.size = sizeof(uint16_t);
    if (!DeviceIoControl(g_hDevice, IOCTL_READ_ROUTINE, &operation, sizeof(operation), &operation, sizeof(operation), NULL, NULL))
    {
        return FALSE;
    }
    *buffer = (uint16_t)operation.data;
    return TRUE;
}

BOOL DriverReadUint32(uintptr_t address, uint32_t* buffer)
{
    if (g_hDevice == INVALID_HANDLE_VALUE) return FALSE;

    MEMORY_OPERATION operation;
    memset(&operation, 0, sizeof(operation));
    operation.address = address;
    operation.size = sizeof(uint32_t);
    if (!DeviceIoControl(g_hDevice, IOCTL_READ_ROUTINE, &operation, sizeof(operation), &operation, sizeof(operation), NULL, NULL))
    {
        return FALSE;
    }
    *buffer = operation.data;
    return TRUE;
}

BOOL DriverReadUint64(uintptr_t address, uint64_t* buffer)
{
    uint32_t low, high;
    if (!DriverReadUint32(address, &low)) return FALSE;
    if (!DriverReadUint32(address + 4, &high)) return FALSE;
    *buffer = ((uint64_t)high << 32) | low;
    return TRUE;
}

BOOL DriverReadMemory(uintptr_t address, void* buffer, size_t size)
{
    for (size_t i = 0; i < size; ++i)
    {
        if (!DriverReadUint8(address + i, (uint8_t*)buffer + i))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL DriverWriteUint8(uintptr_t address, uint8_t value)
{
    if (g_hDevice == INVALID_HANDLE_VALUE) return FALSE;

    MEMORY_OPERATION operation;
    memset(&operation, 0, sizeof(operation));
    operation.address = address;
    operation.size = sizeof(uint8_t);
    operation.data = value;
    if (!DeviceIoControl(g_hDevice, IOCTL_WRITE_ROUTINE, &operation, sizeof(operation), &operation, sizeof(operation), NULL, NULL))
    {
        return FALSE;
    }
    return TRUE;
}

BOOL DriverWriteUint16(uintptr_t address, uint16_t value)
{
    if (g_hDevice == INVALID_HANDLE_VALUE) return FALSE;

    MEMORY_OPERATION operation;
    memset(&operation, 0, sizeof(operation));
    operation.address = address;
    operation.size = sizeof(uint16_t);
    operation.data = value;
    if (!DeviceIoControl(g_hDevice, IOCTL_WRITE_ROUTINE, &operation, sizeof(operation), &operation, sizeof(operation), NULL, NULL))
    {
        return FALSE;
    }
    return TRUE;
}

BOOL DriverWriteUint32(uintptr_t address, uint32_t value)
{
    if (g_hDevice == INVALID_HANDLE_VALUE) return FALSE;

    MEMORY_OPERATION operation;
    memset(&operation, 0, sizeof(operation));
    operation.address = address;
    operation.size = sizeof(uint32_t);
    operation.data = value;
    if (!DeviceIoControl(g_hDevice, IOCTL_WRITE_ROUTINE, &operation, sizeof(operation), &operation, sizeof(operation), NULL, NULL))
    {
        return FALSE;
    }
    return TRUE;
}

BOOL DriverWriteUint64(uintptr_t address, uint64_t value)
{
    if (!DriverWriteUint32(address, (uint32_t)(value & 0xFFFFFFFF))) return FALSE;
    if (!DriverWriteUint32(address + 4, (uint32_t)(value >> 32))) return FALSE;
    return TRUE;
}
