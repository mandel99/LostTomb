#pragma once

#include <stdint.h>

typedef struct ProjectionRecord {
    uint32_t mapX;
    uint32_t mapY;
    uint32_t preservedWord2;
    uint32_t preservedWord3;
    uint32_t mapTileOffset;
    uint32_t differenceStep;
    uint32_t sumStep;
    uint32_t reverseDifferenceStep;
    uint32_t reverseSumStep;
    uint32_t sumScale;
    uint32_t reverseDifferenceScale;
    uint32_t reverseSumScale;
    uint32_t differenceScale;
} ProjectionRecord;

typedef struct ProjectionSettings {
    uint32_t scale;
    uint32_t step;
} ProjectionSettings;

_Static_assert(sizeof(ProjectionRecord) == 52,
    "The native projection record contains thirteen 32-bit words");

/* Original address 0x004E5140. */
void ProjectionRecordCopy(
    ProjectionRecord *destination,
    const ProjectionRecord *source);

/* Original address 0x004E5190. */
void ProjectionRecordUpdate(
    ProjectionRecord *record,
    const ProjectionSettings *settings);

/* Original address 0x004E52B0. */
void ProjectionRecordsUpdate(
    ProjectionRecord *records,
    int32_t count,
    const ProjectionSettings *settings);
