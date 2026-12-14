#include "platform/WindowsPhysicalMemory.h"

#include <windows.h>

/* Complete typed translation of Pharaoh.exe 0x004CFF20. */
uint32_t WindowsAvailablePhysicalMemory(void)
{
    MEMORYSTATUS memory = { 0 };
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    return memory.dwAvailPhys;
}
