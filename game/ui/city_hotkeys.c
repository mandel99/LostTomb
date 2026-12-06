/* City window debug and cheat hotkeys. */
#include "pharaoh/ui/city_hotkeys.h"
#include "pharaoh/ui/window_ids.h"

enum { WM_KEYDOWN_ID = 0x100, WM_SYSKEYDOWN_ID = 0x104, VK_ALT = 0x12 };

uint8_t pharaoh_city_hotkey(const PharaohCityHotkeyState *s,
    const PharaohCityHotkeyOperations *o, int32_t message, int32_t key)
{
    const uint16_t alt = (uint16_t)o->async_key_state(o->user_data, VK_ALT);

    if (*s->current_window != WindowCity) {
        return 0;
    }
    if (message != WM_KEYDOWN_ID) {
        if (message != WM_SYSKEYDOWN_ID) {
            return 0;
        }
        if (key == '1') {
            o->screenshot(o->user_data, "shot1.bmp");
        } else if (key == '2') {
            o->screenshot(o->user_data, "shot2.bmp");
        }
    }
    switch (key) {
    case 'C': case 'c':
        if (*s->cheats_allowed != 0 && (alt & 0xff00u) != 0) {
            o->show_cheat_input(o->user_data);
            return 1;
        }
        break;
    case 'F': case 'f':
        if (*s->cheats_allowed != 0 && (alt & 0xff00u) != 0 && *s->campaign_loaded != 0 &&
                *s->current_window != WindowNameInput) {
            o->unlock_all(o->user_data);
            o->save_profile(o->user_data);
            return 1;
        }
        break;
    default:
        break;
    }
    return 0;
}
