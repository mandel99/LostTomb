#ifndef PHARAOH_RUNTIME_CRT_CXX_EH_H
#define PHARAOH_RUNTIME_CRT_CXX_EH_H

#include <stdint.h>

#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/crt_unwind_state.h"

/* MSVC 6 C++ exception-handling data (magic 0x19930520). */
#define PHARAOH_CRT_EH_EXCEPTION_CODE UINT32_C(0xE06D7363)
#define PHARAOH_CRT_EH_MAGIC UINT32_C(0x19930520)

typedef struct PharaohCrtEhTypeDescriptor {
    uintptr_t vftable;
    uint32_t spare;
    char name[1];
} PharaohCrtEhTypeDescriptor;

typedef struct PharaohCrtEhCatchableType {
    uint32_t properties;                       /* 1 simple, 4 virtual base */
    const PharaohCrtEhTypeDescriptor *type;
    PharaohCrtPmd this_displacement;           /* 0x08 */
    int32_t size_or_offset;                    /* 0x14 */
    void *copy_function;                       /* 0x18 */
} PharaohCrtEhCatchableType;

typedef struct PharaohCrtEhCatchableTypeArray {
    int32_t count;
    const PharaohCrtEhCatchableType *types[1];
} PharaohCrtEhCatchableTypeArray;

typedef struct PharaohCrtEhRegistration PharaohCrtEhRegistration;
typedef struct PharaohCrtEhRecord PharaohCrtEhRecord;
typedef struct PharaohCrtEhFuncInfo PharaohCrtEhFuncInfo;

typedef uint32_t (*PharaohCrtEhForwardHandler)(PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, int32_t catch_depth,
    PharaohCrtEhRegistration *marker, uint32_t recursive);

typedef struct PharaohCrtEhThrowInfo {
    uint32_t attributes;
    void *unwind_function;                     /* 0x04 */
    PharaohCrtEhForwardHandler forward_compat; /* 0x08 */
    const PharaohCrtEhCatchableTypeArray *catchable_types; /* 0x0C */
} PharaohCrtEhThrowInfo;

struct PharaohCrtEhRecord {                     /* EXCEPTION_RECORD prefix */
    uint32_t code;
    uint32_t flags;                             /* 0x04, 0x66 = unwinding */
    PharaohCrtEhRecord *nested;
    void *address;
    uint32_t parameter_count;                   /* 0x10 */
    uint32_t magic;                             /* 0x14 */
    void *object;                               /* 0x18 */
    const PharaohCrtEhThrowInfo *throw_info;    /* 0x1C */
};

typedef struct PharaohCrtEhUnwindEntry {
    int32_t to_state;
    void *action;
} PharaohCrtEhUnwindEntry;

typedef struct PharaohCrtEhHandlerType {
    uint32_t adjectives;                        /* 8 = reference */
    const PharaohCrtEhTypeDescriptor *type;
    int32_t catch_object_displacement;          /* 0x08 */
    void *handler;                              /* 0x0C */
} PharaohCrtEhHandlerType;

typedef struct PharaohCrtEhTryBlock {
    int32_t try_low;
    int32_t try_high;
    int32_t catch_high;
    int32_t catch_count;
    const PharaohCrtEhHandlerType *handlers;
} PharaohCrtEhTryBlock;

struct PharaohCrtEhFuncInfo {
    uint32_t magic;
    int32_t max_state;
    const PharaohCrtEhUnwindEntry *unwind_map;
    uint32_t try_block_count;
    const PharaohCrtEhTryBlock *try_blocks;
};

struct PharaohCrtEhRegistration {               /* frame base is +0x0C */
    PharaohCrtEhRegistration *next;
    void *handler;
    int32_t state;
};

typedef struct PharaohCrtEhCatchGuard {
    PharaohCrtEhRegistration *next;
    void *handler;
    const PharaohCrtEhFuncInfo *info;          /* 0x08 */
    PharaohCrtEhRegistration *frame;           /* 0x0C */
    int32_t catch_depth;                       /* 0x10 */
} PharaohCrtEhCatchGuard;

/* Assembly helpers and globals bound by the host. */
/* A cell holding the installed terminate or inconsistency handler. */
typedef void (*PharaohCrtHandlerCell)(void);

typedef struct PharaohCrtEhHost {
    void *context;
    PharaohCrtEhRecord **current_exception;                 /* 0x01266418 */
    void **current_context;                                 /* 0x0126641C */
    void *const *se_translator;                             /* 0x01266410 */
    PharaohCrtHandlerCell const *terminate_handler;         /* 0x01266414 */
    PharaohCrtHandlerCell const *inconsistency_handler;     /* 0x00604C24 */
    void (*abort)(void *context);                           /* 0x005686F4 */
    void (*call_setting_frame)(void *context, void *funclet,
        PharaohCrtEhRegistration *frame, uint32_t code);    /* 0x005640A0 */
    void *(*call_catch_block2)(void *context, PharaohCrtEhRegistration *frame,
        const PharaohCrtEhFuncInfo *info, void *handler, int32_t catch_depth,
        uint32_t code);                                     /* 0x0056158A */
    int32_t (*call_se_translator)(void *context, PharaohCrtEhRecord *record,
        PharaohCrtEhRegistration *frame, void *exception_context, void *dispatcher,
        const PharaohCrtEhFuncInfo *info, int32_t catch_depth,
        PharaohCrtEhRegistration *marker);                  /* 0x00561603 */
    void (*unwind_nested_frames)(void *context, PharaohCrtEhRegistration *frame,
        PharaohCrtEhRecord *record);                        /* 0x00561505 */
    void (*jump_to_continuation)(void *context, void *target,
        PharaohCrtEhRegistration *frame);                   /* 0x005614C3 */
    void (*call_member0)(void *context, void *self, void *function);      /* 0x005614F7 */
    void (*call_member1)(void *context, void *self, void *function,
        uintptr_t argument);                                /* 0x005614F7 */
    void (*call_member2)(void *context, void *self, void *function,
        uintptr_t argument, uint32_t virtual_base);         /* 0x005614FE */
    int32_t (*rethrow_filter)(void *context, void *exception_pointers);   /* 0x00563E1C */
    int32_t (*unwind_filter)(void *context, void *exception_pointers);    /* 0x00563C7F */
} PharaohCrtEhHost;

/* The handler search, catch and unwind owners take the live contexts of
   crt_eh_control_live.h, crt_eh_search_live.h and eh_dispatch_live.h. */

#endif
