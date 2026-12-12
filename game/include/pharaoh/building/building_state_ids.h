#ifndef PHARAOH_BUILDING_BUILDING_STATE_IDS_H
#define PHARAOH_BUILDING_BUILDING_STATE_IDS_H

/* The building record state byte (PharaohBuildingTypeRecord.state).
   The building lifecycle routine 0x004525F0 turns a created building (3)
   into an in-use one (1), removes the tiles of an undone (2) or demolished
   (6) building, removes a ruined house's people before deleting a rubble
   record (4) and deletes a record the game discarded (5). The clear-land
   demolition sets 6; the collapse and fire routines set 4 on the ruined
   building. */
typedef enum PharaohBuildingState {
    BuildingStateUnused = 0,
    BuildingStateInUse = 1,
    BuildingStateUndo = 2,
    BuildingStateCreated = 3,
    BuildingStateRubble = 4,
    BuildingStateDeletedByGame = 5,
    BuildingStateDeletedByPlayer = 6
} PharaohBuildingState;

#endif
