#include "ui/CustomMapSelection.h"

#include <stddef.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

/* Native 0x00704C00: the list and the mission indexes 0x0041DF70 stores
   at the list + 0x1C (0x00704C1C). */
typedef struct NativeMapList {
    FileList list;
    int32_t missionIds[100];
} NativeMapList;

_Static_assert(offsetof(NativeMapList, missionIds) == 0x1c,
    "mission indexes follow the list");

int main(void)
{
    Campaign campaign = { 0 };
    CustomMapSelectionState selection = { 0 };
    NativeMapList files;
    FileListIndexContext index;

    MissionFileListInitialize(&files.list);
    selection.files = &files.list;
    selection.missionIds = files.missionIds;
    selection.campaign = &campaign;
    selection.mapList = 1;
    index.useBuiltin = &selection.mapList;
    index.builtinCount = &campaign.missionNameCount;
    selection.fileIndex = &index;
    memcpy(campaign.missionNames[0], "First mission", sizeof("First mission"));
    memcpy(campaign.missionNames[1], "Second mission", sizeof("Second mission"));
    memcpy(campaign.missionNames[2], "Third mission", sizeof("Third mission"));
    campaign.missionNameCount = 3;
    selection.firstVisibleFile = 7;
    selection.selectedFile = 2;
    selection.visibleRows = 13;

    /* Campaign mode: the indexes in source order, no sort or extension cut. */
    MapSelectionLoad(&selection, "maps\\*.map");
    CHECK(files.list.count == 3);
    CHECK(selection.fileCount == 3);
    CHECK(strcmp(MapSelectionEntryName(&selection, 0), "First mission") == 0);
    CHECK(strcmp(MapSelectionEntryName(&selection, 1), "Second mission") == 0);
    CHECK(strcmp(MapSelectionEntryName(&selection, 2), "Third mission") == 0);
    CHECK(selection.firstVisibleFile == 7);
    CHECK(selection.selectedFile == 2);
    selection.firstVisibleFile = 0;
    CHECK(CustomMapSelectionSelectVisible(&selection, 2) != 0);
    CHECK(selection.selectedFile == 2);

    FileListDestroy(&files.list);
    return 0;
}
