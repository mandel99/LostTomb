#include "pharaoh/platform/windows_physical_memory.h"

#include <windows.h>

/* Complete typed translation of Pharaoh.exe 0x004CFF20. */
uint32_t pharaoh_windows_available_physical_memory(void)
{
    MEMORYSTATUS memory = { 0 };
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    return memory.dwAvailPhys;
}
