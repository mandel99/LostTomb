#pragma once

#include "monuments/ProgressReports.h"

typedef struct BaseMonumentProgress {
    BuildingTypeRecord *buildings;       /* 0x007999D8 */
    const WalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
    uint32_t parts; /*real receiver DWORD+4*/
} BaseMonumentProgress;

int32_t LibraryProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[14]);
int32_t CaesareumProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[8]);
int32_t LighthouseProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[8]);
int32_t AbuSimbelProgress(const BuildingTypeRecord *buildings,
    int32_t building,int32_t out[4]);
uint8_t RoyalTombWorkerActive(BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers,int32_t building);
int32_t RoyalTombProgress(BaseMonumentProgress *c,
    int32_t building,int32_t count,int32_t out[7]);
int32_t SmallRoyalTombProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[7]);
int32_t MediumRoyalTombProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[7]);
int32_t LargeRoyalTombProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[7]);
int32_t GrandRoyalTombProgress(BaseMonumentProgress *c,
    int32_t building,int32_t out[7]);
