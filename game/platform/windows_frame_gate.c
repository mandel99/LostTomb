#include "pharaoh/platform/windows_frame_gate.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>

#include "pharaoh/runtime/application_window_messages.h"

static int32_t restore_surface(void *user_data, void *surface)
{
    LPDIRECTDRAWSURFACE draw_surface = (LPDIRECTDRAWSURFACE)surface;
    (void)user_data;
    return (int32_t)draw_surface->lpVtbl->Restore(draw_surface);
}

static int32_t surface_is_lost(void *surface)
{
    LPDIRECTDRAWSURFACE draw_surface = (LPDIRECTDRAWSURFACE)surface;
    return (int32_t)draw_surface->lpVtbl->IsLost(draw_surface);
}

static int32_t restore_surfaces(void *user_data)
{
    const PharaohWindowsFrameGate *const context =
        (const PharaohWindowsFrameGate *)user_data;
    PharaohGraphicsFrameRestoreContext restore = context->restore;
    if (context->front_surface_cell != NULL)
        restore.front_surface = *context->front_surface_cell;
    if (context->back_surface_cell != NULL)
        restore.back_surface = *context->back_surface_cell;
    return pharaoh_graphics_frame_restore_surfaces(&restore);
}

static void pause_game(void *user_data)
{
    const PharaohWindowsFrameGate *const context =
        (const PharaohWindowsFrameGate *)user_data;
    pharaoh_application_window_pause_if_minimized(context->window,
        context->paused_state, context->report_user_data,
        context->report_paused);
}

static void dispatch_frame(void *user_data)
{
    const PharaohWindowsFrameGate *const context =
        (const PharaohWindowsFrameGate *)user_data;
    context->dispatch_frame(context->dispatch_user_data);
}

void pharaoh_windows_frame_gate_bind(PharaohWindowsFrameGate *context,
    PharaohFrameGateState *state, PharaohFrameGateHooks *hooks)
{
    context->restore_operations.user_data = NULL;
    context->restore_operations.restore_surface = restore_surface;
    context->restore.operations = &context->restore_operations;
    state->front_surface = context->front_surface_cell != NULL ?
        context->front_surface_cell : &context->restore.front_surface;
    state->back_surface = context->back_surface_cell != NULL ?
        context->back_surface_cell : &context->restore.back_surface;
    state->quit_requested = context->quit_requested_state;
    hooks->context = context;
    hooks->surface_is_lost = surface_is_lost;
    hooks->restore_surfaces = restore_surfaces;
    hooks->pause_game = pause_game;
    hooks->dispatch_frame = dispatch_frame;
}
