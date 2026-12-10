#include "pharaoh/ui/custom_map_selection.h"

#include <stddef.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

/* Native 0x00704C00: the list and the mission indexes 0x0041DF70 stores
   at the list + 0x1C (0x00704C1C). */
typedef struct NativeMapList {
    PharaohFileList list;
    int32_t mission_ids[100];
} NativeMapList;

_Static_assert(offsetof(NativeMapList, mission_ids) == 0x1c,
    "mission indexes follow the list");

int main(void)
{
    PharaohCampaign campaign = { 0 };
    PharaohCustomMapSelectionState selection = { 0 };
    NativeMapList files;
    PharaohFileListIndexContext index;

    pharaoh_mission_file_list_initialize(&files.list);
    selection.files = &files.list;
    selection.mission_ids = files.mission_ids;
    selection.campaign = &campaign;
    selection.campaign_mode = 1;
    index.use_builtin = &selection.campaign_mode;
    index.builtin_count = &campaign.mission_name_count;
    selection.file_index = &index;
    memcpy(campaign.mission_names[0], "First mission", sizeof("First mission"));
    memcpy(campaign.mission_names[1], "Second mission", sizeof("Second mission"));
    memcpy(campaign.mission_names[2], "Third mission", sizeof("Third mission"));
    campaign.mission_name_count = 3;
    selection.first_visible_file = 7;
    selection.selected_file = 2;
    selection.visible_rows = 13;

    /* Campaign mode: the indexes in source order, no sort or extension cut. */
    pharaoh_map_selection_load(&selection, "maps\\*.map");
    CHECK(files.list.count == 3);
    CHECK(selection.file_count == 3);
    CHECK(strcmp(pharaoh_map_selection_entry_name(&selection, 0), "First mission") == 0);
    CHECK(strcmp(pharaoh_map_selection_entry_name(&selection, 1), "Second mission") == 0);
    CHECK(strcmp(pharaoh_map_selection_entry_name(&selection, 2), "Third mission") == 0);
    CHECK(selection.first_visible_file == 7);
    CHECK(selection.selected_file == 2);
    selection.first_visible_file = 0;
    CHECK(pharaoh_custom_map_selection_select_visible(&selection, 2) != 0);
    CHECK(selection.selected_file == 2);

    pharaoh_file_list_destroy(&files.list);
    return 0;
}
