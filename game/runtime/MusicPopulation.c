#include "runtime/MusicPopulation.h"

void MusicManagerSetRange(MusicManager *manager,
    int32_t firstTrack, int32_t lastTrack)
{
    manager->firstTrack = firstTrack;
    manager->lastTrack = lastTrack;
}

void MusicManagerSelectPopulationRange(
    MusicManager *manager, int32_t categoryIndex, int32_t population,
    int32_t force)
{
    MusicCategory *category = &manager->categories[categoryIndex];
    MusicTrack *currentTrack =
        &category->tracks[manager->currentTrack];

    if (currentTrack->maximumPopulation < population ||
        population < currentTrack->minimumPopulation || force != 0) {
        int32_t first = 0;
        int32_t last;
        int32_t trackCount = category->trackCount;

        while (first < trackCount) {
            const MusicTrack *track = &category->tracks[first];
            if (track->minimumPopulation <= population &&
                population <= track->maximumPopulation) {
                break;
            }
            ++first;
        }

        last = first;
        while (last < trackCount &&
            category->tracks[last].minimumPopulation <= population) {
            ++last;
        }
        MusicManagerSetRange(manager, first, last - 1);
    }

    if (manager->currentTrack < manager->firstTrack ||
        manager->currentTrack > manager->lastTrack) {
        manager->currentTrack = manager->firstTrack;
    }

    if (manager->firstTrack != manager->previousTrack) {
        manager->previousTrack = manager->firstTrack;
        if (manager->waiting == 0) {
            manager->phase = 1;
        }
    }
}
