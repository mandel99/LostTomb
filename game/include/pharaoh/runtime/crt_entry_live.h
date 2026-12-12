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
    uint32_t *minor_version; /* 0x01266448 */
    uint32_t *major_version; /* 0x01266444 */
    uint32_t *combined_version; /* 0x01266440 */
    uint32_t *platform; /* 0x0126643C */
    char **command_line; /* 0x01267AA4 */
    void **environment; /* 0x01266400 */
    uint32_t (*get_version)(void *user_data); /* GetVersion, IAT 0x0056F068 */
    int32_t (*heap_init)(void *user_data,int32_t multithreaded); /* 0x005653EB */
    void (*startup_error)(void *user_data,int32_t code); /* 0x00563105 */
    void (*init_multibyte)(void *user_data); /* 0x00566A03 */
    char *(*get_command_line)(void *user_data); /* GetCommandLineA, IAT 0x0056F0A8 */
    void *(*get_environment)(void *user_data); /* 0x00567C9A */
    void (*init_argv)(void *user_data); /* 0x00567A4D */
    void (*init_envp)(void *user_data); /* 0x00567994 */
    void (*init_crt)(void *user_data); /* 0x005646C0 */
    void (*get_startup_info)(void *user_data,PharaohStartupInfoLive *info); /* GetStartupInfoA, IAT 0x0056F098 */
    char *(*winmain_tail)(void *user_data); /* 0x0056793C */
    void *(*module_handle)(void *user_data,const char *name); /* GetModuleHandleA, IAT 0x0056F104 */
    int32_t (*winmain)(void *user_data,void *instance,void *previous,char *command_tail,int32_t show); /* 0x00413ED0 */
    void (*exit_normal)(void *user_data,int32_t status); /* 0x005646ED, normally nonreturning */
    int32_t (*exception_filter)(void *user_data,uint32_t code,void *pointers); /* 0x005677B8 */
    void (*exit_exception)(void *user_data,uint32_t code); /* 0x005646FE */
    /* Native scope 00570620 activates only after heap init; the binding must
       supply real EXCEPTION_POINTERS to filter, and perform global/local unwind.
       If exit_normal unexpectedly returns, use actual frame exception pointers,
       not synthesized ones. The native normal path is nonreturning. */
    void (*run_startup_scope)(void *,void (*)(void *),int32_t (*)(void *,uint32_t,void *),void (*)(void *,uint32_t),void *);
    void *(*frame_exception_pointers)(void *,uint32_t *);
} PharaohCrtEntryLive;
void pharaoh_crt_entry_live(const PharaohCrtEntryLive *c); /* 00562FEA */
#endif
