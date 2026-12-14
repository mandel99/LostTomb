#include "commerce/ExportKeep.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"
#include "ui/EconomyActions.h"
#include "building/BuildingStateIds.h"
#include "events/EventQueries.h"

static int WorkshopTypeUsesResourceModel(int32_t type)
{
    if (type >= 110 && type <= 114) return 1;
    switch (type) {
    case 32: case 47: case 51: case 53: case 74: case 177: case 178:
    case 187: case 188: case 189: case 194: case 203: case 204: case 205:
    case 226: case 231: case 232: case 233:
        return 1;
    default:
        return 0;
    }
}

int32_t BuildingCountWorkshopsUsingResource(
    const BuildingTypeRecord *buildings, int32_t highestId,
    uint32_t resource)
{
    static const int8_t resourceModels[33] = {
        21, -1, -1, -1, -1, -1, 22, 13, 8, 5, 7, 24, 9, 19, 1, 16,
        10, -1, 4, 15, 11, 12, 3, 6, -1, -1, 14, 17, 18, 23, 20, 25, 26
    };
    const int16_t model = resource - 2u < 33u ?
        resourceModels[resource - 2u] : -1;
    int32_t total = 0;

    for (int32_t id = 1; id <= highestId; ++id) {
        const BuildingTypeRecord *const building = &buildings[id];
        if (building->state != BuildingStateInUse || building->numWorkers == 0 ||
            !WorkshopTypeUsesResourceModel(building->buildingType)) {
            continue;
        }
        if (building->subtype == model ||
            building->secondaryResourceModel == model) {
            ++total;
        }
    }
    return total;
}

int32_t CityResourceCapAmount(uint32_t resource, int32_t value)
{
    int32_t limit;
    if (value < 0) return 0;
    switch (resource) {
    case Weapons: case Chariots:
        limit = 10000;
        break;
    case Bricks: case PlainStone: case Limestone: case Granite: case Sandstone:
        limit = 30000;
        break;
    default:
        limit = 15000;
        break;
    }
    return value > limit ? limit : value;
}

ScenarioEvent *ScenarioRequestNextActive(
    ScenarioEvent *events, int32_t count,
    const ScenarioEvent *previous)
{
    int32_t index = previous != NULL ? previous->id + 1 : 0;
    for (; index < count; ++index) {
        ScenarioEvent *event = &events[index];
        if (event->type == EventRequest && event->isActive != 0u) {
            event->id = (int16_t)index;
            return event;
        }
    }
    return NULL;
}

uint8_t EventRecordIsEnabled0044d4c0(const uint8_t *record)
{
    const ScenarioEvent *const event = (const ScenarioEvent *)(const void *)record;
    const int16_t state = event->state;
    return event->type == EventRequest && event->isActive != 0 &&
        (state == 0 || state == 1);
}

/* Literal planned-kind/resource costs from complete LateMenuActions C. */
static uint32_t PlannedCost(int32_t kind, int32_t resource)
{
    switch (kind) {
    case 1:case 13:return resource==PlainStone?4800u:resource==Limestone?19200u:0u;
    case 2:case 14:return resource==PlainStone?21600u:resource==Limestone?43200u:0u;
    case 3:return resource==Bricks?4800u:resource==Limestone?19200u:0u;
    case 4:return resource==Bricks?21600u:resource==Limestone?43200u:0u;
    case 5:return resource==Bricks?67200u:resource==Limestone?76800u:0u;
    case 6:return resource==Bricks?144000u:resource==Limestone?120000u:0u;
    case 7:return resource==Bricks?264000u:resource==Limestone?160000u:0u;
    case 8:return resource==PlainStone?4800u:0u;
    case 9:return resource==PlainStone?21600u:0u;
    case 10:return resource==PlainStone?67200u:0u;
    case 11:return resource==PlainStone?144000u:0u;
    case 12:return resource==PlainStone?264000u:0u;
    case 15:return resource==PlainStone?67200u:resource==Limestone?76800u:0u;
    case 16:return resource==PlainStone?144000u:resource==Limestone?120000u:0u;
    case 17:return resource==PlainStone?264000u:resource==Limestone?160000u:0u;
    case 18:return resource==Bricks?10800u:0u;
    case 19:return resource==Bricks?24000u:0u;
    case 20:return resource==Bricks?42000u:0u;
    case 22:return resource==Granite?10000u:0u;
    case 23:return resource==Granite?20000u:0u;
    case 24:return resource==Sandstone?38000u:0u;
    case 25:case 26:case 27:return resource==Sandstone?49600u:0u;
    default:return 0;
    }
}

/* Complete typed reuse, native004F57B0. Reload current player per slot. */
int32_t MonumentResourcesNeeded(MonumentResourceDemand *c,
    int32_t resource)
{
    uint32_t total=0;
    for (uint32_t slot=0;slot<3;++slot) {
        const int32_t player=*c->currentPlayer;
        const int32_t id=c->players[player].monumentBuildingIds[slot];
        BuildingTypeRecord *b=&c->complex->buildings[id];
        if (id && b->state==BuildingStateInUse) {
            if (b->buildingType==Mausoleum) {
                int32_t out[12];
                (void)MausoleumProgress(c->complex,id,out);
                if (resource==Sandstone) total+=(uint32_t)out[7];
            } else if (b->buildingType==SunTemple) {
                int32_t out[14];
                (void)SunTempleProgress(c->complex,id,out);
                if (resource==Sandstone) total+=(uint32_t)out[11];
            } else if (b->buildingType==Pyramid) {
                PyramidProgressReport out;
                uint32_t first,second;
                PyramidBuildProgressReport(c->pyramid,id,&out);
                first=(uint32_t)out.mainRemaining;
                second=(uint32_t)out.casingRemaining;
                switch (*c->pyramid->style) {
                case 1:case 4:
                    if (resource==Limestone) {if ((int32_t)second>0) total+=second*400u;}
                    else if (resource==PlainStone && (int32_t)first>0) total+=first*400u;
                    break;
                case 2:
                    if (resource==Limestone) {if ((int32_t)second>0) total+=second*400u;}
                    else if (resource==Bricks && (int32_t)first>0) total+=first*400u;
                    break;
                case 3:
                    if (resource==PlainStone && ((int32_t)first>0 || (int32_t)second>0))
                        total+=(first+second)*400u;
                    break;
                case 5:
                    if (resource==Bricks && ((int32_t)first>0 || (int32_t)second>0))
                        total+=(first+second)*400u;
                    break;
                }
            }
        } else total+=PlannedCost(c->plannedKinds[slot],resource);
    }
    return (int32_t)total;
}

/* Complete Unit00618 C reuse, native00443330. Request and stock costs wrap
 * at32 bits before the native signed cap; resource0 is not written. */
void EmpireUpdateExportKeep(ExportKeepContext *c)
{
    uint32_t costs[36]={0};
    ScenarioEvent *event=ScenarioRequestNextActive(
        c->events,*c->eventCount,NULL);
    while (event) {
        if (EventRecordIsEnabled0044d4c0((const uint8_t *)event)) {
            const int32_t kind=event->item.value;
            if (kind>0 && kind<36)
                costs[kind]+=(uint32_t)(int32_t)event->amount.value*100u;
        }
        event=ScenarioRequestNextActive(c->events,*c->eventCount,event);
    }
    for (uint32_t resource=1;resource<36;++resource) {
        uint32_t base=1000,j;
        costs[resource]+=(c->produced[resource]-c->consumed[resource])*100u;
        for (j=0;j<6;++j) {
            const uint32_t category=c->categories[j];
            if ((category==1 && resource<=8) || category==resource) {
                const int32_t population=c->initialize->players[
                    *c->initialize->currentPlayer].population;
                const uint32_t band=population<1000?0:population<2500?1:population<5000?2:3;
                base=c->populationLimits[band][j];
                break;
            }
        }
        if (j==6) {
            switch (resource) {
            case Straw:case Clay:case Barley:case Flax:case Gems:case Wood:case Reeds:case Copper:case Henna:
                base=((uint32_t)BuildingCountWorkshopsUsingResource(
                    c->monuments->complex->buildings,*c->highestBuilding,resource)+1u)*200u;
                break;
            case Bricks:case PlainStone:case Limestone:case Granite:case Sandstone:
                base=(uint32_t)MonumentResourcesNeeded(c->monuments,(int32_t)resource)+500u;
                break;
            }
        }
        c->exportKeep[resource]=CityResourceCapAmount(resource,
            (int32_t)(base+costs[resource]));
    }
}

static void ExportKeep(void *userData)
{
    EmpireUpdateExportKeep(userData);
}

void SavedGameBindExportKeep(
    SavedGameInitializeOperations *ops, ExportKeepContext *c)
{
    c->initialize->operations=ops;
    c->monuments->players=c->initialize->players;
    c->monuments->currentPlayer=c->initialize->currentPlayer;
    c->monuments->pyramid->buildings=c->monuments->complex->buildings;
    c->monuments->pyramid->walkers=c->monuments->complex->walkers;
    ops->step[InitExportKeep]=(SavedGameStepBinding){c,ExportKeep};
}
