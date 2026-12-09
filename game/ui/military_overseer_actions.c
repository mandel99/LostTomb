/* Company buttons of the military overseer page. */
#include "pharaoh/ui/military_overseer_actions.h"

#include "pharaoh/ui/window_ids.h"

static PharaohNativeLegionRecord *company(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nth_active_formation(c->user_data, *c->button_parameter);
    if (id == 0 || c->formations[id].deployment_status >= 0) return 0;
    return &c->formations[id];
}

/* Complete C translation of Pharaoh.exe 0x0040A2F0. */
void MilitaryOverseerGoToCompany(const MilitaryOverseerActionContext *c)
{
    const PharaohNativeLegionRecord *const f = company(c);
    if (f == 0) return;
    c->focus_tile(c->user_data, *c->map_grid_start + f->y * 228 + f->x);
    *c->current_window = WindowCity;
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A350. */
void MilitaryOverseerReturnCompanyToFort(const MilitaryOverseerActionContext *c)
{
    const PharaohNativeLegionRecord *const f = company(c);
    if (f == 0) return;
    c->legion_command(c->user_data, (int32_t)(f - c->formations),
        MILITARY_OVERSEER_RETURN_COMMAND);
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A390. A company on a ship
   serves the sea requests, one on land the land requests; without a request
   of its kind the service ends and a popup says why. */
void MilitaryOverseerToggleKingdomService(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nth_active_formation(c->user_data, *c->button_parameter);
    uint8_t any_land = 0, any_sea = 0; /* 0x00521A60 always writes both */
    if (id == 0) return;
    c->requests_present(c->user_data, &any_land, &any_sea);
    const uint8_t on_ship = c->formation_on_ship(c->user_data, id) != 0;
    PharaohNativeLegionRecord *const f = &c->formations[id];
    if (f->deployment_status >= 0) return;
    if (on_ship ? any_sea != 0 : any_land != 0) {
        f->empire_service = f->empire_service == 0;
    } else {
        uint32_t popup = MILITARY_OVERSEER_POPUP_NO_REQUEST;
        if (on_ship ? any_land != 0 : any_sea != 0)
            popup = on_ship ? MILITARY_OVERSEER_POPUP_REQUEST_NEEDS_LAND
                            : MILITARY_OVERSEER_POPUP_REQUEST_NEEDS_SHIP;
        c->popup_open(c->user_data, popup, 1);
        f->empire_service = 0;
    }
    c->calculate_figures(c->user_data);
    *c->redraw_requested = 1;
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
    int32_t first_land, first_sea, land_count, sea_count;
    int32_t request = INT32_MIN;
    if (*c->dispatch_shown == 0) return;
    c->requests_scan(c->user_data, &first_land, &first_sea, &land_count, &sea_count);
    if (c->player[MILITARY_OVERSEER_PLAYER_LAND_READY] == 0) first_land = -1;
    if (c->player[MILITARY_OVERSEER_PLAYER_SEA_READY] == 0 &&
        c->player[MILITARY_OVERSEER_PLAYER_SEA_READY_ALT] == 0)
        first_sea = -1;
    if ((land_count > 1 && first_land >= 0) || (sea_count > 1 && first_sea >= 0)) {
        *c->button_parameter = MILITARY_OVERSEER_KINGDOM_ADVISOR;
        c->show_advisor(c->user_data);
        c->popup_open(c->user_data, MILITARY_OVERSEER_POPUP_CHOOSE_REQUEST, 0);
        return;
    }
    for (*c->button_parameter = 0; *c->button_parameter < MILITARY_OVERSEER_REQUEST_ROWS;
         ++*c->button_parameter) {
        (void)c->request_status(c->user_data, *c->button_parameter, &request);
        if (request == first_land || request == first_sea) {
            *c->selected_request = request;
            c->request_dispatch(c->user_data, request);
        }
    }
    *c->redraw_requested = 1;
}

/* A warship of the navy rows, or 0 while it is busy (request id set). */
static int32_t warship(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nth_active_ship(c->user_data, *c->button_parameter);
    if (id == 0 || c->walkers[id].request_event_id >= 0) return 0;
    return id;
}

/* Complete C translation of Pharaoh.exe 0x0040A560. */
void MilitaryOverseerGoToShip(const MilitaryOverseerActionContext *c)
{
    const int32_t id = warship(c);
    if (id == 0) return;
    const PharaohWalkerQueryRecord *const w = &c->walkers[id];
    c->focus_tile(c->user_data, *c->map_grid_start + w->y * 228 + w->x);
    *c->current_window = WindowCity;
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A5C0. */
void MilitaryOverseerReturnShipToDock(const MilitaryOverseerActionContext *c)
{
    const int32_t id = warship(c);
    if (id == 0) return;
    c->ship_return(c->user_data, id);
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A600: a warship serves only the
   sea requests. */
void MilitaryOverseerToggleShipKingdomService(const MilitaryOverseerActionContext *c)
{
    const int32_t id = c->nth_active_ship(c->user_data, *c->button_parameter);
    uint8_t any_land = 0, any_sea = 0; /* 0x00521A60 always writes both */
    if (id == 0) return;
    c->requests_present(c->user_data, &any_land, &any_sea);
    PharaohWalkerQueryRecord *const w = &c->walkers[id];
    if (w->request_event_id >= 0) return;
    if (any_sea != 0) {
        w->kingdom_service = w->kingdom_service == 0;
    } else {
        c->popup_open(c->user_data, any_land != 0 ? MILITARY_OVERSEER_POPUP_REQUEST_NEEDS_LAND
                                                  : MILITARY_OVERSEER_POPUP_NO_REQUEST, 1);
        w->kingdom_service = 0;
    }
    c->recount_naval(c->user_data);
    *c->redraw_requested = 1;
}

/* Native 0x0040A550 is JMP 0x0040A450. */
void MilitaryOverseerDispatchKingdomRequestsThunk(const MilitaryOverseerActionContext *c)
{
    MilitaryOverseerDispatchKingdomRequests(c);
}
