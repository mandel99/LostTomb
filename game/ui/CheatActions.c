#include "ui/CheatActions.h"
#include "map/OrientationIds.h"
#include "religion/GodIds.h"
#include "ui/WindowIds.h"
#include "military/FormationRecord.h"

void CheatAncientAstronauts(
    const AncientAstronautOperations *operations)
{
    if (operations->monumentEffectLevel(operations->userData) != 0)
        operations->applyMonumentEffect(operations->userData, 2);
}

void CheatSideShow(uint8_t *enabled)
{
    *enabled = *enabled == 0;
}

void CheatPharaohsTomb(uint8_t *flagA, uint8_t *flagB)
{
    *flagA = 1;
    *flagB = 1;
}

void CheatTreasureChest(const TreasureChestState *state)
{
    const int32_t treasury = *state->treasury;
    if (treasury < 15000) {
        *state->treasury = (int32_t)((uint32_t)treasury + 1000u);
        *state->auxiliaryValue =
            (int32_t)((uint32_t)*state->auxiliaryValue + 1000u);
    }
}

enum { CheatForced = 1, LocustMessage = 0x1e3, FrogMessage = 0x1e4, HailMessage = 0x1e5, BloodMessage = 0x1e6,
    FrogStrength = 6, BloodStrength = 5, JailBreakCriminals = 3, MummyMessage = 0x1f0, MummyEffect = 10, EditorRunning = 1 };

static void GodCheat(const CheatEventOperations *o, int32_t god, int32_t effect)
{
    o->godTrigger(o->userData, god, CheatForced, effect);
}

static void PostUrgent(const CheatEventOperations *o, int32_t message)
{
    *o->messageUrgent = 1;
    o->postMessage(o->userData, message, 0, 0, 0, 0);
}

void CheatLifeFromDeath(const CheatEventOperations *o) { GodCheat(o, Osiris, 1); }
void CheatBounty(const CheatEventOperations *o) { GodCheat(o, Osiris, 2); }
void CheatMummysCurse(const CheatEventOperations *o) { GodCheat(o, Osiris, 3); }
void CheatUnderworld(const CheatEventOperations *o) { GodCheat(o, Osiris, 4); }
void CheatPharaohsGlory(const CheatEventOperations *o) { GodCheat(o, Ra, 1); }
void CheatSunDisk(const CheatEventOperations *o) { GodCheat(o, Ra, 2); }
void CheatMesektet(const CheatEventOperations *o) { GodCheat(o, Ra, 3); }
void CheatBirdOfPrey(const CheatEventOperations *o) { GodCheat(o, Ra, 4); }
void CheatSupremeCraftsman(const CheatEventOperations *o) { GodCheat(o, Ptah, 1); }
void CheatNobleDjed(const CheatEventOperations *o) { GodCheat(o, Ptah, 2); }
void CheatBigDave(const CheatEventOperations *o) { GodCheat(o, Ptah, 3); }
void CheatGrenow(const CheatEventOperations *o) { GodCheat(o, Ptah, 4); }
void CheatSpiritOfTyphon(const CheatEventOperations *o) { GodCheat(o, Seth, 1); }
void CheatTyphonianRelief(const CheatEventOperations *o) { GodCheat(o, Seth, 2); }
void CheatFuryOfSeth(const CheatEventOperations *o) { GodCheat(o, Seth, 3); }
void CheatSethStrikes(const CheatEventOperations *o) { GodCheat(o, Seth, 4); }
void CheatCatNip(const CheatEventOperations *o) { GodCheat(o, Bast, 1); }
void CheatMeow(const CheatEventOperations *o) { GodCheat(o, Bast, 2); }
void CheatCatFight(const CheatEventOperations *o) { GodCheat(o, Bast, 3); }
void CheatKittyLitter(const CheatEventOperations *o) { GodCheat(o, Bast, 4); }

void CheatCropBusters(const CheatEventOperations *o)
{
    PostUrgent(o, LocustMessage);
    o->locusts(o->userData);
}

void CheatAmphibiousAssault(const CheatEventOperations *o)
{
    PostUrgent(o, FrogMessage);
    o->frogs(o->userData, FrogStrength);
}

void CheatHailToTheChief(const CheatEventOperations *o)
{
    PostUrgent(o, HailMessage);
    o->hailstorm(o->userData);
}

void CheatCrimsonTide(const CheatEventOperations *o)
{
    PostUrgent(o, BloodMessage);
    o->healthSweep(o->userData, BloodStrength);
}

void CheatJailBreak(const CheatEventOperations *o)
{
    o->spawnCriminals(o->userData, JailBreakCriminals);
}

/* Native 0x0041CCB0 announces the mummy event unless the editor DWORD
   0x00605A3C is 1; the flag is set either way. */
void CheatMummysRevenge(const CheatEventOperations *o)
{
    if (*o->editorActive != EditorRunning) {
        PostUrgent(o, MummyMessage);
        o->spawnEffect(o->userData, MummyEffect);
    }
    *o->mummyRevenge = 1;
}

enum { HippoType = 0x54, HippoAllocationMode = 5, HippoCount = 8, HippoAttempts = 8,
    HippoFormationWait = 0x18, HippoAction = 0x19, HippoWait = 1000, HippoCombatProperty = 7,
    MapRowStride = 228 };

/* The generator step 0x004D7090 inlines: the 7-bit value enters the pool,
   then both 31-step LFSR seeds advance. */
static void CheatRandomAdvance(const RandomGeneratorContext *r)
{
    int32_t i = *r->poolIndex;
    r->pool[i] = r->values->random1_7Bit;
    *r->poolIndex = ++i;
    if (i >= RandomPoolLength) *r->poolIndex = 0;
    RandomGeneratorValues *const v = r->values;
    uint32_t a = v->seed1, b = v->seed2;
    for (int32_t step = 0; step < 31; ++step) {
        a = (a >> 1) | (((a ^ (a >> 4)) & 1u) << 30);
        b = (b >> 1) | (((b ^ (b >> 4)) & 1u) << 30);
    }
    v->seed1 = a; v->random1_15Bit = a & 0x7fff; v->random1_7Bit = a & 0x7f;
    v->random1_3Bit = a & 7; v->seed2 = b; v->random2_15Bit = b & 0x7fff;
    v->random2_7Bit = b & 0x7f; v->random2_3Bit = b & 7;
}

void CheatHippoStomp(const CheatHippoStompContext *c)
{
    if (*c->currentWindow != WindowCity) return;
    const int32_t formation = c->allocate(c->userData, HippoType, HippoAllocationMode, OrientationTop,
        *c->tileX, *c->tileY);
    if (formation <= 0) return;
    FormationRecord *const f = &c->formations[formation];
    f->herdKind = 1;
    f->waitTicks = HippoFormationWait;
    f->maximumWalkers = HippoCount;
    for (int32_t ordinal = 0; ordinal < HippoCount; ++ordinal) {
        CheatRandomAdvance(c->random);
        int32_t n = ordinal;
        for (int32_t attempt = 0; attempt < HippoAttempts; ++attempt) {
            /* The native adds the hovered row without the row stride. */
            const int32_t tile = (int32_t)((uint32_t)c->offsets[n].x +
                (uint32_t)c->offsets[n].y * MapRowStride + (uint32_t)*c->gridOrigin +
                (uint32_t)*c->tileX + (uint32_t)*c->tileY);
            const uint8_t allowed = (uint8_t)c->terrainAllowed(c->userData, c->terrain[tile], 0);
            /* 0x0041CE5F: the native search stops at the first tile whose
               terrain is not allowed. The index advances before the test,
               so the walker takes the offset after that tile. */
            if (++n >= HippoAttempts) n = 0;
            if (allowed == 0) break;
        }
        CheatRandomAdvance(c->random);
        const int32_t walker = c->create(c->userData, 1, HippoType,
            c->offsets[n].x + *c->tileX, c->offsets[n].y + *c->tileY,
            (int8_t)(c->random->values->seed1 & 7));
        WalkerRecord *const w = &c->walkers[walker];
        w->actionState = HippoAction;
        w->formationIndex = (int16_t)formation;
        w->waitTicks = HippoWait;
        w->indexInFormation = (uint8_t)ordinal;
        w->framesPerImage = HippoCombatProperty;
        c->searchTarget(c->userData, walker);
    }
}

enum { MockInvasionTarget = 0, MockInvasionEvent = 0x8c, MockAttackMessage = 0x7a,
    MockDistantMessage = 0x139, MockDistantEnemy = 12 };

static void MockAttack(const CheatMockAttackOperations *o, int32_t size,
    int32_t point)
{
    const int32_t tile = o->launch(o->userData, *o->enemyType, size, point,
        MockInvasionTarget, MockInvasionEvent);
    if (tile == 0) return;
    *o->messageUrgent = 1;
    o->postMessage(o->userData, *o->enemyType < MockDistantEnemy ? MockAttackMessage :
        MockDistantMessage, *o->invasionCounter, tile, 0, 0);
}

void CheatMockAttack1(const CheatMockAttackOperations *o) { MockAttack(o, 0xf, 8); }
void CheatMockAttack2(const CheatMockAttackOperations *o) { MockAttack(o, 0x10, 9); }
