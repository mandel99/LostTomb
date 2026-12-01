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
typedef struct PharaohCrtEhHost {
    void *context;
    PharaohCrtEhRecord **current_exception;                 /* 0x01266418 */
    void **current_context;                                 /* 0x0126641C */
    void *const *se_translator;                             /* 0x01266410 */
    void (*const *terminate_handler)(void);                 /* 0x01266414 */
    void (*const *inconsistency_handler)(void);             /* 0x00604C24 */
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

void pharaoh_crt_terminate(const PharaohCrtEhHost *host);                                  /* 0x005637EE */
void pharaoh_crt_inconsistency(const PharaohCrtEhHost *host);                              /* 0x00563844 */
uint32_t pharaoh_crt_internal_cxx_frame_handler(const PharaohCrtEhHost *host,
    PharaohCrtEhRecord *record, PharaohCrtEhRegistration *frame, void *context,
    void *dispatcher, const PharaohCrtEhFuncInfo *info, int32_t catch_depth,
    PharaohCrtEhRegistration *marker, uint32_t recursive);                                 /* 0x0056389A */
void pharaoh_crt_find_handler(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, uint8_t recursive, int32_t catch_depth,
    PharaohCrtEhRegistration *marker);                                                     /* 0x00563935 */
void pharaoh_crt_find_foreign_handler(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, int32_t state, int32_t catch_depth,
    PharaohCrtEhRegistration *marker);                                                     /* 0x00563ADC */
void pharaoh_crt_frame_unwind_to_state(const PharaohCrtEhHost *host,
    PharaohCrtEhRegistration *frame, void *dispatcher, const PharaohCrtEhFuncInfo *info,
    int32_t target_state);                                                                 /* 0x00563BE1 */
void pharaoh_crt_catch_it(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, void *dispatcher,
    const PharaohCrtEhFuncInfo *info, const PharaohCrtEhHandlerType *handler,
    const PharaohCrtEhCatchableType *conversion, const PharaohCrtEhTryBlock *entry,
    int32_t catch_depth, PharaohCrtEhRegistration *marker);                                /* 0x00563C95 */
void *pharaoh_crt_call_catch_block(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, void *context, const PharaohCrtEhFuncInfo *info,
    void *handler, int32_t catch_depth, uint32_t code);                                    /* 0x00563D10 */
void pharaoh_crt_build_catch_object(const PharaohCrtEhHost *host, PharaohCrtEhRecord *record,
    PharaohCrtEhRegistration *frame, const PharaohCrtEhHandlerType *handler,
    const PharaohCrtEhCatchableType *conversion);                                          /* 0x00563E46 */
void pharaoh_crt_destruct_exception_object(const PharaohCrtEhHost *host,
    PharaohCrtEhRecord *record, uint8_t throw_not_allowed);                                /* 0x0056400A */
const PharaohCrtEhTryBlock *pharaoh_crt_get_range_of_trys(const PharaohCrtEhHost *host,
    const PharaohCrtEhFuncInfo *info, int32_t catch_depth, int32_t state,
    uint32_t *start, uint32_t *end);                                                       /* 0x0056172C */
uint32_t pharaoh_crt_catch_guard_handler(const PharaohCrtEhHost *host,
    PharaohCrtEhRecord *record, PharaohCrtEhCatchGuard *guard, void *context);             /* 0x005615DE */

#endif
