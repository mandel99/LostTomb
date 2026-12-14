#include "scenario/SceneAssets.h"
#include "building/BuildingTypeIds.h"

#include <string.h>

static void Load(const SceneMonumentAssets *c,
    const char *name, int32_t slot)
{
    (void)SpriteLibraryLoadFile(c->libraries, name, slot);
}

static void SharedLibraries(const SceneMonumentAssets *c)
{
    Load(c, "CaesareumDummy", 0x12);
    Load(c, "LtHouseDummy", 0x13);
    Load(c, "LibMainDummy", 0x14);
    Load(c, "LibMainDummy", 0x15);
    Load(c, "LibMainDummy", 0x16);
    Load(c, "LibExtraDummy", 0x17);
    Load(c, "MausCarryoverDummy", 0x18);
}

/* Reused MenuDragMonumentUnlink/Unit01976 C; native004E5950/004E59A0.
 * 0x004E59A0 calls it out of line once per slot, as the native does. */
__declspec(noinline) void SceneLoadObeliskLibrary(const SceneMonumentAssets *c,
    int32_t slot)
{
    const int32_t kind = ScenarioMonumentSlotObeliskType(
        monumentDefinitions, c->goalDefinitionIds, slot);
    if (kind == SmallObelisk) Load(c, "Obelisk3x3a", slot + 5);
    else if (kind == LargeObelisk) Load(c, "Obelisk5x5a", slot + 5);
}

void SceneLoadObeliskLibraries(const SceneMonumentAssets *c)
{
    for (int32_t slot = 0; slot < 3; ++slot)
        SceneLoadObeliskLibrary(c, slot);
}

void SceneLoadMonumentLibraries(const SceneMonumentAssets *c)
{
    const uint8_t phase = *c->animationSet;
    if (phase <= 1) {
        *c->animationSet = 1;
        const int32_t style = ScenarioGetPyramidStyle(
            monumentDefinitions, c->goalDefinitionIds);
        *c->pyramidStyle = style;
        const char *name;
        switch (style) {
        case 1: name = "BENT_PYRAMID"; break;
        case 2: name = "MUDBRICK_PYRAMID"; break;
        case 3: name = "STEPPED_PYRAMID"; break;
        case 5: name = "MASTABA"; break;
        default: name = "PYRAMID"; break;
        }
        Load(c, name, 0x11);
        SharedLibraries(c);
        Load(c, "TombThutDummy", 0x19);
        Load(c, "TombTutDummy", 0x1b);
        Load(c, "TombSetiDummy", 0x1c);
        Load(c, "TombRamDummy", 0x1d);
        Load(c, "AbuSimbelDummy", 0x1a);
        return;
    }
    if (phase == 2) {
        Load(c, "PyramidDummy", 0x11);
        SharedLibraries(c);
        Load(c, "AbuSimbelDummy", 0x1a);
        const int32_t mission = *c->missionId;
        Load(c, mission >= 39 && mission <= 41 ?
            "TombThutFin" : "TombThut", 0x19);
        Load(c, *c->missionId == 40 || *c->missionId == 41 ?
            "TombTutFin" : "TombTut", 0x1b);
        Load(c, *c->missionId == 41 ? "TombSetiFin" : "TombSeti", 0x1c);
        Load(c, "TombRam", 0x1d);
        return;
    }
    if (phase == 4) {
        Load(c, "AbuSimbel", 0x1a);
        Load(c, "PyramidDummy", 0x11);
        SharedLibraries(c);
        Load(c, "TombThutDummy", 0x19);
        Load(c, "TombSetiDummy", 0x1c);
        Load(c, "TombTutDummy", 0x1b);
        Load(c, "TombRamDummy", 0x1d);
        return;
    }
    Load(c, "PyramidDummy", 0x11);
    Load(c, "TombThutDummy", 0x19);
    Load(c, "TombTutDummy", 0x1b);
    Load(c, "TombSetiDummy", 0x1c);
    Load(c, "TombRamDummy", 0x1d);
    Load(c, "Caesareum1", 0x12);
    Load(c, "LtHouse1", 0x13);
    Load(c, "LibMaina1", 0x14);
    Load(c, "LibMainb1", 0x15);
    Load(c, "LibMainc1", 0x16);
    Load(c, "LibExtra", 0x17);
    Load(c, "MausCarryover", 0x18);
    Load(c, "AbuSimbelDummy", 0x1a);
}

void SceneLoadExtraLibrary(const SceneMonumentAssets *c)
{
    const int32_t kind = strcmp(c->scenarioName, "The Glory of Ptolemy") == 0 ?
        4 : ScenarioGetExtraScriptMonument(
            monumentDefinitions, c->goalDefinitionIds);
    *c->extraScriptMonument = kind;
    if (kind == 2) { Load(c, "OBELISK_EXTRA", 9); return; }
    if (kind == 3) { Load(c, "SUN_TEMPLE_EXTRA", 9); return; }
    if (kind != 4) { Load(c, "SPHINX_EXTRA", 9); return; }
    const int32_t size = ScenarioGetMausoleumSize(
        monumentDefinitions, c->goalDefinitionIds);
    *c->mausoleumSize = size;
    Load(c, size == 1 ? "MAUSOLEUM1_EXTRA" :
        size == 2 ? "MAUSOLEUM2_EXTRA" : "MAUSOLEUM0_EXTRA", 9);
}

void SceneInitializeEnemyProperties(const SceneEnemyAssets *c)
{
    static const char *const names[12] = {
        "HYKSOS", "SEAPEOPLE", "HITTITE", "MITANI", "KUSHITE", "LIBIAN",
        "NUBIAN", "CANAANITE", "ASSYRIAN", "ROMAN", "PHOENICIAN", "PERSIAN"
    };
    static const uint32_t targets[5] = {44, 43, 45, 93, 92};
    int32_t selected = *c->enemyType;
    if (selected >= 12) {
        selected = 11;
        *c->enemyType = 11;
    }
    (void)SpriteLibraryLoadFile(c->libraries, names[selected], 2);
    /* Native retains selected across the load, then copies one DWORD into
     * each of five rows per iteration, in this exact interleaved order. */
    for (uint32_t field = 0; field < 14; ++field)
        for (uint32_t column = 0; column < 5; ++column)
            memcpy((uint8_t *)&(*c->figureModels)[targets[column]] + field * 4,
                (const uint8_t *)&(*c->enemyModels)[selected][column] + field * 4, 4);
}
