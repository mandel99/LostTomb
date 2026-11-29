#ifndef PHARAOH_CORE_NATIVE_FIELD_VIEW_H
#define PHARAOH_CORE_NATIVE_FIELD_VIEW_H

/* Width-exact views of native record fields. Pharaoh.exe stores city
   buildings at 0x007999D8 (stride 0x108) and walkers at 0x00BCD5F8 (stride
   0x184); callers pass the record base and the native byte offset. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    PHARAOH_NV_BUILDING_STRIDE = 0x108,
    PHARAOH_NV_WALKER_STRIDE = 0x184,
    PHARAOH_NV_MODEL_STRIDE = 40,       /* 0x00705EA4, laborers DWORD +0x14 */
    PHARAOH_NV_WALKER_TYPE_STRIDE = 56  /* 0x007090CC */
};

static inline uint8_t *pharaoh_nv_rec(uint8_t *base, size_t stride, int32_t index)
{
    return base + (size_t)(uint32_t)index * stride;
}

static inline uint8_t pharaoh_nv_u8(const uint8_t *r, size_t o) { return r[o]; }
static inline int8_t pharaoh_nv_i8(const uint8_t *r, size_t o) { return (int8_t)r[o]; }
static inline int16_t pharaoh_nv_i16(const uint8_t *r, size_t o)
{
    int16_t v;
    memcpy(&v, r + o, sizeof v);
    return v;
}
static inline uint16_t pharaoh_nv_u16(const uint8_t *r, size_t o)
{
    uint16_t v;
    memcpy(&v, r + o, sizeof v);
    return v;
}
static inline int32_t pharaoh_nv_i32(const uint8_t *r, size_t o)
{
    int32_t v;
    memcpy(&v, r + o, sizeof v);
    return v;
}
static inline void pharaoh_nv_set_u8(uint8_t *r, size_t o, uint8_t v) { r[o] = v; }
static inline void pharaoh_nv_set_i16(uint8_t *r, size_t o, int16_t v) { memcpy(r + o, &v, sizeof v); }
static inline void pharaoh_nv_set_i32(uint8_t *r, size_t o, int32_t v) { memcpy(r + o, &v, sizeof v); }

#endif
