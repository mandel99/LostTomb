#pragma once

#include <stdint.h>
#include "military/HerdInitializeLive.h"
#include "military/FormationRecord.h"

typedef struct TreasureChestState {
    int32_t *treasury;        /* current player record +0x0C (0x00EA187C) */
    int32_t *auxiliaryValue; /* current player record +0x44A0 (0x00EA5D10) */
} TreasureChestState;

typedef struct AncientAstronautOperations {
    void *userData;
    int32_t (*monumentEffectLevel)(void *userData); /* 0x004F5340 */
    void (*applyMonumentEffect)(void *userData,
        int32_t amount); /* 0x004F3AA0 */
} AncientAstronautOperations;

/* Complete typed translations of native cheat callbacks 0x0041CC80,
   0x0041CCF0, 0x0041CFC0 and 0x0041CFD0. */
void CheatAncientAstronauts(
    const AncientAstronautOperations *operations);
void CheatSideShow(uint8_t *enabled);
void CheatPharaohsTomb(uint8_t *flagA, uint8_t *flagB);
void CheatTreasureChest(const TreasureChestState *state);

/* Event cheats 0x0041CA80..0x0041CCB0: twenty god cheats (god 0..4, effect 1..4)
   and the disaster, crime and mummy cheats. */
typedef struct CheatEventOperations {
    void *userData;
    void (*godTrigger)(void *userData, int32_t god, int32_t forced, int32_t effect); /* 0x004C47A0 */
    void (*postMessage)(void *userData, int32_t message, int32_t a, int32_t b, int32_t c, int32_t d); /* 0x004E0CF0 */
    void (*locusts)(void *userData); /* 0x004E6EB0 */
    void (*frogs)(void *userData, int32_t strength); /* 0x004E70B0 */
    void (*hailstorm)(void *userData); /* 0x004E6ED0 */
    void (*healthSweep)(void *userData, int32_t strength); /* 0x004E7200 */
    void (*spawnCriminals)(void *userData, int32_t count); /* 0x00469C60 */
    void (*spawnEffect)(void *userData, int32_t effect); /* 0x004E7AC0 */
    int32_t *messageUrgent; /* 0x00E950DC */
    const int32_t *editorActive; /* 0x00605A3C */
    uint8_t *mummyRevenge; /* 0x00EA137C */
} CheatEventOperations;
void CheatLifeFromDeath(const CheatEventOperations *o); /* 0x0041CA80 */
void CheatBounty(const CheatEventOperations *o); /* 0x0041CA90 */
void CheatMummysCurse(const CheatEventOperations *o); /* 0x0041CAA0 */
void CheatUnderworld(const CheatEventOperations *o); /* 0x0041CAB0 */
void CheatPharaohsGlory(const CheatEventOperations *o); /* 0x0041CAC0 */
void CheatSunDisk(const CheatEventOperations *o); /* 0x0041CAD0 */
void CheatMesektet(const CheatEventOperations *o); /* 0x0041CAE0 */
void CheatBirdOfPrey(const CheatEventOperations *o); /* 0x0041CAF0 */
void CheatSupremeCraftsman(const CheatEventOperations *o); /* 0x0041CB00 */
void CheatNobleDjed(const CheatEventOperations *o); /* 0x0041CB10 */
void CheatBigDave(const CheatEventOperations *o); /* 0x0041CB20 */
void CheatGrenow(const CheatEventOperations *o); /* 0x0041CB30 */
void CheatSpiritOfTyphon(const CheatEventOperations *o); /* 0x0041CB40 */
void CheatTyphonianRelief(const CheatEventOperations *o); /* 0x0041CB50 */
void CheatFuryOfSeth(const CheatEventOperations *o); /* 0x0041CB60 */
void CheatSethStrikes(const CheatEventOperations *o); /* 0x0041CB70 */
void CheatCatNip(const CheatEventOperations *o); /* 0x0041CB80 */
void CheatMeow(const CheatEventOperations *o); /* 0x0041CB90 */
void CheatCatFight(const CheatEventOperations *o); /* 0x0041CBA0 */
void CheatKittyLitter(const CheatEventOperations *o); /* 0x0041CBB0 */
void CheatCropBusters(const CheatEventOperations *o); /* 0x0041CBC0 */
void CheatAmphibiousAssault(const CheatEventOperations *o); /* 0x0041CBF0 */
void CheatHailToTheChief(const CheatEventOperations *o); /* 0x0041CC20 */
void CheatCrimsonTide(const CheatEventOperations *o); /* 0x0041CC50 */
void CheatJailBreak(const CheatEventOperations *o); /* 0x0041CCA0 */
void CheatMummysRevenge(const CheatEventOperations *o); /* 0x0041CCB0 */

/* 0x0041CD00 Hippo Stomp: in the city window, a herd formation of eight
   hippos (walker type 0x54) at the hovered tile. */
typedef struct CheatHippoStompContext {
    const uint8_t *currentWindow;     /* 0x00E38DDA */
    const int32_t *tileX, *tileY;    /* 0x00BCA2C8, 0x00BCA2CC */
    const int32_t *gridOrigin;        /* 0x00BCA2D8 */
    const uint32_t *terrain;           /* 0x00AF598C */
    const HerdSpawnOffset *offsets; /* 0x005CD978 */
    FormationRecord *formations;  /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const RandomGeneratorContext *random;
    void *userData;
    int32_t (*allocate)(void *, int32_t type, int32_t mode, int32_t orientation,
        int32_t x, int32_t y); /* 0x004B6FF0 */
    uint32_t (*terrainAllowed)(void *, uint32_t terrain, int8_t mode); /* 0x004EC410 */
    int32_t (*create)(void *, uint8_t owner, int32_t type, int32_t x, int32_t y,
        int8_t direction); /* 0x004B4800 */
    void (*searchTarget)(void *, int32_t walker); /* 0x004EC990 */
} CheatHippoStompContext;
void CheatHippoStomp(const CheatHippoStompContext *c); /* 0x0041CD00 */

/* 0x00446530 mockattack1 and 0x004465A0 mockattack2: launch an invasion of
   the scenario enemy and announce it. */
typedef struct CheatMockAttackOperations {
    void *userData;
    int32_t (*launch)(void *, int32_t kind, int32_t size, int32_t point, int32_t target,
        int32_t event); /* 0x00446A30 */
    void (*postMessage)(void *, int32_t message, int32_t a, int32_t b, int32_t c,
        int32_t d); /* 0x004E0CF0 */
    const int16_t *enemyType;       /* 0x007848FC */
    const int16_t *invasionCounter; /* 0x00775900 */
    int32_t *messageUrgent;         /* 0x00E950DC */
} CheatMockAttackOperations;
void CheatMockAttack1(const CheatMockAttackOperations *o); /* 0x00446530 */
void CheatMockAttack2(const CheatMockAttackOperations *o); /* 0x004465A0 */
