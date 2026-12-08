#include "pharaoh/core/static_lifetimes.h"

#include <string.h>

PharaohFileList *pharaoh_file_list_delete(PharaohCrtHeapAllocContext *heap,
    PharaohFileList *list, uint8_t flags)
{
    pharaoh_file_list_destroy(list);
    if ((flags & 1u) != 0)
        pharaoh_crt_free(heap, list);
    return list;
}

void pharaoh_file_list_destroy_thunk(PharaohFileList *list)
{
    pharaoh_file_list_destroy(list);
}

PharaohFileList *pharaoh_file_list_delete_thunk(PharaohCrtHeapAllocContext *heap,
    PharaohFileList *list, uint8_t flags)
{
    pharaoh_file_list_destroy_thunk(list);
    if ((flags & 1u) != 0)
        pharaoh_crt_free(heap, list);
    return list;
}

/* The eh vector constructor 0x00561441 runs 0x00445460 on every element; the
   registered destructor is only used on unwinding. */
void pharaoh_empire_routes_static_init(PharaohEmpireRoute routes[PHARAOH_EMPIRE_ROUTE_POINTS])
{
    for (int32_t i = 0; i < PHARAOH_EMPIRE_ROUTE_POINTS; ++i)
        pharaoh_empire_route_construct(&routes[i]);
}

void pharaoh_empire_route_destroy(PharaohCrtHeapAllocContext *heap, PharaohEmpireRoute *route)
{
    if (route->path != NULL) {
        pharaoh_crt_free(heap, route->path);
        route->path = NULL;
        route->path_capacity = 0;
    }
}

void pharaoh_static_init_quoted_settings(const PharaohStaticPoolOperations *ops, void *object)
{
    ops->construct_quoted_settings(ops->user_data, object, 0x005d9a2cu, 0x005d3010u);
}

void pharaoh_static_init_repair_queues(const PharaohStaticPoolOperations *ops,
    uint8_t buffers[5][0x1c], uint8_t records[5][0x1c])
{
    for (int32_t i = 0; i < 5; ++i)
        ops->construct_buffer(ops->user_data, buffers[i], 0x14);
    memset(records, 0, 5 * 0x1c);
    for (int32_t i = 0; i < 5; ++i)
        ops->construct_record(ops->user_data, records[i]);
}

void pharaoh_static_exit_map_file_list(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_MAP_FILE_LIST); }
void pharaoh_static_exit_empire_routes(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_EMPIRE_ROUTES); }
void pharaoh_static_exit_quoted_settings(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_QUOTED_SETTINGS); }
void pharaoh_static_exit_event_manager(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_EVENT_MANAGER); }
void pharaoh_static_exit_repair_queues(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_REPAIR_QUEUES); }
