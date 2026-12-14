/* Company buttons of the military overseer page. */
#include "ui/MilitaryOverseerActions.h"

#include "ui/WindowIds.h"
#include "military/FormationRecord.h"

static FormationRecord *Company(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nthActiveFormation(c->userData, *c->buttonParameter);
    if (id == 0 || c->formations[id].requestEventId >= 0) return 0;
    return &c->formations[id];
}

/* Complete C translation of Pharaoh.exe 0x0040A2F0. */
void MilitaryOverseerGoToCompany(const MilitaryOverseerActionContext *c)
{
    const FormationRecord *const f = Company(c);
    if (f == 0) return;
    c->focusTile(c->userData, *c->mapGridStart + f->y * 228 + f->x);
    *c->currentWindow = WindowCity;
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A350. */
void MilitaryOverseerReturnCompanyToFort(const MilitaryOverseerActionContext *c)
{
    const FormationRecord *const f = Company(c);
    if (f == 0) return;
    c->legionCommand(c->userData, (int32_t)(f - c->formations),
        MilitaryOverseerReturnCommand);
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A390. A company on a ship
   serves the sea requests, one on land the land requests; without a request
   of its kind the service ends and a popup says why. */
void MilitaryOverseerToggleKingdomService(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nthActiveFormation(c->userData, *c->buttonParameter);
    uint8_t anyLand = 0, anySea = 0; /* 0x00521A60 always writes both */
    if (id == 0) return;
    c->requestsPresent(c->userData, &anyLand, &anySea);
    const uint8_t onShip = c->formationOnShip(c->userData, id) != 0;
    FormationRecord *const f = &c->formations[id];
    if (f->requestEventId >= 0) return;
    if (onShip ? anySea != 0 : anyLand != 0) {
        f->empireService = f->empireService == 0;
    } else {
        uint32_t popup = MilitaryOverseerPopupNoRequest;
        if (onShip ? anyLand != 0 : anySea != 0)
            popup = onShip ? MilitaryOverseerPopupRequestNeedsLand
                            : MilitaryOverseerPopupRequestNeedsShip;
        c->popupOpen(c->userData, popup, 1);
        f->empireService = 0;
    }
    c->calculateFigures(c->userData);
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A450. With more than one open
   request of a kind the kingdom advisor opens to choose; otherwise each of the
   five request rows whose request is the first of its kind is dispatched. The
   row number is kept in the button parameter cell, as in the original. The
   original leaves the request id uninitialised before the first row and keeps
   the previous row's id when a row writes none; the C starts from a value no
   request id can equal. */
void MilitaryOverseerDispatchKingdomRequests(const MilitaryOverseerActionContext *c)
{
    int32_t firstLand, firstSea, landCount, seaCount;
    int32_t request = INT32_MIN;
    if (*c->dispatchShown == 0) return;
    c->requestsScan(c->userData, &firstLand, &firstSea, &landCount, &seaCount);
    /* 0x0044D520 also tests these before a troop request. */
    if (c->player->militaryCounts[PlayerCountLegionsReadyOnLand] == 0) firstLand = -1;
    if (c->player->militaryCounts[PlayerCountLegionsReadyOnShip] == 0 &&
        c->player->militaryCounts[PlayerCountWarshipsReady] == 0)
        firstSea = -1;
    if ((landCount > 1 && firstLand >= 0) || (seaCount > 1 && firstSea >= 0)) {
        *c->buttonParameter = MilitaryOverseerKingdomAdvisor;
        c->showAdvisor(c->userData);
        c->popupOpen(c->userData, MilitaryOverseerPopupChooseRequest, 0);
        return;
    }
    for (*c->buttonParameter = 0; *c->buttonParameter < MilitaryOverseerRequestRows;
         ++*c->buttonParameter) {
        (void)c->requestStatus(c->userData, *c->buttonParameter, &request);
        if (request == firstLand || request == firstSea) {
            *c->selectedRequest = request;
            c->requestDispatch(c->userData, request);
        }
    }
    *c->redrawRequested = 1;
}

/* A warship of the navy rows, or 0 while it is busy (request id set). */
static int32_t SelectedWarship(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nthActiveShip(c->userData, *c->buttonParameter);
    if (id == 0 || c->walkers[id].requestEventId >= 0) return 0;
    return id;
}

/* Complete C translation of Pharaoh.exe 0x0040A560. */
void MilitaryOverseerGoToShip(const MilitaryOverseerActionContext *c)
{
    const int32_t id = SelectedWarship(c);
    if (id == 0) return;
    const WalkerRecord *const w = &c->walkers[id];
    c->focusTile(c->userData, *c->mapGridStart + w->y * 228 + w->x);
    *c->currentWindow = WindowCity;
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A5C0. */
void MilitaryOverseerReturnShipToDock(const MilitaryOverseerActionContext *c)
{
    const int32_t id = SelectedWarship(c);
    if (id == 0) return;
    c->shipReturn(c->userData, id);
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A600: a warship serves only the
   sea requests. */
void MilitaryOverseerToggleShipKingdomService(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nthActiveShip(c->userData, *c->buttonParameter);
    uint8_t anyLand = 0, anySea = 0; /* 0x00521A60 always writes both */
    if (id == 0) return;
    c->requestsPresent(c->userData, &anyLand, &anySea);
    WalkerRecord *const w = &c->walkers[id];
    if (w->requestEventId >= 0) return;
    if (anySea != 0) {
        w->kingdomService = w->kingdomService == 0;
    } else {
        c->popupOpen(c->userData, anyLand != 0 ? MilitaryOverseerPopupRequestNeedsLand
                                                  : MilitaryOverseerPopupNoRequest, 1);
        w->kingdomService = 0;
    }
    c->recountNaval(c->userData);
    *c->redrawRequested = 1;
}

/* Native 0x0040A550 is JMP 0x0040A450. */
void MilitaryOverseerDispatchKingdomRequestsThunk(const MilitaryOverseerActionContext *c)
{
    MilitaryOverseerDispatchKingdomRequests(c);
}
