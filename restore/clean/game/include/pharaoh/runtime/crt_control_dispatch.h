#ifndef PHARAOH_RUNTIME_CRT_CONTROL_DISPATCH_H
#define PHARAOH_RUNTIME_CRT_CONTROL_DISPATCH_H
#include <stdint.h>
typedef struct PharaohCrtControlOperations {
    void *user_data;
    uint16_t (*read_control_word)(void *); /* native WAIT/FNSTCW */
    void (*write_control_word)(void *, uint16_t); /* native FLDCW */
} PharaohCrtControlOperations;
uint32_t pharaoh_crt_control87(const PharaohCrtControlOperations *o,
    uint32_t flags, uint32_t mask); /* 0x005687BF */
uint32_t pharaoh_crt_control87_filtered(const PharaohCrtControlOperations *o,
    uint32_t flags, uint32_t mask); /* 0x005687F4 */
uint32_t pharaoh_crt_control_initialize(const PharaohCrtControlOperations *o); /* 0x005640EC */
#endif
