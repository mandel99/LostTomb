#ifndef PHARAOH_CORE_STATIC_LIFETIMES_H
#define PHARAOH_CORE_STATIC_LIFETIMES_H

#include <stdint.h>

#include "pharaoh/core/static_objects.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/file_list.h"

/* MSVC deleting destructors of the file list (flags bit 0 frees the object). */
PharaohFileList *pharaoh_file_list_delete(PharaohCrtHeapAllocContext *heap,
    PharaohFileList *list, uint8_t flags);                                    /* 0x0041C6F0 */
void pharaoh_file_list_destroy_thunk(PharaohFileList *list);                 /* 0x0041E090 */
PharaohFileList *pharaoh_file_list_delete_thunk(PharaohCrtHeapAllocContext *heap,
    PharaohFileList *list, uint8_t flags);                                    /* 0x0041E0C0 */

/* Empire route pool 0x00776FB0 (50 routes, 0x144 bytes). */
void pharaoh_empire_routes_static_init(PharaohEmpireRoute routes[PHARAOH_EMPIRE_ROUTE_POINTS]); /* 0x004424B0 */
void pharaoh_empire_route_destroy(PharaohCrtHeapAllocContext *heap, PharaohEmpireRoute *route); /* 0x004454A0 */

/* Host-bound constructors owned by other groups. */
typedef struct PharaohStaticPoolOperations {
    void *user_data;
    /* 0x004CBA60 on 0x00784F20 with 0x005D9A2C, 0x005D3010. */
    void (*construct_quoted_settings)(void *user_data, void *object, uint32_t first, uint32_t second);
    /* 0x004F6690(count): five 0x1C-byte buffers at 0x009783C0. */
    void (*construct_buffer)(void *user_data, void *buffer, int32_t count);
    /* 0x004F6670: element constructor of the five records at 0x0097844C. */
    void (*construct_record)(void *user_data, void *record);
} PharaohStaticPoolOperations;

void pharaoh_static_init_quoted_settings(const PharaohStaticPoolOperations *ops, void *object); /* 0x004482F0 */
void pharaoh_static_init_repair_queues(const PharaohStaticPoolOperations *ops,
    uint8_t buffers[5][0x1c], uint8_t records[5][0x1c]);                     /* 0x00451A70 */

enum {
    PHARAOH_EXIT_STUB_MAP_FILE_LIST = 0x0041E080, /* 0x00704C00 -> 0x0041E090 */
    PHARAOH_EXIT_STUB_EMPIRE_ROUTES = 0x004424E0, /* routes -> vector dtor 0x004454A0 */
    PHARAOH_EXIT_STUB_QUOTED_SETTINGS = 0x00448320, /* 0x00784F20 -> 0x004CBD70 */
    PHARAOH_EXIT_STUB_EVENT_MANAGER = 0x004483C0, /* 0x00785D70 -> 0x004483D0 */
    PHARAOH_EXIT_STUB_REPAIR_QUEUES = 0x00451AF0  /* 0x009783C0 -> vector dtor 0x004F66F0 */
};

void pharaoh_static_exit_map_file_list(PharaohCrtExitRegistry *registry);  /* 0x0041E070 */
void pharaoh_static_exit_empire_routes(PharaohCrtExitRegistry *registry);  /* 0x004424D0 */
void pharaoh_static_exit_quoted_settings(PharaohCrtExitRegistry *registry);  /* 0x00448310 */
void pharaoh_static_exit_event_manager(PharaohCrtExitRegistry *registry);  /* 0x004483B0 */
void pharaoh_static_exit_repair_queues(PharaohCrtExitRegistry *registry);  /* 0x00451AE0 */

#endif
