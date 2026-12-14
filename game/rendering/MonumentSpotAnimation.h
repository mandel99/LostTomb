#pragma once

#include <stdint.h>

#include "assets/SpriteLibraries.h"
#include "building/TypeQueries.h"
#include "core/CrtRandom.h"
#include "walker/RecordQueries.h"

enum { MonumentAnimationViews = 4,
    MonumentAnimationScriptCount = 253 };

typedef struct MonumentAnimPosition {
    int32_t x;
    int32_t y;
} MonumentAnimPosition;

typedef struct MonumentAnimImages {
    int32_t imageGroup;
    int32_t imageOffset;
    int32_t frames;
    int32_t frameStep;
} MonumentAnimImages;

typedef struct MonumentAnimSequence {
    int32_t positionFrom;
    int32_t positionTo;
    int32_t images;
    int32_t lastFrame;
    int32_t imageAdd[MonumentAnimationViews];
    int32_t imageAddReverse[MonumentAnimationViews];
} MonumentAnimSequence;

typedef struct MonumentAnimTransition {
    int32_t sequence;
    uint8_t reverse;
    uint8_t reserved[3];
} MonumentAnimTransition;

typedef struct MonumentAnimScript {
    const MonumentAnimPosition *positions;
    int32_t positionCount;
    const MonumentAnimImages *images;
    int32_t imageCount;
    const MonumentAnimSequence *sequences;
    int32_t sequenceCount;
    const void *transitions;
    int32_t transitionCount;
    int32_t xOffset;
    int32_t yOffset;
} MonumentAnimScript;

typedef struct MonumentSpotAnimation {
    int32_t script;
    int32_t sequence;
    int32_t frame;
    int32_t workRemaining;
    int16_t mode;
    int16_t walkerId;
    uint8_t walkerAction;
    uint8_t reverse;
    uint8_t reserved[2];
} MonumentSpotAnimation;

typedef struct MonumentWorkSpotBinding {
    uint8_t reserved00[8];
    MonumentSpotAnimation *spot;
    int32_t initialWorkRemaining;
} MonumentWorkSpotBinding;

typedef struct MonumentWorkSpotGroup {
    const MonumentWorkSpotBinding *bindings;
    const MonumentWorkSpotBinding *initialWorkOverride;
} MonumentWorkSpotGroup;

/* 0x0041F910/0x0041FAD0 bound the script index by the built-in count 253,
   read each group's first image (+4, stride 8) and each image record's
   sprite offsets (+0x22/+0x24, stride 0x40) from the main sprite object. */
typedef struct MonumentSpotDrawContext {
    const MonumentAnimScript *scripts; /* 0x005BE9B8 */
    const SpriteGroupRecord *groups;   /* 0x00F55BB0 */
    const SpriteImageRecordContext *images;   /* 0x010D69F8 */
    int32_t imageRecordCount;               /* 0x0126517C */
    int32_t mapOrientation;                  /* 0x00BCA2E0 */
} MonumentSpotDrawContext;

typedef struct MonumentAnimationRegistry {
    const MonumentWorkSpotBinding *sphinx;        /* 0x005C2748 */
    const MonumentWorkSpotBinding *sunTemple;    /* 0x00596080 */
    const MonumentWorkSpotBinding *library;       /* 0x0059EDE8 */
    const MonumentWorkSpotBinding *abuSimbel;    /* 0x005A8140 */
    const MonumentWorkSpotBinding *caesareum;     /* 0x005AD210 */
    const MonumentWorkSpotBinding *lighthouse;    /* 0x005B0058 */
    MonumentWorkSpotGroup *royalTomb;
    const MonumentWorkSpotBinding *smallObelisk; /* 0x00586B08 */
    const MonumentWorkSpotBinding *largeObelisk; /* 0x0058FE48 */
    /* 0x004E5A80 reads the obelisk's type WORD from the building pool on
       every spot iteration; the first unfinished obelisk is 0x004E59C0. */
    const BuildingTypeRecord *buildings;          /* 0x007999D8 */
    int32_t (*findIncompleteObelisk)(void *);          /* 0x004E59C0 */
    void *findUser;
} MonumentAnimationRegistry;

void MonumentSpotGetDrawInfo(
    const MonumentSpotDrawContext *context,
    const MonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image);
void MonumentSpotGetDrawInfoForDirection(
    const MonumentSpotDrawContext *context,
    const MonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image, int32_t direction);
void MonumentSpotStart(
    MonumentSpotAnimation *spot, int16_t mode,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void SphinxResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void SunTempleResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void LibraryResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void AbuSimbelResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void CaesareumResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void LighthouseResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void RoyalTombResetWorkSpots(
    const MonumentWorkSpotGroup groups[25],
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);
void ObeliskResetWorkSpots(int16_t buildingType,
    const MonumentWorkSpotBinding smallBindings[10],
    const MonumentWorkSpotBinding largeBindings[18],
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random);

void MonumentSpotAnimate(MonumentSpotAnimation *spot,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void SphinxAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void SunTempleAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void LibraryAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void AbuSimbelAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void CaesareumAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void LighthouseAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void RoyalTombAnimateWorkSpots(
    MonumentWorkSpotGroup groups[25],
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void ObeliskAnimateWorkSpots(
    const MonumentAnimationRegistry *registry,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
void MonumentAnimateAll(
    const MonumentAnimationRegistry *registry,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random);
