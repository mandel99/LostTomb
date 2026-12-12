#include "pharaoh/platform/windows_display_mode.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "pharaoh/assets/sprite_pixel_loading.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_clock.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/runtime/graphics_screen_resize.h"
#include "pharaoh/runtime/graphics_startup.h"
#include "pharaoh/ui/display_confirmation.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/rich_text.h"
#include "pharaoh/ui/sidebar_layout.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/runtime/video_player.h"

enum {
    /* 0x00414BD0 keeps one screen of 16-bit pixels, at least this much. */
    ScreenBufferMinimumBytes = 1200000,
    ScreenBufferBytesPerPixel = 2,
    /* 0x004D75D0 reverts after this many milliseconds without an answer. */
    ConfirmationTimeoutMs = 10000,
    /* The confirmation panel's offset from the 640x480 UI origin. */
    ConfirmationPanelX = 80,
    ConfirmationPanelY = 64
};

/* The host cells of the display owner. The native keeps the confirmation's
   previous window, opening tick and button focus in globals of their own. */
static struct {
    PharaohWindowsStartupHost *host;
    uint8_t *current_window;                 /* 0x00E38DDA */
    PharaohCityViewContext *city_view;
    uint8_t **external_pixels;               /* 0x01265170 */
    uint8_t *no_external_pixels;
    /* 0x00414BD0 seeds the sidebar edges; the city UI and the simulation
       recompute their own copies from the render width every frame. */
    PharaohSidebarClipPositions sidebar_positions;
    PharaohGraphicsScreenMemoryOperations memory;
    PharaohGraphicsScreenResizeContext resize;
    /* The key context used while no mission key table is bound. */
    PharaohWindowKeyOperations operations;
    PharaohWindowKeyContext context;
    uint8_t key_pressed, cheats_disabled;
    int32_t control_held;
    uint32_t opened_tick;                    /* 0x006057E8 */
    uint32_t previous_window;                /* 0x0070570C */
    int32_t focused_button;                  /* 0x007056C8 */
    int32_t drawn_focus;
    PharaohRichTextState word_metrics;
} display = { .cheats_disabled = 1, .drawn_focus = -1 };

static uint8_t *window_cell(PharaohWindowsStartupHost *h)
{
    return display.current_window != NULL ? display.current_window :
        &h->current_window_id;
}

static uint32_t clock_ms(void *user_data)
{
    (void)user_data;
    return pharaoh_windows_time_ms();
}

static int32_t post_message(void *user_data, uintptr_t window,
    uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)user_data;
    return PostMessageA((HWND)window, message, wparam, lparam) != 0;
}

/* 0x00E38E68 is both the selected display mode and the settings value; the
   confirmed mode 0x00E38EE4 is the settings' start mode. */
static PharaohDisplayConfirmationState confirmation_load(PharaohWindowsStartupHost *h)
{
    return (PharaohDisplayConfirmationState){
        .current_display_mode = h->settings.display_mode,
        .confirmed_display_mode = h->settings.display_mode_start,
        .opened_tick = display.opened_tick,
        .current_window = *window_cell(h),
        .previous_window = display.previous_window,
        .redraw_requested = h->graphics.redraw_requested,
        .main_window = (uintptr_t)h->graphics.main_window};
}

static void confirmation_store(PharaohWindowsStartupHost *h,
    const PharaohDisplayConfirmationState *s)
{
    h->settings.display_mode_start = s->confirmed_display_mode;
    display.opened_tick = s->opened_tick;
    *window_cell(h) = s->current_window;
    h->current_window_id = s->current_window;
    display.previous_window = s->previous_window;
    h->graphics.redraw_requested = s->redraw_requested;
}

static void release_graphics(void *data, int32_t full) /* 0x004D01E0 */
{
    PharaohWindowsStartupHost *const h = data;
    pharaoh_graphics_session_release(&h->graphics, &h->graphics_operations, full);
}

static int32_t begin_graphics_result(void *data) /* 0x004D0220 */
{
    PharaohWindowsStartupHost *const h = data;
    const int32_t result = pharaoh_graphics_session_begin(&h->graphics, &h->graphics_operations);
    /* A failed session restores the previous mode into the same cell. */
    h->settings.display_mode = h->graphics.display_mode_selection;
    return result;
}

static void begin_graphics(void *data) /* 0x004D0220 */
{
    (void)begin_graphics_result(data);
}

static void configure_display(void *data, int32_t mode) /* 0x004CFDC0 */
{
    PharaohWindowsStartupHost *const h = data;
    pharaoh_graphics_display_configure(&h->graphics, &h->graphics_operations, mode);
    h->settings.display_mode = h->graphics.display_mode_selection;
}

static uint32_t screen_buffer_bytes(const PharaohWindowsStartupHost *h)
{
    const uint32_t bytes = (uint32_t)h->graphics.render_height *
        (uint32_t)h->graphics.render_width * ScreenBufferBytesPerPixel;
    return (int32_t)bytes > ScreenBufferMinimumBytes ? bytes :
        (uint32_t)ScreenBufferMinimumBytes;
}

static void resize_screen(void *data) /* 0x00414BD0 */
{
    PharaohWindowsStartupHost *const h = data;
    const int32_t *const collapsed = pharaoh_windows_city_ui_collapsed_cell(h);
    display.memory = (PharaohGraphicsScreenMemoryOperations){h,
        h->sprite_memory_operations.allocate, h->sprite_memory_operations.release};
    display.resize = (PharaohGraphicsScreenResizeContext){
        .render_width = &h->graphics.render_width,
        .render_height = &h->graphics.render_height,
        .sidebar_positions = &display.sidebar_positions,
        .sprite_pixel_context = &h->sprite_pixels,
        .sprite_pixels = display.external_pixels != NULL ?
            display.external_pixels : &display.no_external_pixels,
        .software_framebuffer = &h->asset_state.screen_pixel_buffer,
        .city_view = display.city_view,
        .memory_operations = &display.memory,
        .viewport_without_sidebar = collapsed != NULL ? *collapsed : 0};
    if (display.city_view != NULL) {
        pharaoh_graphics_screen_resize(&display.resize);
    } else {
        /* Without a mission the city-view cells have no host owner (a new
           scene reads the render width when it is created); the other
           steps of 0x00414BD0. */
        pharaoh_sidebar_init_positions((uint32_t)h->graphics.render_width,
            &display.sidebar_positions);
        pharaoh_sprite_release_pixels(&h->sprite_pixels, display.resize.sprite_pixels, 1);
        if (h->asset_state.screen_pixel_buffer != NULL)
            display.memory.release(h, h->asset_state.screen_pixel_buffer);
        h->asset_state.screen_pixel_buffer = display.memory.allocate(h,
            screen_buffer_bytes(h));
    }
    /* The host keeps the image draws' copy of the same screen buffer in its
       own allocation; it takes the new screen size as well. */
    {
        void *const buffer = display.memory.allocate(h, screen_buffer_bytes(h));
        if (buffer != NULL) {
            display.memory.release(h, h->sprite_pixels.shared_pixel_buffer);
            h->sprite_pixels.shared_pixel_buffer = buffer;
        }
    }
    h->graphics_operations.screen_resize = &display.resize;
}

static void clear_warnings(void *data) /* 0x004E2AB0 */
{
    pharaoh_windows_city_ui_clear_warnings(data);
}

static void open_display_confirmation(void *data) /* 0x00402DA0 */
{
    PharaohWindowsStartupHost *const h = data;
    PharaohDisplayConfirmationState s = confirmation_load(h);
    pharaoh_display_confirmation_open(&s, clock_ms, NULL);
    confirmation_store(h, &s);
}

static void confirmation_ok(void *data) /* 0x00402E10 */
{
    PharaohWindowsStartupHost *const h = data;
    PharaohDisplayConfirmationState s = confirmation_load(h);
    pharaoh_display_check_button_ok(&s);
    confirmation_store(h, &s);
}

static void confirmation_timeout(PharaohWindowsStartupHost *h) /* 0x00402DE0 */
{
    PharaohDisplayConfirmationState s = confirmation_load(h);
    pharaoh_display_confirmation_timeout(&s, post_message, NULL);
    confirmation_store(h, &s);
}

static void no_action(void *data) /* 0x0051F780 */
{
    (void)data;
}

/* Native table 0x005C68A8: one press button at the panel origin. */
static PharaohGenericButton confirmation_button[1] = {
    {{160, 112, 320, 144}, confirmation_ok, no_action, 0, 0, 0,
        PHARAOH_GENERIC_BUTTON_TRIGGER_PRESS, 0, 0}};

void pharaoh_windows_display_mode_bind(PharaohWindowsStartupHost *host,
    uint8_t *current_window)
{
    display.host = host;
    display.current_window = current_window;
}

void pharaoh_windows_display_mode_bind_mission(PharaohCityViewContext *city_view,
    uint8_t **external_pixels)
{
    display.city_view = city_view;
    display.external_pixels = external_pixels;
}

void pharaoh_windows_display_mode_release_mission(uint8_t **external_pixels)
{
    if (display.external_pixels != external_pixels) return;
    display.city_view = NULL;
    display.external_pixels = NULL;
}

static void video_release(void *data, uint32_t release_device) /* 0x004D01E0 */
{ release_graphics(data, (int32_t)release_device); }
static void video_set_mode(void *data, uint32_t mode) /* 0x004CFDC0 */
{ configure_display(data, (int32_t)mode); }

void pharaoh_windows_display_mode_bind_video(PharaohVideoLoopOperations *loop)
{
    loop->release_display_device = video_release;
    loop->set_display_mode = video_set_mode;
    loop->reset_video_buffers = resize_screen;
    loop->redraw_background = clear_warnings;
    loop->initialize_display_device = begin_graphics_result;
    loop->update_display_confirmation = open_display_confirmation;
}

void pharaoh_windows_display_mode_bind_keys(PharaohWindowsStartupHost *host,
    PharaohWindowKeyOperations *operations, PharaohWindowKeyContext *context)
{
    display.host = host;
    operations->release_graphics = release_graphics;
    operations->begin_graphics = begin_graphics;
    operations->configure_display = configure_display;
    operations->resize_screen = resize_screen;
    operations->open_display_confirmation = open_display_confirmation;
    if (operations->clear_warnings == NULL) operations->clear_warnings = clear_warnings;
    context->redraw = &host->graphics.redraw_requested;
    /* 0x00E38E5C: the host session stays windowed (see the F6 note in
       windows_city_keys.c). */
    context->fullscreen = &host->graphics.color_mode_selection;
    context->display_transition =
        (int32_t *)(void *)&host->graphics.display_initialization_in_progress;
    context->main_window = &host->graphics.main_window;
    context->client_width = &host->graphics.hit_width;
    context->client_height = &host->graphics.hit_height;
    context->screen_width = &host->graphics.render_width;
    context->screen_height = &host->graphics.render_height;
    context->desktop_width = &host->graphics.desktop_width;
    context->desktop_height = &host->graphics.desktop_height;
}

int32_t pharaoh_windows_display_mode_key(PharaohWindowsStartupHost *host,
    void *window, uint32_t key, intptr_t lparam, intptr_t *result)
{
    if (host == NULL || result == NULL ||
            (key != VK_F5 && (key < VK_F7 || key > VK_F9)))
        return 0;
    display.operations = (PharaohWindowKeyOperations){.user_data = host};
    display.context = (PharaohWindowKeyContext){.operations = &display.operations,
        .current_window = window_cell(host), .key_pressed = &display.key_pressed,
        .control_held = &display.control_held,
        .cheats_disabled = &display.cheats_disabled};
    pharaoh_windows_display_mode_bind_keys(host, &display.operations, &display.context);
    *result = pharaoh_window_procedure_keyboard(&display.context, window,
        WM_KEYDOWN, (uintptr_t)key, lparam);
    host->current_window_id = *display.context.current_window;
    return 1;
}

/* The WindowDisplayConfirm arms of the frame 0x004D75D0: the background
   0x00534540 and the button 0x005345A0, the focus 0x00426450/0x004D6740,
   the button input 0x004261D0 and the timeout. */
void pharaoh_windows_display_mode_confirmation_frame(PharaohWindowsStartupHost *host,
    int32_t mouse_x, int32_t mouse_y, uint8_t left_pressed, uint8_t right_pressed)
{
    const int32_t x = host->graphics.ui_origin_x + ConfirmationPanelX;
    const int32_t y = host->graphics.ui_origin_y + ConfirmationPanelY;
    PharaohGenericButtonFocusState focus = {0, 0};
    display.focused_button = pharaoh_generic_buttons_get_focus(x, y,
        confirmation_button, 1, mouse_x, mouse_y, &focus);
    if (host->graphics.redraw_requested != 0 ||
            display.focused_button != display.drawn_focus) {
        pharaoh_windows_startup_host_draw_display_confirmation(host,
            &display.word_metrics, display.focused_button);
        display.drawn_focus = display.focused_button;
    }
    PharaohGenericButtonInputState input = {.origin_x = x, .origin_y = y,
        .cursor_x = mouse_x, .cursor_y = mouse_y, .left_pressed = left_pressed,
        .right_pressed = right_pressed, .action_context = host};
    if (pharaoh_generic_buttons_handle_mouse(&input, confirmation_button, 1) != 0) {
        display.drawn_focus = -1;
        return;
    }
    if ((int32_t)pharaoh_windows_time_ms() >
            (int32_t)(display.opened_tick + (uint32_t)ConfirmationTimeoutMs)) {
        confirmation_timeout(host);
        display.drawn_focus = -1;
    }
}
