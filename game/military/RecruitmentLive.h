#pragma once
#include "military/FormationCounts.h"
#include "walker/Create.h"
#include "building/TypeQueries.h"
#include "map/RoadAccess.h"
#include "military/FormationRecord.h"
typedef struct RecruitmentLiveContext {
    FormationRecord *formations;
    BuildingRecord *buildings;
    WalkerRecord *walkers;
    WalkerCreateContext *create;
    RoadAccessContext *road;
    const FormationCountContext *counts;
    int32_t *resultX,*resultY,*distanceDx,*distanceDy;
    const int32_t *gridOrigin;
    void *userData;
    int32_t (*findAcademy)(void *,int32_t); /* 004B75C0 */
    int32_t (*trainingBonusEax)(void *,int32_t); /* 004C4160, full EAX */
} RecruitmentLiveContext;
int32_t RecruiterCreateSoldierLive(const RecruitmentLiveContext *,int32_t); /* 004B70C0 */
