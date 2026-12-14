#include "runtime/CrtStaticConstructors.h"

void CrtStaticCtorFileList(FileList *fileList,
    CrtExitRegistry *registry)
{
    FileListConstruct(fileList);
    StaticExitFileList(registry);
}

void CrtStaticCtorLibrary(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitLibrary(init);
    StaticExitLibrary(registry);
}

void CrtStaticCtorCaesareum(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitCaesareum(init);
    StaticExitCaesareum(registry);
}

void CrtStaticCtorSmallRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitSmallRoyalTomb(init);
    StaticExitSmallRoyalTomb(registry);
}

void CrtStaticCtorMediumRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitMediumRoyalTomb(init);
    StaticExitMediumRoyalTomb(registry);
}

void CrtStaticCtorGrandRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitGrandRoyalTomb(init);
    StaticExitGrandRoyalTomb(registry);
}

void CrtStaticCtorLargeRoyalTomb(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitLargeRoyalTomb(init);
    StaticExitLargeRoyalTomb(registry);
}

void CrtStaticCtorAbuSimbel(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitAbuSimbel(init);
    StaticExitAbuSimbel(registry);
}

void CrtStaticCtorLighthouse(const StaticObjectInitContext *init,
    CrtExitRegistry *registry)
{
    StaticInitLighthouse(init);
    StaticExitLighthouse(registry);
}

void CrtStaticCtorMapFileList(FileList *fileList,
    CrtExitRegistry *registry)
{
    MissionFileListConstruct(fileList);
    StaticExitMapFileList(registry);
}

void CrtStaticCtorEmpireRoutes(EmpireRoute *routes,
    CrtExitRegistry *registry)
{
    EmpireRoutesStaticInit(routes);
    StaticExitEmpireRoutes(registry);
}

void CrtStaticCtorEventManager(const EventManagerInitContext *eventInit, uint8_t *manager,
    CrtExitRegistry *registry)
{
    (void)EventManagerStaticInit(eventInit, manager);
    StaticExitEventManager(registry);
}

void CrtStaticCtorRepairQueues(const StaticPoolOperations *pool, uint8_t buffers[5][0x1c], uint8_t records[5][0x1c],
    CrtExitRegistry *registry)
{
    StaticInitRepairQueues(pool, buffers, records);
    StaticExitRepairQueues(registry);
}

int32_t CrtStaticCtorFloodWorld(const FloodWorldInitContext *flood,
    const ExitRegistrationBindings *exits)
{
    (void)FloodWorldInitializeGlobal(flood);
    return StaticRegisterFloodDestructor(exits);
}

int32_t CrtStaticCtorObjectA(const ObjectStaticBindings *objects,
    const ExitRegistrationBindings *exits)
{
    (void)StaticConstructObjectA(objects);
    return StaticRegisterObjectADestructor(exits);
}

int32_t CrtStaticCtorMusic(MusicManager *music,
    const ExitRegistrationBindings *exits)
{
    MusicGlobalConstruct(music);
    return StaticRegisterObjectBDestructor(exits);
}

void CrtStaticCtorFerryQueues(FerryQueueRecord *queues,
    const FerryQueueStaticInitContext *ferry)
{
    FerryQueueArrayConstruct(queues);
    FerryQueueStaticInit(ferry);
}

int32_t CrtStaticCtorFamilyFileList(FileList *fileList,
    const ExitRegistrationBindings *exits)
{
    FamilyFileListConstruct(fileList);
    return StaticRegisterRoutingDestructor(exits);
}

int32_t CrtStaticCtorSpriteObject(const ObjectStaticBindings *objects,
    const ExitRegistrationBindings *exits)
{
    (void)StaticConstructSpriteObject(objects);
    return StaticRegisterSpriteDestructor(exits);
}

void CrtStaticCtorScreenFade(ScreenFade *fade)
{
    ScreenFadeInitialize(fade);
}

void CrtStaticCtorFloodScale(double *simulationScale)
{
    FloodSimulationInitializeScale(simulationScale);
}
