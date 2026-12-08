#ifndef PHARAOH_RUNTIME_EXIT_AND_FORMAT_WRAPPERS_H
#define PHARAOH_RUNTIME_EXIT_AND_FORMAT_WRAPPERS_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_startup_leaves.h"

typedef struct PharaohExitRegistrationBindings {
    PharaohCrtExitRegistry *registry;
    uintptr_t flood_destructor; /* 0x004BD2A0 */
    uintptr_t object_destructor_a; /* 0x004CDFA0 */
    uintptr_t object_destructor_b; /* 0x004CDFE0 */
    uintptr_t routing_destructor; /* 0x005165A0 */
    uintptr_t sprite_destructor; /* 0x0053DA80 */
} PharaohExitRegistrationBindings;
typedef struct PharaohCrtFatalBindings {
    const int32_t *mode; /* 0x01266408 */
    const int32_t *banner_enabled; /* 0x0060496C */
    PharaohCrtInitializer *banner_callback; /* 0x012666A0 */
    void (*message)(int32_t); /* 0x00567E05 */
    void (*exit_import)(uint32_t); /* 0x0056470F (_exit, called through _aexit_rtn) */
    void (*exit_process)(uint32_t); /* IAT 0x0056F0A0 */
    void (*signal_raise)(int32_t); /* 0x00569C9A */
    void (*exit_core)(uint32_t,int32_t,int32_t); /* 0x0056470F */
} PharaohCrtFatalBindings;
typedef struct PharaohCrtInitializerBindings {
    PharaohCrtInitializer *optional_init; /* 0x00604940 */
    PharaohCrtInitializer *c_begin; /* 0x00576080 */
    PharaohCrtInitializer *c_end; /* 0x00576094 */
    PharaohCrtInitializer *cpp_begin; /* 0x00576000 */
    PharaohCrtInitializer *cpp_end; /* 0x0057607C */
} PharaohCrtInitializerBindings;
typedef struct PharaohCrtFormatReuseBindings {
    uint8_t *reuse; /* 0x01266424 */
    char *(*fixed)(const double *,char *,int32_t); /* 0x00564367 */
    char *(*scientific)(const double *,char *,int32_t,int32_t); /* 0x00564263 */
} PharaohCrtFormatReuseBindings;
typedef struct PharaohCrtFloatConversionBindings {
    const int32_t *double_format; /* 0x00605300 */
    const int32_t *float_format; /* 0x00605318 */
    uint32_t (*convert)(const uint16_t *,uint32_t *,const int32_t *); /* 0x00568B1F */
} PharaohCrtFloatConversionBindings;
typedef struct PharaohCrtCharacterBindings {
    const int32_t *locale_width; /* 0x00604E64 */
    const uint16_t *const *character_table; /* 0x00604C58 */
    uint32_t (*classify)(int32_t,int32_t); /* 0x00565F66 */
} PharaohCrtCharacterBindings;
typedef struct PharaohCrtCodepageInitBindings {
    int32_t *initialized; /* 0x01266A84 */
    int32_t (*set_codepage)(int32_t); /* 0x00569831 */
} PharaohCrtCodepageInitBindings;

/* 0x004BD290 */
int32_t pharaoh_static_register_flood_destructor(const PharaohExitRegistrationBindings *c);
/* 0x004CDF90 */
int32_t pharaoh_static_register_object_a_destructor(const PharaohExitRegistrationBindings *c);
/* 0x004CDFD0 */
int32_t pharaoh_static_register_object_b_destructor(const PharaohExitRegistrationBindings *c);
/* 0x00516590 */
int32_t pharaoh_static_register_routing_destructor(const PharaohExitRegistrationBindings *c);
/* 0x0053DA70 */
int32_t pharaoh_static_register_sprite_destructor(const PharaohExitRegistrationBindings *c);
/* 0x00567DCC */
void pharaoh_crt_emit_runtime_banner(const PharaohCrtFatalBindings *c);
/* 0x005630E0 */
void pharaoh_crt_fatal_message(const PharaohCrtFatalBindings *c,int32_t message);
/* 0x00563105 */
void pharaoh_crt_fatal_process(const PharaohCrtFatalBindings *c,int32_t message);
/* 0x00568EA2 */
void pharaoh_crt_fatal_error_two(const PharaohCrtFatalBindings *c);
/* 0x005686F4 */
void pharaoh_crt_abort_runtime(const PharaohCrtFatalBindings *c);
/* 0x005646ED */
void pharaoh_crt_exit_normal(const PharaohCrtFatalBindings *c,uint32_t code);
/* 0x005646FE */
void pharaoh_crt_exit_immediate(const PharaohCrtFatalBindings *c,uint32_t code);
/* 0x005646C0 */
void pharaoh_crt_run_initializers(const PharaohCrtInitializerBindings *c);
/* 0x00564507 */
char *pharaoh_crt_format_reuse_fixed(const PharaohCrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision);
/* 0x005644E0 */
char *pharaoh_crt_format_reuse_scientific(const PharaohCrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision,int32_t capitals);
/* 0x00568C8B */
uint32_t pharaoh_crt_convert_extended_to_double(const PharaohCrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out);
/* 0x00568CA1 */
uint32_t pharaoh_crt_convert_extended_to_float(const PharaohCrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out);
/* 0x00569BF5 */
void pharaoh_crt_initialize_codepage_once(const PharaohCrtCodepageInitBindings *c);
/* 0x00561D89 */
uint32_t pharaoh_crt_character_mask_four(const PharaohCrtCharacterBindings *c,int32_t ch);
/* The shared low-level open: path, flags, sharing mode, permission. */
typedef uint32_t (*PharaohCrtOpenShared)(const char *path,uint32_t flags,uint32_t sharing,uint32_t mode);
/* 0x00568EAB */
uint32_t pharaoh_crt_open_default_sharing(PharaohCrtOpenShared open_shared,const char *path,uint32_t flags,uint32_t mode);
#endif
