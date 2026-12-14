#include "ui/MonumentTokens.h"

#include <stdbool.h>
#include <stdio.h>

enum MonumentTokenAmounts {
    StoredUnitsPerLoadCounted = 400,
    StoredUnitsCounted = 4,
    ProgressPerUnit = 100,
    LoadsPerUnit = 400,
    ScriptedStockLimit = 800,
    LibraryStockLimit = 4000,
    LibraryStockFirstPart = 3200,
    CaesareumGraniteRemainder = 8,
    CaesareumGraniteRemainderLoads = 2,
    LibraryCopperRemainderLoads = 8,
    LibraryRemainderSmall = 8,
    LibraryRemainderSmallLoads = 2,
    SphinxStages = 16,
    MonumentProgressComplete = 100,
    AmountTextLoad = 54
};

static bool CountedInLoads(int32_t resource)
{
    return resource == MonumentTokenResourceBricks ||
        resource == MonumentTokenResourceCopper;
}

static int32_t FirstAmount(
    const MonumentTokenContext *context, int32_t value)
{
    return CountedInLoads(context->resources.first) ?
        value * StoredUnitsPerLoadCounted : value * StoredUnitsCounted;
}

static int32_t SecondAmountBricksOnly(
    const MonumentTokenContext *context, int32_t value)
{
    return context->resources.second == MonumentTokenResourceBricks ?
        value * StoredUnitsPerLoadCounted : value * StoredUnitsCounted;
}

static const char *AmountText(const MonumentTokenContext *context,
    TextBuffer buffer, int32_t resource, int32_t amount)
{
    const char *name = context->resourceName(context->userData, resource);
    if (name == NULL) {
        return NULL;
    }
    (void) snprintf(buffer.data, buffer.capacity, "%d %s", amount, name);
    return buffer.data;
}

const char *MonumentTokenLoadsWord(
    const MonumentTokenContext *context, int32_t count)
{
    return context->lookupText(context->userData, TextGroupAmounts,
        (count != 1) + AmountTextLoad);
}

static const char *LoadsText(MonumentTokenContext *context,
    enum MonumentPhraseBufferIndex bufferIndex, int32_t count)
{
    const char *word = MonumentTokenLoadsWord(context, count);
    TextBuffer buffer = context->phraseBuffers[bufferIndex];
    (void) snprintf(buffer.data, buffer.capacity, "%d %s", count, word);
    return buffer.data;
}

static bool RemainingMainLoads(
    const MonumentTokenContext *context, int32_t *count)
{
    int32_t value;
    if (context->buildingType == MonumentTokenPyramid) {
        *count = context->pyramid.mainRemaining;
        return true;
    }
    if (context->buildingType == MonumentTokenSunTemple) {
        value = context->sunTempleMaterial;
    } else if (context->buildingType == MonumentTokenLighthouse) {
        value = context->lighthouse.material;
    } else if (context->buildingType == MonumentTokenCaesareum) {
        value = context->caesareum.material;
        if (context->resources.first == MonumentTokenResourceGranite &&
            value > ScriptedStockLimit) {
            *count = CaesareumGraniteRemainderLoads;
            return true;
        }
    } else if (context->buildingType == MonumentTokenAlexandriaLibrary) {
        int32_t stock = context->library.material;
        if (context->resources.first == MonumentTokenResourceCopper) {
            if (stock > LibraryStockLimit) {
                *count = LibraryCopperRemainderLoads;
                return true;
            }
            value = stock - ScriptedStockLimit;
        } else if (stock > LibraryStockLimit) {
            value = stock - LibraryStockFirstPart;
        } else {
            *count = stock < ScriptedStockLimit ? 0 :
                LibraryRemainderSmallLoads;
            return true;
        }
    } else if (context->buildingType == MonumentTokenMausoleum) {
        value = context->mausoleum.material;
    } else {
        return false;
    }
    *count = value / LoadsPerUnit;
    return true;
}

static bool RemainingMainAmount(const MonumentTokenContext *context,
    int32_t resource, int32_t *amount)
{
    int32_t value;
    if (context->buildingType == MonumentTokenPyramid) {
        *amount = FirstAmount(context, context->pyramid.mainRemaining);
        return true;
    }
    if (context->buildingType == MonumentTokenSunTemple) {
        value = context->sunTempleMaterial;
    } else if (context->buildingType == MonumentTokenCaesareum) {
        value = context->caesareum.material;
        if (resource == MonumentTokenResourceGranite &&
            value > ScriptedStockLimit) {
            *amount = CaesareumGraniteRemainder;
            return true;
        }
    } else if (context->buildingType == MonumentTokenLighthouse) {
        value = context->lighthouse.material;
    } else if (context->buildingType == MonumentTokenAlexandriaLibrary) {
        int32_t stock = context->library.material;
        if (resource == MonumentTokenResourceCopper) {
            *amount = stock > LibraryStockLimit ?
                LibraryStockFirstPart : stock - ScriptedStockLimit;
            return true;
        }
        if (stock <= LibraryStockLimit) {
            *amount = stock < ScriptedStockLimit ? 0 : LibraryRemainderSmall;
            return true;
        }
        value = stock - LibraryStockFirstPart;
    } else if (context->buildingType == MonumentTokenMausoleum) {
        value = context->mausoleum.material;
    } else {
        return false;
    }
    *amount = value / ProgressPerUnit;
    return true;
}

const char *MonumentTokenName(
    const MonumentTokenContext *context)
{
    return context->monumentName(context->userData, context->buildingId);
}

const char *MonumentTokenPercentComplete(
    MonumentTokenContext *context)
{
    int32_t value;
    switch (context->buildingType) {
        case MonumentTokenPyramid:
            value = context->pyramid.percent;
            break;
        case MonumentTokenSmallObelisk:
        case MonumentTokenLargeObelisk:
            value = context->obeliskProgress;
            break;
        case MonumentTokenSphinx:
            value = ((int32_t) context->sphinxStage * MonumentProgressComplete) /
                SphinxStages;
            break;
        case MonumentTokenSunTemple:
            value = context->sunTemplePercent;
            break;
        case MonumentTokenMausoleum:
            value = context->mausoleum.percent;
            break;
        case MonumentTokenAlexandriaLibrary:
            value = context->library.percent;
            break;
        case MonumentTokenCaesareum:
            value = context->caesareum.percent;
            break;
        case MonumentTokenLighthouse:
            value = context->lighthouse.percent;
            break;
        case MonumentTokenSmallRoyalTomb:
        case MonumentTokenMediumRoyalTomb:
        case MonumentTokenLargeRoyalTomb:
        case MonumentTokenGrandRoyalTomb:
            value = context->tombPercent;
            break;
        case MonumentTokenAbuSimbel:
            value = context->abuSimbelPercent;
            break;
        default:
            return NULL;
    }
    if (value < 0) {
        value = 0;
    } else if (value > MonumentProgressComplete) {
        value = MonumentProgressComplete;
    }
    (void) snprintf(context->percentBuffer.data,
        context->percentBuffer.capacity, "%d%%", value);
    return context->percentBuffer.data;
}

const char *MonumentTokenCoursesComplete(
    MonumentTokenContext *context)
{
    (void) snprintf(context->coursesBuffer.data,
        context->coursesBuffer.capacity, "%d", context->pyramid.height);
    return context->coursesBuffer.data;
}

const char *MonumentTokenNeededCurrentMain(
    MonumentTokenContext *context)
{
    return AmountText(context,
        context->phraseBuffers[MonumentBufferNeededCurrentMain],
        context->resources.first,
        FirstAmount(context, context->pyramid.frontierMain));
}

const char *MonumentTokenNeededCurrentSecondary(
    MonumentTokenContext *context)
{
    return AmountText(context,
        context->phraseBuffers[MonumentBufferNeededCurrentSecondary],
        context->resources.second,
        SecondAmountBricksOnly(context, context->pyramid.frontierCasing));
}

const char *MonumentTokenNeededRemainderMain(
    MonumentTokenContext *context)
{
    int32_t amount;
    if (!RemainingMainAmount(context, context->resources.first, &amount)) {
        return NULL;
    }
    return AmountText(context,
        context->phraseBuffers[MonumentBufferNeededRemainderMain],
        context->resources.first, amount);
}

const char *MonumentTokenNeededRemainderSecondary(
    MonumentTokenContext *context)
{
    int32_t amount = CountedInLoads(context->resources.second) ?
        context->pyramid.casingRemaining * StoredUnitsPerLoadCounted :
        context->pyramid.casingRemaining * StoredUnitsCounted;
    return AmountText(context,
        context->phraseBuffers[MonumentBufferNeededRemainderSecondary],
        context->resources.second, amount);
}

const char *MonumentTokenLoadsCurrentMain(
    MonumentTokenContext *context)
{
    int32_t count = context->pyramid.frontierMain;
    const char *word = MonumentTokenLoadsWord(context, count);
    TextBuffer buffer =
        context->phraseBuffers[MonumentBufferLoadsCurrentMain];
    if (word == NULL) {
        return NULL;
    }
    (void) snprintf(buffer.data, buffer.capacity, "%d %s", count, word);
    return buffer.data;
}

const char *MonumentTokenLoadsCurrentSecondary(
    MonumentTokenContext *context)
{
    return LoadsText(context, MonumentBufferLoadsCurrentSecondary,
        context->pyramid.frontierCasing);
}

const char *MonumentTokenLoadsRemainderMain(
    MonumentTokenContext *context)
{
    int32_t count;
    if (!RemainingMainLoads(context, &count)) {
        return NULL;
    }
    return LoadsText(
        context, MonumentBufferLoadsRemainderMain, count);
}

const char *MonumentTokenLoadsRemainderSecondary(
    MonumentTokenContext *context)
{
    return LoadsText(context, MonumentBufferLoadsRemainderSecondary,
        context->pyramid.casingRemaining);
}

const char *MonumentTokenTotalMain(
    MonumentTokenContext *context)
{
    int32_t amount;
    if (context->buildingType == MonumentTokenPyramid) {
        amount = FirstAmount(context, context->pyramid.mainTotal);
    } else if (context->buildingType == MonumentTokenSunTemple) {
        amount = context->sunTempleMaterialTotal / ProgressPerUnit;
    } else if (context->buildingType == MonumentTokenMausoleum) {
        amount = context->mausoleum.materialTotal / ProgressPerUnit;
    } else {
        return NULL;
    }
    return AmountText(context,
        context->phraseBuffers[MonumentBufferTotalMain],
        context->resources.first, amount);
}

const char *MonumentTokenTotalSecondary(
    MonumentTokenContext *context)
{
    return AmountText(context,
        context->phraseBuffers[MonumentBufferTotalSecondary],
        context->resources.second,
        SecondAmountBricksOnly(context, context->pyramid.casingTotal));
}
