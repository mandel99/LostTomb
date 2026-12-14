#include "rendering/MonumentSpotAnimation.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>

enum { MonumentSpotIdle = 3 };

_Static_assert(sizeof(MonumentWorkSpotBinding) == 16 &&
               offsetof(MonumentWorkSpotBinding,
                        initialWorkRemaining) == 12 &&
               offsetof(MonumentWorkSpotBinding, spot) == 8,
               "native monument work-spot binding layout changed");

static int32_t WrappedAdd3(int32_t a, int32_t b, int32_t c)
{
    return (int32_t)((uint32_t)a + (uint32_t)b + (uint32_t)c);
}

static int32_t ScaledDifference(int32_t difference, int32_t frame,
    int32_t lastFrame)
{
    return (int32_t)((uint32_t)difference * (uint32_t)frame) / lastFrame;
}

static void GetDrawInfoForView(
    const MonumentSpotDrawContext *context,
    const MonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image, int32_t view)
{
    const MonumentAnimScript *script;
    const MonumentAnimSequence *sequence;
    const MonumentAnimImages *images;
    const MonumentAnimPosition *positionFrom;
    const MonumentAnimPosition *positionTo;
    int32_t imageAdd;
    int32_t knownImage;
    int32_t difference;

    /* Native write order is observable if output pointers alias. */
    *x = 0;
    *y = 0;
    *image = 0;
    if (spot->mode == MonumentSpotIdle || spot->script < 0 ||
        spot->script >= MonumentAnimationScriptCount) return;

    script = &context->scripts[spot->script];
    if (spot->sequence < 0 || spot->sequence >= script->sequenceCount) return;
    sequence = &script->sequences[spot->sequence];
    imageAdd = spot->reverse != 0 ? sequence->imageAddReverse[view] :
        sequence->imageAdd[view];
    if (imageAdd < 0 || sequence->images < 0 ||
        sequence->images >= script->imageCount) return;
    if (sequence->positionFrom < 0 ||
        sequence->positionFrom >= script->positionCount ||
        sequence->positionTo < 0 ||
        sequence->positionTo >= script->positionCount) return;
    if (spot->frame < 0 || spot->frame > sequence->lastFrame) return;

    images = &script->images[sequence->images];
    positionFrom = &script->positions[
        sequence->positionFrom * MonumentAnimationViews + view];
    positionTo = &script->positions[
        sequence->positionTo * MonumentAnimationViews + view];

    *image = (int32_t)((uint32_t)(spot->frame % images->frames) *
        (uint32_t)images->frameStep +
        context->groups[images->imageGroup].firstImage +
        (uint32_t)images->imageOffset + (uint32_t)imageAdd);
    difference = (int32_t)((uint32_t)positionTo->x -
        (uint32_t)positionFrom->x);
    *x = WrappedAdd3(ScaledDifference(difference, spot->frame,
        sequence->lastFrame), script->xOffset, positionFrom->x);
    difference = (int32_t)((uint32_t)positionTo->y -
        (uint32_t)positionFrom->y);
    *y = WrappedAdd3(ScaledDifference(difference, spot->frame,
        sequence->lastFrame), script->yOffset, positionFrom->y);

    knownImage = context->imageRecordCount <= *image ? 0 : *image;
    *x = (int32_t)((uint32_t)*x -
        (uint32_t)(int32_t)context->images[knownImage].spriteOffsetX);
    knownImage = context->imageRecordCount <= *image ? 0 : *image;
    *y = (int32_t)((uint32_t)*y -
        (uint32_t)(int32_t)context->images[knownImage].spriteOffsetY);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0041F910. */
void MonumentSpotGetDrawInfo(
    const MonumentSpotDrawContext *context,
    const MonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image)
{
    GetDrawInfoForView(context, spot, x, y, image,
        context->mapOrientation / 2);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0041FAD0. */
void MonumentSpotGetDrawInfoForDirection(
    const MonumentSpotDrawContext *context,
    const MonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image, int32_t direction)
{
    int32_t view = direction - context->mapOrientation / 2;
    if (view < 0) view += MonumentAnimationViews;
    GetDrawInfoForView(context, spot, x, y, image, view);
}

/* Complete one-callee C translation of Pharaoh.exe 0x0041FCA0. */
void MonumentSpotStart(
    MonumentSpotAnimation *spot, int16_t mode,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    const MonumentAnimScript *script;
    const MonumentAnimTransition *transitions;
    const MonumentAnimTransition *choice;
    int32_t row;
    int32_t choiceCount;

    spot->mode = mode;
    if (spot->script < 0 || spot->script >= scriptCount)
        return;

    script = &scripts[spot->script];
    spot->sequence = -1;
    if (script->transitionCount <= 0)
        return;

    transitions = (const MonumentAnimTransition *)script->transitions;
    for (row = 0; row < script->transitionCount; ++row) {
        if (transitions[row * 5].sequence < 0)
            break;
    }
    if (row == script->transitionCount)
        return;

    choice = &transitions[row * 5 + 1];
    for (choiceCount = 0; choiceCount < 4; ++choiceCount) {
        if (choice[choiceCount].sequence < 0)
            break;
    }
    if (choiceCount == 0)
        return;

    choice += (int32_t)(CrtRandomNext(random) %
        (uint32_t)choiceCount);
    spot->sequence = choice->sequence;
    spot->reverse = choice->reverse;
    if (spot->sequence < 0 || spot->sequence >= script->sequenceCount) {
        spot->sequence = -1;
        return;
    }
    spot->frame = spot->reverse != 0 ?
        script->sequences[spot->sequence].lastFrame : 0;
}

static void ResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    int32_t count, const MonumentAnimScript *scripts,
    int32_t scriptCount, CrtRandom *random)
{
    int32_t index;
    for (index = 0; index < count; ++index) {
        MonumentSpotAnimation *spot = bindings[index].spot;
        spot->walkerId = 0;
        MonumentSpotStart(spot, MonumentSpotIdle,
            scripts, scriptCount, random);
        spot->workRemaining = bindings[index].initialWorkRemaining;
    }
}

/* Complete one-callee C translations of the six native reset loops. */
void SphinxResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    ResetWorkSpots(bindings, 22, scripts, scriptCount, random);
}

void SunTempleResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    ResetWorkSpots(bindings, 13, scripts, scriptCount, random);
}

void LibraryResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    ResetWorkSpots(bindings, 27, scripts, scriptCount, random);
}

void AbuSimbelResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    ResetWorkSpots(bindings, 56, scripts, scriptCount, random);
}

void CaesareumResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    ResetWorkSpots(bindings, 27, scripts, scriptCount, random);
}

void LighthouseResetWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    ResetWorkSpots(bindings, 15, scripts, scriptCount, random);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004212F0. */
void RoyalTombResetWorkSpots(
    const MonumentWorkSpotGroup groups[25],
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    int32_t groupIndex;
    for (groupIndex = 0; groupIndex < 25; ++groupIndex) {
        const MonumentWorkSpotBinding *bindings = groups[groupIndex].bindings;
        int32_t spotIndex;
        for (spotIndex = 0; spotIndex < 3; ++spotIndex) {
            MonumentSpotAnimation *spot = bindings[spotIndex].spot;
            spot->walkerId = 0;
            MonumentSpotStart(spot, MonumentSpotIdle,
                scripts, scriptCount, random);
            spot->workRemaining = groups[groupIndex].initialWorkOverride != NULL ?
                groups[groupIndex].initialWorkOverride[spotIndex].initialWorkRemaining :
                bindings[spotIndex].initialWorkRemaining;
        }
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E5B90. */
void ObeliskResetWorkSpots(int16_t buildingType,
    const MonumentWorkSpotBinding smallBindings[10],
    const MonumentWorkSpotBinding largeBindings[18],
    const MonumentAnimScript *scripts, int32_t scriptCount,
    CrtRandom *random)
{
    const MonumentWorkSpotBinding *bindings =
        buildingType == SmallObelisk ? smallBindings : largeBindings;
    ResetWorkSpots(bindings, buildingType == SmallObelisk ? 10 : 18,
        scripts, scriptCount, random);
}

/* Complete two-callee C translation of Pharaoh.exe 0x0041FDB0. */
void MonumentSpotAnimate(MonumentSpotAnimation *spot,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{
    const MonumentAnimScript *script;
    const MonumentAnimSequence *sequence;
    const MonumentAnimTransition *transitions;
    const MonumentAnimTransition *row = NULL;
    const MonumentAnimTransition *choice;
    int32_t rowIndex;
    int32_t choiceCount;

    if (spot->walkerId != 0 &&
        walkers[spot->walkerId].actionState != spot->walkerAction) {
        spot->walkerId = 0;
        spot->walkerAction = 0;
        spot->mode = MonumentSpotIdle;
        return;
    }
    if (spot->mode == 2 || spot->mode == MonumentSpotIdle ||
        spot->script < 0 || spot->script >= scriptCount) return;

    script = &scripts[spot->script];
    if (spot->sequence < 0 || spot->sequence >= script->sequenceCount) return;
    sequence = &script->sequences[spot->sequence];
    spot->frame += spot->reverse != 0 ? -1 : 1;
    if (spot->frame >= 0 && spot->frame <= sequence->lastFrame) return;

    if (spot->mode == 1) {
        spot->frame = spot->frame > sequence->lastFrame ?
            sequence->lastFrame : 0;
        return;
    }

    transitions = (const MonumentAnimTransition *)script->transitions;
    for (rowIndex = 0; rowIndex < script->transitionCount; ++rowIndex) {
        row = &transitions[rowIndex * 5];
        if (row->sequence == spot->sequence && row->reverse == spot->reverse)
            break;
    }
    if (rowIndex >= script->transitionCount) {
        MonumentSpotStart(spot, MonumentSpotIdle,
            scripts, scriptCount, random);
        return;
    }

    choice = row + 1;
    for (choiceCount = 0; choiceCount < 4; ++choiceCount) {
        if (choice[choiceCount].sequence < 0) break;
    }
    if (choiceCount == 0) {
        MonumentSpotStart(spot, MonumentSpotIdle,
            scripts, scriptCount, random);
        return;
    }

    choice += (int32_t)(CrtRandomNext(random) %
        (uint32_t)choiceCount);
    spot->sequence = choice->sequence;
    spot->reverse = choice->reverse;
    if (spot->sequence < 0 || spot->sequence >= script->sequenceCount) {
        MonumentSpotStart(spot, MonumentSpotIdle,
            scripts, scriptCount, random);
        return;
    }
    spot->frame = spot->reverse != 0 ?
        script->sequences[spot->sequence].lastFrame : 0;
}

static void AnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    int32_t count, const MonumentAnimScript *scripts,
    int32_t scriptCount, const WalkerQueryRecord *walkers,
    CrtRandom *random)
{
    int32_t index;
    for (index = 0; index < count; ++index) {
        MonumentSpotAnimate(bindings[index].spot, scripts,
            scriptCount, walkers, random);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x0041FF20. */
void SphinxAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{ AnimateWorkSpots(bindings, 22, scripts, scriptCount, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x0041FF40. */
void SunTempleAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{ AnimateWorkSpots(bindings, 13, scripts, scriptCount, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x004206D0. */
void LibraryAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{ AnimateWorkSpots(bindings, 27, scripts, scriptCount, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420A10. */
void AbuSimbelAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{ AnimateWorkSpots(bindings, 56, scripts, scriptCount, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420D40. */
void CaesareumAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{ AnimateWorkSpots(bindings, 27, scripts, scriptCount, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x00421040. */
void LighthouseAnimateWorkSpots(const MonumentWorkSpotBinding *bindings,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{ AnimateWorkSpots(bindings, 15, scripts, scriptCount, walkers, random); }

/* Complete one-callee C translation of Pharaoh.exe 0x004216D0. */
void RoyalTombAnimateWorkSpots(
    MonumentWorkSpotGroup groups[25],
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{
    int32_t group;
    for (group = 0; group < 25; ++group) {
        AnimateWorkSpots(groups[group].bindings, 3, scripts, scriptCount,
            walkers, random);
    }
}

/* Complete query-plus-loop C translation of Pharaoh.exe 0x004E5A80. */
void ObeliskAnimateWorkSpots(
    const MonumentAnimationRegistry *registry,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{
    const int32_t buildingId = registry->findIncompleteObelisk(registry->findUser);
    const int16_t *type;
    int32_t index;
    if (buildingId == 0) return;
    /* The native re-reads the type for the bound and the table each spot. */
    type = &registry->buildings[buildingId].buildingType;
    for (index = 0; index < (*type == 207 ? 10 : 18); ++index) {
        const MonumentWorkSpotBinding *spots =
            *type == 207 ? registry->smallObelisk : registry->largeObelisk;
        MonumentSpotAnimate(spots[index].spot, scripts,
            scriptCount, walkers, random);
    }
}

/* Complete eight-callee dispatcher translation of Pharaoh.exe 0x0041FF60. */
void MonumentAnimateAll(
    const MonumentAnimationRegistry *registry,
    const MonumentAnimScript *scripts, int32_t scriptCount,
    const WalkerQueryRecord *walkers, CrtRandom *random)
{
    SphinxAnimateWorkSpots(registry->sphinx, scripts,
        scriptCount, walkers, random);
    ObeliskAnimateWorkSpots(registry, scripts, scriptCount,
        walkers, random);
    SunTempleAnimateWorkSpots(registry->sunTemple, scripts,
        scriptCount, walkers, random);
    CaesareumAnimateWorkSpots(registry->caesareum, scripts,
        scriptCount, walkers, random);
    RoyalTombAnimateWorkSpots(registry->royalTomb, scripts,
        scriptCount, walkers, random);
    LibraryAnimateWorkSpots(registry->library, scripts,
        scriptCount, walkers, random);
    AbuSimbelAnimateWorkSpots(registry->abuSimbel, scripts,
        scriptCount, walkers, random);
    LighthouseAnimateWorkSpots(registry->lighthouse, scripts,
        scriptCount, walkers, random);
}
