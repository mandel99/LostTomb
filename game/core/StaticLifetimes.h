#pragma once

#include <stdint.h>

#include "core/StaticObjects.h"
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/FileList.h"

/* MSVC deleting destructors of the file list (flags bit 0 frees the object). */
FileList *FileListDelete(CrtHeapAllocContext *heap,
    FileList *list, uint8_t flags);                                    /* 0x0041C6F0 */
void FileListDestroyThunk(FileList *list);                 /* 0x0041E090 */
FileList *FileListDeleteThunk(CrtHeapAllocContext *heap,
    FileList *list, uint8_t flags);                                    /* 0x0041E0C0 */

/* Empire route pool 0x00776FB0 (50 routes, 0x144 bytes). */
void EmpireRoutesStaticInit(EmpireRoute routes[EmpireRoutePoints]); /* 0x004424B0 */
void EmpireRouteDestroy(CrtHeapAllocContext *heap, EmpireRoute *route); /* 0x004454A0 */

/* Host-bound constructors owned by other groups. */
typedef struct StaticPoolOperations {
    void *userData;
    /* 0x004CBA60 on 0x00784F20 with 0x005D9A2C, 0x005D3010. */
    void (*constructQuotedSettings)(void *userData, void *object, uint32_t first, uint32_t second);
    /* 0x004F6690(count): five 0x1C-byte buffers at 0x009783C0. */
    void (*constructBuffer)(void *userData, void *buffer, int32_t count);
    /* 0x004F6670: element constructor of the five records at 0x0097844C. */
    void (*constructRecord)(void *userData, void *record);
} StaticPoolOperations;

void StaticInitQuotedSettings(const StaticPoolOperations *ops, void *object); /* 0x004482F0 */
void StaticInitRepairQueues(const StaticPoolOperations *ops,
    uint8_t buffers[5][0x1c], uint8_t records[5][0x1c]);                     /* 0x00451A70 */

enum {
    ExitStubMapFileList = 0x0041E080, /* 0x00704C00 -> 0x0041E090 */
    ExitStubEmpireRoutes = 0x004424E0, /* routes -> vector dtor 0x004454A0 */
    ExitStubQuotedSettings = 0x00448320, /* 0x00784F20 -> 0x004CBD70 */
    ExitStubEventManager = 0x004483C0, /* 0x00785D70 -> 0x004483D0 */
    ExitStubRepairQueues = 0x00451AF0  /* 0x009783C0 -> vector dtor 0x004F66F0 */
};

void StaticExitMapFileList(CrtExitRegistry *registry);  /* 0x0041E070 */
void StaticExitEmpireRoutes(CrtExitRegistry *registry);  /* 0x004424D0 */
void StaticExitQuotedSettings(CrtExitRegistry *registry);  /* 0x00448310 */
void StaticExitEventManager(CrtExitRegistry *registry);  /* 0x004483B0 */
void StaticExitRepairQueues(CrtExitRegistry *registry);  /* 0x00451AE0 */
