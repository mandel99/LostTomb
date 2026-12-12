#ifndef PHARAOH_UI_MENU_MODE_IDS_H
#define PHARAOH_UI_MENU_MODE_IDS_H
/* The editor DWORD 0x00605A3C. The front menu's custom-map arm 0x00418051
   sets 1 and the replay row 0x004185DE clears it; the map selection, the
   sidebar, the top menu bar and the scenario setup read 1 as the map
   editor. */
typedef enum PharaohEditorMode {
    EditorModeGame = 0,
    EditorModeMapEditor = 1
} PharaohEditorMode;

/* The campaign menu tab 0x006FDC98. The campaign action 0x004CB860 sets 0
   for the family history (title 293:5 "[player_name] family", only the
   latest period starts) and 1 for 293:6 "Explore History", whose tabs
   294:38/39 open the individual missions (0x0041C310) or the campaigns. */
typedef enum PharaohCampaignMenuMode {
    CampaignMenuFamily = 0,
    CampaignMenuExploreHistory = 1
} PharaohCampaignMenuMode;

/* The map selection list 0x00704DB0: 0 lists the custom maps (the front
   menu 0x004CB860 clears it), 1 the campaign's individual missions, which
   0x0041C310 sets; that list has 17 buttons and 13 rows. */
typedef enum PharaohMapSelectionList {
    MapSelectionListCustomMaps = 0,
    MapSelectionListCampaignMissions = 1
} PharaohMapSelectionList;

/* The map selection panel 0x00704DAC: 2 shows the prior results and offers
   44:221 "Show Mission Objectives", 3 shows the rating objectives and
   offers 44:220 "Show Prior Results". The individual missions open on 2,
   the custom maps on 3. */
typedef enum PharaohMapSelectionInfo {
    MapSelectionInfoPriorResults = 2,
    MapSelectionInfoObjectives = 3
} PharaohMapSelectionInfo;
#endif
