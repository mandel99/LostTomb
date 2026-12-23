#include "runtime/MusicManager.h"
#include "runtime/MusicPopulation.h"

#include <string.h>

void MusicManagerSetEnabled(MusicManager *manager,
                                       int32_t enabled)
{
    manager->enabled = enabled;
}

MusicManager *MusicManagerConstruct(
    MusicManager *manager)
{
    int32_t *tail = &manager->enabled;
    int32_t index;

    for (index = 0; index < 9; ++index)
        tail[index] = 0;
    for (index = 0; index < 53; ++index) {
        MusicCategory *category = &manager->categories[index];
        category->trackCount = 0;
        memset(category->tracks, 0, sizeof(category->tracks));
        memset(category->ambientAfter, 0, sizeof(category->ambientAfter));
        /* Native 0x00539550 intentionally leaves ambientCount untouched. */
    }
    return manager;
}

/* Complete typed translation of the global-object thunk at 0x004CDFC0. */
void MusicGlobalConstruct(MusicManager *manager)
{
    (void)MusicManagerConstruct(manager);
}

static void CopyTrackPath(char *destination, const char *source)
{
    do {
        *destination = *source;
        ++destination;
    } while (*source++ != '\0');
}

int32_t MusicManagerAddTrack(MusicManager *manager,
    const char *path, int32_t categoryIndex, int32_t delay,
    int32_t minimumPopulation, int32_t maximumPopulation, int32_t ambient)
{
    MusicCategory *category;
    MusicTrack *track;
    int32_t index;

    /* 0x005395E0 rejects only an index above 53 (CMP 35h / JLE), so 53 of
       the 53 categories passes, as in the native. */
    if (categoryIndex > 53)
        return -1;
    category = manager->categories + categoryIndex;

    if (ambient != 0) {
        index = category->ambientCount;
        if (index == 10)
            return -1;
        track = &category->tracks[50 + index];
        CopyTrackPath(track->path, path);
        track->delay = delay;
        track->minimumPopulation = 0;
        track->maximumPopulation = 0;
        ++category->ambientCount;
    } else {
        index = category->trackCount;
        if (index == 50)
            return -1;
        track = &category->tracks[index];
        CopyTrackPath(track->path, path);
        track->delay = delay;
        track->minimumPopulation = minimumPopulation;
        track->maximumPopulation = maximumPopulation;
        ++category->trackCount;
    }
    return 1;
}

static int32_t MusicLookAhead(const MusicCategory *category,
    int32_t index)
{
    int32_t value;
    const unsigned char *address = (const unsigned char *)category +
        offsetof(MusicCategory, ambientAfter) +
        (uint32_t)index * sizeof(int32_t);
    memcpy(&value, address, sizeof(value));
    return value;
}

void MusicManagerUpdate(MusicUpdateState *state)
{
    MusicManager *manager = state->manager;
    MusicCategory *category;

    if (state->soundReady == 0 || state->windowActive == 0)
        return;

    if (manager->phase == 0) {
        MusicManagerSelectPopulationRange(manager,
            state->categoryIndex, state->population, 0);
    }
    state->setVolume(state->userData, state->volume);

    switch (manager->phase) {
    case 0:
        category = &manager->categories[state->categoryIndex];
        if (category->trackCount > 0) {
            state->playStream(state->userData,
                category->tracks[manager->currentTrack].path, 0, 1);
            category = &manager->categories[state->categoryIndex];
            *state->delayMs =
                (uint32_t)category->tracks[manager->currentTrack].delay * 1000u;
            manager->waiting = 0;
            manager->currentTrack =
                (int32_t)((uint32_t)manager->currentTrack + 1u);
            manager->phase = MusicLookAhead(category,
                manager->currentTrack) != 1 ? 2 : 1;
        }
        break;
    case 1:
        category = &manager->categories[state->categoryIndex];
        if (category->ambientCount > 0) {
            const uint32_t random = CrtRandomNext(state->random);
            const int32_t product = (int32_t)(random *
                (uint32_t)category->ambientCount);
            const int32_t ambient = product / 32768;
            state->playStream(state->userData,
                category->tracks[50 + ambient].path, 0, 1);
        }
        manager->phase = 2;
        break;
    case 2:
        manager->phase = 3;
        manager->tick = state->milliseconds(state->userData);
        break;
    case 3:
    {
        const uint32_t now = state->milliseconds(state->userData);
        if (manager->tick + *state->delayMs < now) {
            if (manager->currentTrack > manager->lastTrack)
                manager->currentTrack = manager->firstTrack;
            manager->phase = 0;
            manager->waiting = 1;
        }
        break;
    }
    default:
        break;
    }
}
