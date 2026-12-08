#ifndef PHARAOH_LABORER_LIVE_H
#define PHARAOH_LABORER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Monument laborer walker (Pharaoh.exe 0x004A98B0): leaves its work camp across
   country, fetches stone from storage, forms a sled team and hauls the block to a
   pyramid, sun temple, mausoleum, library, caesareum or lighthouse site. */
typedef struct PharaohLaborerLive {
    void *user_data;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*cross_country_setup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*cross_country_advance)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*find_work)(void *,int32_t); /* 0x004BEEB0, this=00D05720 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*arrive_at_farm)(void *,int32_t); /* 0x004BF920, this=00D05720 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*output_debug)(void *,const char *); /* OutputDebugStringA, IAT 0x0056F0F8 */
    void (*update_tomb_parts)(void *,void *,int32_t); /* 0x00547B60, receiver first */
    int32_t (*storage_withdraw)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B570 */
    void (*storage_return)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B2A0 */
    int32_t (*create)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4800 */
    uint8_t (*pyramid_active)(void *,int32_t); /* 0x004EEA10 */
    uint8_t (*sun_temple_active)(void *,int32_t); /* 0x00542110 */
    uint8_t (*library_active)(void *,int32_t); /* 0x0040EC20, this=006FD5D8 */
    uint8_t (*caesareum_active)(void *,int32_t); /* 0x00417590, this=006FD368 */
    uint8_t (*lighthouse_active)(void *,int32_t); /* 0x004E6B20, this=006DE548 */
    uint8_t (*mausoleum_active)(void *,int32_t); /* 0x004E0530 */
    void (*set_layout_target)(void *,int32_t,int32_t); /* 0x004F3000 */
    void (*route_to_destination)(void *,int32_t); /* 0x004B2D20 */
    void (*pair_with_mason)(void *,int32_t); /* 0x004F2CF0 */
    void (*reset_travel)(void *,int32_t); /* 0x004F1CB0 */
    uint8_t (*partner_working)(void *,int32_t); /* 0x004A9730 */
    uint8_t (*route_has_gap)(void *,int32_t); /* 0x004F2BA0 */
    uint8_t (*level_tile)(void *,int32_t,int32_t *,int32_t *,int32_t); /* 0x004F3370 */
    uint8_t (*retarget)(void *,int32_t); /* 0x004F4320 */
    int32_t (*waiting_mason)(void *,int32_t,int32_t); /* 0x004F29E0 */
    void (*walk_on_ramp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void (*begin_travel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F02F0 */
    uint8_t (*advance_travel)(void *,int32_t,int32_t); /* 0x004F1D10 */
    void (*deliver_block)(void *,int32_t); /* 0x004F2960 */
    void (*sun_temple_work)(void *,int32_t,int32_t,int32_t); /* 0x00541DE0 */
    void (*sun_temple_find)(void *,int32_t,int32_t,int32_t); /* 0x00542A80 */
    void (*library_work)(void *,int32_t,int32_t,int32_t); /* 0x0040F0D0, this=006FD5D8 */
    void (*library_find)(void *,int32_t,int32_t,int32_t); /* 0x0040F070, this=006FD5D8 */
    uint8_t (*level_wait)(void *,int32_t); /* 0x004F4440 */
    uint8_t (*processing_blocked)(void *); /* 0x004BF9D0, this=00D05720 */
    void (*mausoleum_work)(void *,int32_t,int32_t,int32_t); /* 0x004E0050 */
    void (*mausoleum_find)(void *,int32_t,int32_t,int32_t); /* 0x004E0C00 */
    uint8_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    void *small_tomb; /* 0x006F9320 */
    void *medium_tomb; /* 0x006F5648 */
    void *large_tomb; /* 0x006DE9E0 */
    void *grand_tomb; /* 0x006E9188 */
    uint8_t *small_tomb_busy; /* 0x006F936C */
    uint8_t *medium_tomb_busy; /* 0x006F5694 */
    uint8_t *large_tomb_busy; /* 0x006DEA2C */
    uint8_t *grand_tomb_busy; /* 0x006E91D4 */
    int32_t *caesareum_pending; /* 0x006FD370 */
    const int32_t *caesareum_mode; /* 0x006FD36C */
    int32_t *lighthouse_pending; /* 0x006DE550 */
    const int32_t *lighthouse_mode; /* 0x006DE54C */
    int32_t *library_pending; /* 0x006FD5E0 */
    const int32_t *library_mode; /* 0x006FD5DC */
    const int32_t *pyramid_countdown; /* 0x0078D7A4 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *death_image; /* 0x00F56094 */
    const int32_t *walk_image; /* 0x00F5608C */
    const int32_t *haul_image; /* 0x00F560B4 */
    const int32_t *work_image; /* 0x00F5609C */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohLaborerLive;
void pharaoh_walker_laborer_action_live(const PharaohLaborerLive *c); /* 0x004A98B0 */
#endif
