#pragma once
#include "core/StaticLifetimes.h"
#include "core/StaticObjects.h"
#include "core/RingQueue.h"
#include "core/DynamicQueueGrowth.h"
#include "events/EventWrappers.h"
#include "monuments/MonumentObjects.h"
#include "rendering/PreviewWrappers.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "runtime/FileList.h"
#include "runtime/MusicManager.h"
#include "simulation/FloodSeasonUpdates.h"
#include "simulation/FloodSimulation.h"

/* C++ static constructors of the CRT initializer table 0x00576000. Each
   builds one global object and registers its destructor; the native calls
   the constructor and tail-jumps to the registration. */
/* 0x00402360: the scenario file list. */
void CrtStaticCtorFileList(FileList *fileList,
    CrtExitRegistry *registry);
/* 0x00413C70: the library 0x006FD5D8. */
void CrtStaticCtorLibrary(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413CB0: the caesareum 0x006FD368. */
void CrtStaticCtorCaesareum(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413CF0: the small royal tomb 0x006F9320. */
void CrtStaticCtorSmallRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413D30: the medium royal tomb. */
void CrtStaticCtorMediumRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413D70: the grand royal tomb. */
void CrtStaticCtorGrandRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413DB0: the large royal tomb. */
void CrtStaticCtorLargeRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413DF0: Abu Simbel 0x006DE650. */
void CrtStaticCtorAbuSimbel(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x00413E30: the lighthouse 0x006DE548. */
void CrtStaticCtorLighthouse(const StaticObjectInitContext *init,
    CrtExitRegistry *registry);
/* 0x0041E050: the map file list. */
void CrtStaticCtorMapFileList(FileList *fileList,
    CrtExitRegistry *registry);
/* 0x004424A0: the empire routes. */
void CrtStaticCtorEmpireRoutes(EmpireRoute *routes,
    CrtExitRegistry *registry);
/* 0x00448390: the event manager. */
void CrtStaticCtorEventManager(const EventManagerInitContext *eventInit, uint8_t *manager,
    CrtExitRegistry *registry);
/* 0x00451A60: the five repair queues. */
void CrtStaticCtorRepairQueues(const StaticPoolOperations *pool, uint8_t buffers[5][0x1c], uint8_t records[5][0x1c],
    CrtExitRegistry *registry);
/* 0x004BD270: the flood world. */
int32_t CrtStaticCtorFloodWorld(const FloodWorldInitContext *flood,
    const ExitRegistrationBindings *exits);
/* 0x004CDF70: static object A. */
int32_t CrtStaticCtorObjectA(const ObjectStaticBindings *objects,
    const ExitRegistrationBindings *exits);
/* 0x004CDFB0: the music manager. */
int32_t CrtStaticCtorMusic(MusicManager *music,
    const ExitRegistrationBindings *exits);
/* 0x004F64A0: the ferry queues. */
void CrtStaticCtorFerryQueues(FerryQueueRecord *queues,
    const FerryQueueStaticInitContext *ferry);
/* 0x00516570: the family file list. */
int32_t CrtStaticCtorFamilyFileList(FileList *fileList,
    const ExitRegistrationBindings *exits);
/* 0x0053DA50: the sprite object. */
int32_t CrtStaticCtorSpriteObject(const ObjectStaticBindings *objects,
    const ExitRegistrationBindings *exits);
/* 0x00413E70: the screen fade object. */
void CrtStaticCtorScreenFade(ScreenFade *fade);
/* 0x004BD300: the flood simulation scale. */
void CrtStaticCtorFloodScale(double *simulationScale);
