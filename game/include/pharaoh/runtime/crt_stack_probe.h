#ifndef PHARAOH_RUNTIME_CRT_STACK_PROBE_H
#define PHARAOH_RUNTIME_CRT_STACK_PROBE_H

#include <stdint.h>

/* Native entry 0x00561F30. The native ABI supplies byte_count in EAX and
 * installs the returned address as ESP; this C owner implements every probe. */
uintptr_t pharaoh_crt_stack_probe(uintptr_t caller_stack_pointer,
                                  uint32_t byte_count);

#endif
