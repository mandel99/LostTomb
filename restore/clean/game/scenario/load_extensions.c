#include "pharaoh/scenario/load_extensions.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/core/percentage_adjust.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohScenarioPlayerRuntime,treasury)==0xc,"player treasury");
_Static_assert(sizeof(PharaohScenarioPlayerRuntime)==0x49d8,"player stride");
static int32_t load_file(const PharaohSaveLoadLive *c,const char *path,int mission)
{
    int32_t difficulty=mission?*c->difficulty:0;
    pharaoh_floodplain_settings_set_defaults(c->flood);
    pharaoh_map_grids_clear_all(c->grids);
    pharaoh_file_directory_reset(c->directory);
    *c->loading_complete=0;
    int32_t fd=(int32_t)pharaoh_crt_open_default_sharing(c->open_shared,path,0x8000,0);
    if(fd==-1) return 1;
    pharaoh_digital_sound_stream_close(c->sound,2,c->sound_ops);
    *c->music_flag=0;
    pharaoh_saved_game_state_read(c->read,fd);
    pharaoh_crt_close_descriptor(c->lowio,(uint32_t)fd);
    if(mission) {
        int32_t player=*c->current_player, pct=c->difficulty_percent[difficulty];
        *c->difficulty=difficulty;
        int32_t value=pharaoh_adjust_by_percentage(c->players[player].treasury,pct);
        player=*c->current_player;
        *c->loading_complete=1;
        c->players[player].treasury=value;
    } else *c->loading_complete=1;
    pharaoh_saved_game_initialize(c->initialize);
    pharaoh_city_undo_storage_reset_links(c->maintenance);
    pharaoh_city_undo_ferry_reset_links(c->maintenance);
    pharaoh_city_undo_repair_reset_links(c->maintenance);
    pharaoh_string_copy(c->saved_name,c->input_name);
    return 0;
}
int32_t pharaoh_saved_game_load_file(const PharaohSaveLoadLive *c,const char *path) { return load_file(c,path,0); }
int32_t pharaoh_mission_load_file(const PharaohSaveLoadLive *c,const char *path) { return load_file(c,path,1); }
int32_t pharaoh_save_delete_refresh(const PharaohSaveDeleteLive *c,const char *path)
{
    char local[260];
    if(pharaoh_crt_delete_file(c->error,path)==-1) return 1;
    pharaoh_string_copy(local,pharaoh_player_directory_path(c->family_directory,c->player_name));
    pharaoh_string_append(local,c->suffix);
    pharaoh_file_selector_initialize(c->selector,0);
    return 0;
}
void pharaoh_player_selection_open_bridge(void (*open_selection)(void)) { open_selection(); }
