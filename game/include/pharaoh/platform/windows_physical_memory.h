#ifndef PHARAOH_PLATFORM_WINDOWS_PHYSICAL_MEMORY_H
#define PHARAOH_PLATFORM_WINDOWS_PHYSICAL_MEMORY_H

#include <stdint.h>

/* Native 0x004CFF20: the available physical memory (dwAvailPhys) from
   GlobalMemoryStatus (IAT 0x0056F02C). The native fills the record at
   0x00E39108, which only it reads; the C uses a local record. */
uint32_t pharaoh_windows_available_physical_memory(void);

#endif
