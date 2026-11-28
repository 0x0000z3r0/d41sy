#pragma once

#include <windows.h>
#include <stdint.h>

BOOL DriverOpen(void);
void DriverClose(void);

BOOL DriverReadUint8(uintptr_t address, uint8_t* buffer);
BOOL DriverReadUint16(uintptr_t address, uint16_t* buffer);
BOOL DriverReadUint32(uintptr_t address, uint32_t* buffer);
BOOL DriverReadUint64(uintptr_t address, uint64_t* buffer);
BOOL DriverReadMemory(uintptr_t address, void* buffer, size_t size);

BOOL DriverWriteUint8(uintptr_t address, uint8_t value);
BOOL DriverWriteUint16(uintptr_t address, uint16_t value);
BOOL DriverWriteUint32(uintptr_t address, uint32_t value);
BOOL DriverWriteUint64(uintptr_t address, uint64_t value);
