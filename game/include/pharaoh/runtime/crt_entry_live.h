#ifndef PHARAOH_CRT_ENTRY_LIVE_H
#define PHARAOH_CRT_ENTRY_LIVE_H
#include <stdint.h>
#include <stddef.h>
/* Exact STARTUPINFOA field order (x86); the native function initializes only flags. */
typedef struct PharaohStartupInfoLive {
    uint32_t cb;
    char *reserved,*desktop,*title;
    uint32_t x,y,x_size,y_size,x_count_chars,y_count_chars,fill_attribute,flags;
    uint16_t show_window,reserved_bytes;
    uint8_t *reserved2;
    void *std_input,*std_output,*std_error;
} PharaohStartupInfoLive;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohStartupInfoLive)==0x44 && offsetof(PharaohStartupInfoLive,flags)==0x2c && offsetof(PharaohStartupInfoLive,show_window)==0x30,"STARTUPINFOA x86");
#endif
typedef struct PharaohCrtEntryLive {
    void *user;
    uint32_t *minor_version,*major_version,*combined_version,*platform; /* 01266448,44,40,3C */
    char **command_line; /* 01267AA4 */
    void **environment; /* 01266400 */
    uint32_t (*get_version)(void *); /* IAT 0056F068 */
    int32_t (*heap_init)(void *,int32_t); /* 005653EB */
    void (*startup_error)(void *,int32_t); /* 00563105 */
    void (*init_multibyte)(void *); /* 00566A03 */
    char *(*get_command_line)(void *); /* IAT 0056F0A8 */
    void *(*get_environment)(void *); /* 00567C9A */
    void (*init_argv)(void *); /* 00567A4D */
    void (*init_envp)(void *); /* 00567994 */
    void (*init_crt)(void *); /* 005646C0 */
    void (*get_startup_info)(void *,PharaohStartupInfoLive *); /* IAT 0056F098 */
    char *(*winmain_tail)(void *); /* 0056793C */
    void *(*module_handle)(void *,const char *); /* IAT 0056F104 */
    int32_t (*winmain)(void *,void *,void *,char *,int32_t); /* 00413ED0 */
    void (*exit_normal)(void *,int32_t); /* 005646ED, normally nonreturning */
    int32_t (*exception_filter)(void *,uint32_t,void *); /* 005677B8 */
    void (*exit_exception)(void *,uint32_t); /* 005646FE */
    /* Native scope 00570620 activates only after heap init; the binding must
       supply real EXCEPTION_POINTERS to filter, and perform global/local unwind.
       If exit_normal unexpectedly returns, use actual frame exception pointers,
       not synthesized ones. The native normal path is nonreturning. */
    void (*run_startup_scope)(void *,void (*)(void *),int32_t (*)(void *,uint32_t,void *),void (*)(void *,uint32_t),void *);
    void *(*frame_exception_pointers)(void *,uint32_t *);
} PharaohCrtEntryLive;
void pharaoh_crt_entry_live(const PharaohCrtEntryLive *c); /* 00562FEA */
#endif
