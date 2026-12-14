#include "runtime/CrtStackProbe.h"

uintptr_t CrtStackProbe(uintptr_t callerStackPointer,
                                  uint32_t byteCount)
{
    uintptr_t probeAddress = callerStackPointer;

    while (byteCount >= 0x1000u) {
        probeAddress -= 0x1000u;
        byteCount -= 0x1000u;
        (void)*(volatile const uint32_t *)probeAddress;
    }

    probeAddress -= byteCount;
    (void)*(volatile const uint32_t *)probeAddress;
    return probeAddress;
}
