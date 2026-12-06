#include "pharaoh/runtime/crt_stack_probe.h"

uintptr_t pharaoh_crt_stack_probe(uintptr_t caller_stack_pointer,
                                  uint32_t byte_count)
{
    uintptr_t probe_address = caller_stack_pointer;

    while (byte_count >= 0x1000u) {
        probe_address -= 0x1000u;
        byte_count -= 0x1000u;
        (void)*(volatile const uint32_t *)probe_address;
    }

    probe_address -= byte_count;
    (void)*(volatile const uint32_t *)probe_address;
    return probe_address;
}
