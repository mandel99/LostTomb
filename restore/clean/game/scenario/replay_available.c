/* Mission replay availability. */
#include "pharaoh/scenario/replay_available.h"

#include <stdio.h>

uint8_t pharaoh_mission_replay_available(const PharaohReplayAvailableContext *c,
    const PharaohReplayAvailableOperations *o)
{
    char path[100];

    if (*c->custom_map != 0) {
        snprintf(path, sizeof path, "maps\\%s", c->map_name);
        return o->map_exists(o->user_data, path) != 0;
    }
    if (*c->campaign_replay != 1) {
        return 1;
    }
    snprintf(path, sizeof path, "%s\\autosave_replay.sav", o->player_directory(o->user_data));
    return o->file_opens(o->user_data, path) != 0;
}
