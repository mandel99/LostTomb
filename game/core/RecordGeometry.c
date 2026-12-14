#include "core/RecordGeometry.h"

void ProjectionRecordCopy(
    ProjectionRecord *destination,
    const ProjectionRecord *source)
{
    destination->mapX = source->mapX;
    destination->mapY = source->mapY;
    destination->preservedWord2 = source->preservedWord2;
    destination->preservedWord3 = source->preservedWord3;
    destination->mapTileOffset = source->mapTileOffset;

    /* Preserve the native interleaved word 5..8 / word 9..12 store order. */
    destination->differenceStep = source->differenceStep;
    destination->sumScale = source->sumScale;
    destination->sumStep = source->sumStep;
    destination->reverseDifferenceScale = source->reverseDifferenceScale;
    destination->reverseDifferenceStep = source->reverseDifferenceStep;
    destination->reverseSumScale = source->reverseSumScale;
    destination->reverseSumStep = source->reverseSumStep;
    destination->differenceScale = source->differenceScale;
}

void ProjectionRecordUpdate(
    ProjectionRecord *record,
    const ProjectionSettings *settings)
{
    const uint32_t x = record->mapX;
    const uint32_t y = record->mapY;
    const uint32_t onePlusStep = settings->step + 1u;
    const uint32_t difference = x - y;
    const uint32_t sum = x + y;
    const uint32_t scaledSum = sum * settings->scale;
    const uint32_t steppedSum = sum * onePlusStep;

    /* Unsigned arithmetic intentionally preserves x86 32-bit wraparound. */
    record->mapTileOffset = x + y * 228u;
    record->differenceStep = difference * onePlusStep;
    record->sumScale = scaledSum;
    record->sumStep = steppedSum;
    record->differenceScale = difference * settings->scale;
    record->reverseSumStep = 0u - steppedSum;
    record->reverseDifferenceScale = (y - x) * settings->scale;
    record->reverseDifferenceStep = (y - x) * onePlusStep;
    record->reverseSumScale = 0u - scaledSum;
}

void ProjectionRecordsUpdate(
    ProjectionRecord *records,
    int32_t count,
    const ProjectionSettings *settings)
{
    int32_t index;

    for (index = 0; index < count; ++index) {
        ProjectionRecordUpdate(&records[index], settings);
    }
}
