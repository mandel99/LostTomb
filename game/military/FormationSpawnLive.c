#include "military/FormationSpawnLive.h"
#include "military/ArmyUpdate.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include <string.h>
#include "walker/WalkerMotionIds.h"
_Static_assert(sizeof(FormationCountRecord) == 0x90 &&
    offsetof(ArmyFormation, x) == 0x2e && offsetof(ArmyFormation, y) == 0x30,
    "formation stride");
void FormationSpawnMembers(const FormationSpawnContext *c, int32_t count,
    int32_t formationId, int32_t fallbackX, int32_t fallbackY)
{
    const FormationCountRecord *f = &c->formations[formationId];
    int16_t buildingId = f->fields.buildingId;
    if (count > 0) {
        const BuildingTypeRecord *b = &c->buildings[buildingId];
        do {
            const ScenarioPlayerRuntime *p =
                (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
            const ArmyFormation *formation = (const ArmyFormation *)(const void *)f;
            int32_t x = p->kingdomEntryX, y = p->kingdomEntryY;
            if (!LegionCitizenRouteNoFerry(c->route, x, y,
                    formation->x, formation->y)) {
                p = (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
                x = p->kingdomExitX; y = p->kingdomExitY;
                if (!LegionCitizenRouteNoFerry(c->route, x, y,
                        formation->x, formation->y)) {
                    x = fallbackX; y = fallbackY;
                }
            }
            int32_t id = WalkerCreate(c->create, b->player, f->fields.type, x, y, WalkerDirectionTop);
            --count;
            c->walkers[id].formationIndex = (int16_t)formationId;
            c->walkers[id].formationAtRest = 1;
            c->walkers[id].actionState = 0x10;
        } while (count != 0);
    }
    FormationCalculateFigures(c->counts);
}
