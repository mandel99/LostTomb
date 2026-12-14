#pragma once

#include "core/RecordGeometry.h"

enum {
    AbuSimbelPartCount = 16,
    LibraryPartCount = 25,
    CaesareumPartCount = 9,
    LighthousePartCount = 2,
    SmallTombPartCount = 167,
    MediumTombPartCount = 158,
    LargeTombPartCount = 437,
    GrandTombPartCount = 513,
    SunTemplePartCount = 100
};

/* settings.scale is native mapTilePixelHeight; settings.step is mapTilePixelWidth. */
/* The native owners update the typed part-record array held by each monument. */
void AbuSimbelPartGeometryInitialize(
    ProjectionRecord parts[AbuSimbelPartCount],
    const ProjectionSettings *settings);
void LibraryPartGeometryInitialize(
    ProjectionRecord parts[LibraryPartCount],
    const ProjectionSettings *settings);
void CaesareumPartGeometryInitialize(
    ProjectionRecord parts[CaesareumPartCount],
    const ProjectionSettings *settings);
void LighthousePartGeometryInitialize(
    ProjectionRecord parts[LighthousePartCount],
    const ProjectionSettings *settings);
void SmallTombPartGeometryInitialize(
    ProjectionRecord parts[SmallTombPartCount],
    const ProjectionSettings *settings);
void MediumTombPartGeometryInitialize(
    ProjectionRecord parts[MediumTombPartCount],
    const ProjectionSettings *settings);
void LargeTombPartGeometryInitialize(
    ProjectionRecord parts[LargeTombPartCount],
    const ProjectionSettings *settings);
void GrandTombPartGeometryInitialize(
    ProjectionRecord parts[GrandTombPartCount],
    const ProjectionSettings *settings);
void SunTemplePartGeometryInitialize(
    ProjectionRecord parts[SunTemplePartCount],
    const ProjectionSettings *settings);
