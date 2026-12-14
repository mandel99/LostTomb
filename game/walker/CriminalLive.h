#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"
#include "scenario/PlayerRecord.h"

/* Thief walker (Pharaoh.exe 0x00492770): waits beside its spawn point, walks to the
   building chosen by the criminal target search and steals a difficulty share of the
   mansion savings or the stored treasury funds. */
typedef struct ThiefLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*findTarget)(void *,int32_t); /* 0x00492650 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*refreshMoneyValues)(void *); /* 0x004684E0 */
    void (*postWarning)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const uint32_t *difficulty; /* 0x00E39080, index 0..4 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    int32_t *moneyPopup; /* 0x00E950DC */
    const int32_t *walkImage; /* 0x00F55DEC */
    const int32_t *deathImage; /* 0x00F55DF4 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} ThiefLive;
void WalkerThiefActionLive(const ThiefLive *c); /* 0x00492770 */

/* Tomb robber walker (Pharaoh.exe 0x004930B0): lurks, walks to the entry tile of the
   monument picked by the robber target search and robs it; the kingdom rating drops
   by {2,4,6,8,10} (difficulty), halved for a monument still under construction. */
typedef struct TombRobberLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*findTarget)(void *,int32_t); /* 0x00492D20 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*changeKingdom)(void *,int32_t); /* 0x004E96C0 */
    void (*postWarning)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
    void (*consumeResource)(void *); /* 0x00492FC0 */
    void (*mausoleumEntry)(void *,int32_t,int32_t *,int32_t *); /* 0x004E0CC0 */
    void (*pyramidEntry)(void *,int32_t,int32_t *,int32_t *); /* 0x004F6420 */
    void (*smallTombEntry)(void *,int32_t,int32_t *,int32_t *); /* 0x00545A30 */
    void (*mediumTombEntry)(void *,int32_t,int32_t *,int32_t *); /* 0x00558F00 */
    void (*largeTombEntry)(void *,int32_t,int32_t *,int32_t *); /* 0x00556230 */
    void (*grandTombEntry)(void *,int32_t,int32_t *,int32_t *); /* 0x0054F8A0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const uint32_t *difficulty; /* 0x00E39080, index 0..4 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *walkImage; /* 0x00F5712C */
    const int32_t *deathImage; /* 0x00F57134 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} TombRobberLive;
void WalkerTombRobberActionLive(const TombRobberLive *c); /* 0x004930B0 */
