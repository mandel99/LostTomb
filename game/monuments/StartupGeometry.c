#include "monuments/StartupGeometry.h"

void AbuSimbelPartGeometryInitialize(
    ProjectionRecord parts[AbuSimbelPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, AbuSimbelPartCount,
        settings);
}

void LibraryPartGeometryInitialize(
    ProjectionRecord parts[LibraryPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, LibraryPartCount,
        settings);
}

void CaesareumPartGeometryInitialize(
    ProjectionRecord parts[CaesareumPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, CaesareumPartCount,
        settings);
}

void LighthousePartGeometryInitialize(
    ProjectionRecord parts[LighthousePartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, LighthousePartCount,
        settings);
}

void SmallTombPartGeometryInitialize(
    ProjectionRecord parts[SmallTombPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, SmallTombPartCount,
        settings);
}

void MediumTombPartGeometryInitialize(
    ProjectionRecord parts[MediumTombPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, MediumTombPartCount,
        settings);
}

void LargeTombPartGeometryInitialize(
    ProjectionRecord parts[LargeTombPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, LargeTombPartCount,
        settings);
}

void GrandTombPartGeometryInitialize(
    ProjectionRecord parts[GrandTombPartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, GrandTombPartCount,
        settings);
}

void SunTemplePartGeometryInitialize(
    ProjectionRecord parts[SunTemplePartCount],
    const ProjectionSettings *settings)
{
    ProjectionRecordsUpdate(parts, SunTemplePartCount,
        settings);
}
