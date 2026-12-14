#ifdef NDEBUG
#undef NDEBUG
#endif

#include "runtime/MusicPopulation.h"

#include <assert.h>

int main(void)
{
    MusicManager manager = {0};
    MusicCategory *category = &manager.categories[3];

    category->trackCount = 4;
    category->tracks[0].minimumPopulation = 0;
    category->tracks[0].maximumPopulation = 100;
    category->tracks[1].minimumPopulation = 50;
    category->tracks[1].maximumPopulation = 200;
    category->tracks[2].minimumPopulation = 150;
    category->tracks[2].maximumPopulation = 300;
    category->tracks[3].minimumPopulation = 301;
    category->tracks[3].maximumPopulation = 400;

    manager.currentTrack = 0;
    MusicManagerSelectPopulationRange(&manager, 3, 175, 1);
    assert(manager.firstTrack == 1 && manager.lastTrack == 2);
    assert(manager.currentTrack == 1 && manager.previousTrack == 1);
    assert(manager.phase == 1);

    manager.phase = 9;
    MusicManagerSelectPopulationRange(&manager, 3, 175, 0);
    assert(manager.firstTrack == 1 && manager.lastTrack == 2);
    assert(manager.currentTrack == 1 && manager.previousTrack == 1);
    assert(manager.phase == 9);

    manager.currentTrack = 2;
    manager.waiting = 1;
    MusicManagerSelectPopulationRange(&manager, 3, 500, 1);
    assert(manager.firstTrack == 4 && manager.lastTrack == 3);
    assert(manager.currentTrack == 4 && manager.previousTrack == 4);
    assert(manager.phase == 9);

    MusicManagerSetRange(&manager, -2, 7);
    assert(manager.firstTrack == -2 && manager.lastTrack == 7);
    return 0;
}
