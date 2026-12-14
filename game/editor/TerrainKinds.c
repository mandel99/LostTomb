#include "editor/TerrainKinds.h"
#include "map/TerrainFlags.h"

enum { EditorGridWidth = 228 };

/* Complete C translation of Pharaoh.exe 0x00477A40. */
void EditorTerrainSetRockKind(
    EditorTerrainKindState *state,
    int32_t x, int32_t y, uint32_t kind)
{
    const uint32_t offset = *state->gridOrigin +
        (uint32_t)y * EditorGridWidth + (uint32_t)x;
    const uint32_t terrain = state->terrain[offset];
    *state->currentGridOffset = offset;
    if ((terrain & TerrainMaskAnyRock) == kind) {
        *state->sameKind = 1;
        return;
    }
    *state->changedKind = 1;
    state->terrain[offset] =
        ((terrain & ~TerrainMaskAnyRock) | kind) & (~TerrainMaskSurfaceKinds|TerrainMaskAnyRock);
}

/* What a road or an irrigation ditch leaves of the tile under it. */
#define EditorMaskKeptUnderRoad (~TerrainMaskSurfaceKinds|(uint32_t)(TerrainFlagRoad| \
    TerrainFlagCanal|TerrainFlagFloodplain|TerrainFlagMonumentFloor))

#define DEFINE_TERRAIN_SETTER(name, bit, clearMask) \
void name(EditorTerrainKindState *state, int32_t x, int32_t y) \
{ \
    const uint32_t offset = *state->gridOrigin + \
        (uint32_t)y * EditorGridWidth + (uint32_t)x; \
    *state->currentGridOffset = offset; \
    if ((state->terrain[offset] & (bit)) != 0) { *state->sameKind = 1; return; } \
    *state->changedKind = 1; \
    state->terrain[offset] = (state->terrain[offset] & (clearMask)) | (bit); \
}

/* Complete C translations of Pharaoh.exe 0x004779F0, 0x00477AB0,
 * 0x00477B10, 0x00477B70, 0x00477C80 and 0x00477CE0. */
DEFINE_TERRAIN_SETTER(EditorTerrainSetTree,
    TerrainFlagTree, ~TerrainMaskSurfaceKinds|TerrainFlagTree)
DEFINE_TERRAIN_SETTER(EditorTerrainSetDune,
    TerrainFlagDune,
    ~TerrainMaskSurfaceKinds|TerrainFlagFloodplain|TerrainFlagDune)
DEFINE_TERRAIN_SETTER(EditorTerrainSetMeadow,
    TerrainFlagMeadow, ~TerrainMaskSurfaceKinds|TerrainFlagMeadow)
DEFINE_TERRAIN_SETTER(EditorTerrainSetMarshland,
    TerrainFlagMarshland, ~TerrainMaskSurfaceKinds|TerrainFlagMarshland)
DEFINE_TERRAIN_SETTER(EditorTerrainSetRoad,
    TerrainFlagRoad, EditorMaskKeptUnderRoad)
DEFINE_TERRAIN_SETTER(EditorTerrainSetCanal,
    TerrainFlagCanal, EditorMaskKeptUnderRoad)

/* Complete C translation of Pharaoh.exe 0x00477C20. */
void EditorTerrainSetWater(
    EditorTerrainKindState *state, const uint8_t *blocked,
    int32_t x, int32_t y)
{
    const uint32_t offset = *state->gridOrigin +
        (uint32_t)y * EditorGridWidth + (uint32_t)x;
    *state->currentGridOffset = offset;
    if (blocked[offset] != 0) return;
    if ((state->terrain[offset] & TerrainFlagWater) != 0) {
        *state->sameKind = 1;
        return;
    }
    *state->changedKind = 1;
    state->terrain[offset] = (state->terrain[offset] & (~TerrainMaskSurfaceKinds|TerrainFlagWater|TerrainFlagCanal|TerrainFlagDeepWater)) | TerrainFlagWater;
}
