#include "map/TerrainFlags.h"
#include "editor/Validation.h"

/* Tiles no entry, exit or flotsam point may stand on, and the bits checked
   against what the point allows. */
#define ValidationForbidden (TerrainMaskAnyRock|(uint32_t)(TerrainFlagGarden| \
    TerrainFlagRubble|TerrainFlagWall|TerrainFlagGatehouse|TerrainFlagOutsideMap| \
    TerrainFlagMonumentSite))
#define ValidationChecked (TerrainMaskObstacle|(uint32_t)(TerrainFlagRoad|TerrainFlagFloodplain))

enum {
    MapRowStride = 228,
    WindowEditorValid = 16
};

static uint32_t TerrainAt(const EditorValidationMap *map,
    int32_t x, int32_t y)
{
    return map->terrain[(uint32_t)(*map->gridBase + x + y * MapRowStride)];
}

bool EditorTerrainAllowed(uint32_t terrain)
{
    if ((terrain & ValidationForbidden) != 0u) return false;
    const uint32_t masked = terrain & ValidationChecked;
    if (masked == 0u) return true;
    if ((masked & TerrainFlagWater) != 0u) return false;
    return ((~(masked >> 18)) & 1u) != 0u;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004EC410. */
uint32_t EditorTerrainKindResult(
    const EditorTerrainKindContext *context,
    uint32_t terrain, int8_t mode)
{
    const uint32_t scene = *context->scene;
    const uint32_t index = mode != 0 ? scene :
        (uint32_t)((int32_t)*context->alternateIndex + (int32_t)(scene * 2u));
    const uint32_t allowed = mode != 0 ?
        context->modeAllowed[index * 12u] :
        context->defaultAllowed[index * 12u];
    uint32_t masked;
    if ((terrain & ValidationForbidden) != 0u) return terrain & 0xffffff00u;
    masked = terrain & ValidationChecked;
    if (allowed != 0u || masked != 0u) {
        if (*context->ruleMode == 1u)
            return (masked & 0xffffff00u) | ((masked & allowed) != 0u);
        if ((masked & 4u) != 0u && (allowed & 4u) == 0u)
            return masked & 0xffffff00u;
        if ((masked & TerrainFlagMarshland) != 0u && (allowed & TerrainFlagMarshland) == 0u)
            return masked & 0xffffff00u;
    }
    return (masked & 0xffffff00u) | 1u;
}

bool EditorValidateTerrainKinds(
    const EditorValidationMap *map)
{
    for (int32_t i = 0; i < 4; ++i) {
        const int16_t x = map->kindPoints[i];
        const int16_t y = map->kindPoints[i + 4];
        if (x >= 0 && y >= 0 && (uint8_t)EditorTerrainKindResult(
                map->kinds, TerrainAt(map, x, y), 0) == 0u) return false;
    }
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t x = map->kindPoints32[i];
        const int32_t y = map->kindPoints32[i + 4];
        if (x >= 0 && y >= 0 && (uint8_t)EditorTerrainKindResult(
                map->kinds, TerrainAt(map, x, y), 1) == 0u) return false;
    }
    return true;
}

/* Lists keep count x values, then count y values (stride words apart). */
static bool RoadsPresent(const EditorValidationMap *map,
    const int16_t *xValues, int32_t count, int32_t stride)
{
    for (int32_t i = 0; i < count; ++i) {
        const int16_t x = xValues[i];
        const int16_t y = xValues[i + stride];
        if (x >= 0 && y >= 0 &&
            (TerrainAt(map, x, y) & TerrainFlagWater) == 0u) return false;
    }
    return true;
}

bool EditorValidateRoadPoints(
    const EditorValidationMap *map)
{
    return RoadsPresent(map, map->roadPoints, 8, 8);
}

bool EditorValidateAllowedPair(
    const EditorValidationMap *map)
{
    for (int32_t i = 0; i < 2; ++i) {
        const int16_t x = map->allowedPair[i * 2];
        const int16_t y = map->allowedPair[i * 2 + 1];
        if ((x > 0 || y > 0) &&
            !EditorTerrainAllowed(TerrainAt(map, x, y)))
            return false;
    }
    return true;
}

bool EditorValidateRoadPair(
    const EditorValidationMap *map)
{
    for (int32_t i = 0; i < 2; ++i) {
        const int16_t x = map->roadPair[i * 2];
        const int16_t y = map->roadPair[i * 2 + 1];
        if ((x > 0 || y > 0) &&
            (TerrainAt(map, x, y) & TerrainFlagWater) == 0u) return false;
    }
    return true;
}

bool EditorValidateAllowedPoints(
    const EditorValidationMap *map)
{
    for (int32_t i = 0; i < 8; ++i) {
        const int16_t x = map->points[i];
        const int16_t y = map->points[i + 16];
        if (x >= 0 && y >= 0 &&
            !EditorTerrainAllowed(TerrainAt(map, x, y)))
            return false;
    }
    return true;
}

bool EditorValidateSecondRoadPoints(
    const EditorValidationMap *map)
{
    return RoadsPresent(map, map->points + 8, 8, 16);
}

static void Reject(const EditorValidationMap *map,
    int32_t title, int32_t body)
{
    const EditorValidationOperations *o = map->operations;
    o->selectText(o->userData, 5, title);
    o->selectTextSecondary(o->userData, 5, body);
    (void)o->messageBox(o->userData, *map->currentText,
        *map->secondaryText, 0);
}

/* Shows the first failed rule's message, or accepts the map and opens the
   file selector for saving it as a map. */
void EditorValidateAndCommit(const EditorValidationMap *map)
{
    const EditorValidationOperations *o = map->operations;
    if (!EditorValidateTerrainKinds(map)) {
        Reject(map, 0x6c, 0x6d); return;
    }
    if (!EditorValidateRoadPoints(map)) {
        Reject(map, 0x7f, 0x80); return;
    }
    if (!EditorValidateAllowedPair(map)) {
        Reject(map, 0x81, 0x82); return;
    }
    if (!EditorValidateRoadPair(map)) {
        Reject(map, 0x83, 0x84); return;
    }
    if (!EditorValidateAllowedPoints(map)) {
        Reject(map, 0x85, 0x86); return;
    }
    if (!EditorValidateSecondRoadPoints(map)) {
        Reject(map, 0x87, 0x88); return;
    }
    if (!o->foodKindsValid(o->userData)) {
        Reject(map, 0x79, 0x7a); return;
    }
    o->initializeFileSelector(o->userData, 1);
    *map->inputPending = 0;
    *map->currentWindow = WindowEditorValid;
    *map->dialogMode = 0;
    *map->finalState = 0;
    *map->redraw = 1;
}
