#include "core/StaticLifetimes.h"

#include <string.h>

enum StaticQuotedSettingsDataAddress {
    QuotedSettingsRowsAddress = 0x005D9A2Cu,
    QuotedSettingsTextAddress = 0x005D3010u
};

FileList *FileListDelete(CrtHeapAllocContext *heap,
    FileList *list, uint8_t flags)
{
    FileListDestroy(list);
    if ((flags & 1u) != 0)
        CrtFree(heap, list);
    return list;
}

void FileListDestroyThunk(FileList *list)
{
    FileListDestroy(list);
}

FileList *FileListDeleteThunk(CrtHeapAllocContext *heap,
    FileList *list, uint8_t flags)
{
    FileListDestroyThunk(list);
    if ((flags & 1u) != 0)
        CrtFree(heap, list);
    return list;
}

/* The eh vector constructor 0x00561441 runs 0x00445460 on every element; the
   registered destructor is only used on unwinding. */
void EmpireRoutesStaticInit(EmpireRoute routes[EmpireRouteCount])
{
    for (int32_t i = 0; i < EmpireRouteCount; ++i)
        EmpireRouteConstruct(&routes[i]);
}

void EmpireRouteDestroy(CrtHeapAllocContext *heap, EmpireRoute *route)
{
    if (route->path != NULL) {
        CrtFree(heap, route->path);
        route->path = NULL;
        route->pathCapacity = 0;
    }
}

void StaticInitQuotedSettings(const StaticPoolOperations *ops, void *object)
{
    ops->constructQuotedSettings(ops->userData, object,
        QuotedSettingsRowsAddress, QuotedSettingsTextAddress);
}

void StaticInitRepairQueues(const StaticPoolOperations *ops,
    uint8_t buffers[5][0x1c], uint8_t records[5][0x1c])
{
    for (int32_t i = 0; i < 5; ++i)
        ops->constructBuffer(ops->userData, buffers[i], 0x14);
    memset(records, 0, 5 * 0x1c);
    for (int32_t i = 0; i < 5; ++i)
        ops->constructRecord(ops->userData, records[i]);
}

void StaticExitMapFileList(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubMapFileList); }
void StaticExitEmpireRoutes(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubEmpireRoutes); }
void StaticExitQuotedSettings(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubQuotedSettings); }
void StaticExitEventManager(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubEventManager); }
void StaticExitRepairQueues(CrtExitRegistry *registry)
{ (void)CrtRegisterExitCallback(registry, ExitStubRepairQueues); }
