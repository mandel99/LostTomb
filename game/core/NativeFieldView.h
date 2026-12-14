#pragma once

/* Width-exact views of native record fields. Pharaoh.exe stores city
   buildings at 0x007999D8 (stride 0x108) and walkers at 0x00BCD5F8 (stride
   0x184); callers pass the record base and the native byte offset. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    NvBuildingStride = 0x108,
    NvWalkerStride = 0x184,
    NvModelStride = 40,       /* 0x00705EA4, laborers DWORD +0x14 */
    NvWalkerTypeStride = 56  /* 0x007090CC */
};

static inline uint8_t *NvRec(uint8_t *base, size_t stride, int32_t index)
{
    return base + (size_t)(uint32_t)index * stride;
}

static inline uint8_t NvU8(const uint8_t *r, size_t o) { return r[o]; }
static inline int8_t NvI8(const uint8_t *r, size_t o) { return (int8_t)r[o]; }
static inline int16_t NvI16(const uint8_t *r, size_t o)
{
    int16_t v;
    memcpy(&v, r + o, sizeof v);
    return v;
}
static inline uint16_t NvU16(const uint8_t *r, size_t o)
{
    uint16_t v;
    memcpy(&v, r + o, sizeof v);
    return v;
}
static inline int32_t NvI32(const uint8_t *r, size_t o)
{
    int32_t v;
    memcpy(&v, r + o, sizeof v);
    return v;
}
static inline void NvSetU8(uint8_t *r, size_t o, uint8_t v) { r[o] = v; }
static inline void NvSetI16(uint8_t *r, size_t o, int16_t v) { memcpy(r + o, &v, sizeof v); }
static inline void NvSetI32(uint8_t *r, size_t o, int32_t v) { memcpy(r + o, &v, sizeof v); }
