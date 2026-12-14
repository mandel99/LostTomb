/* City window debug and cheat hotkeys. */
#include "ui/CityHotkeys.h"
#include "ui/WindowIds.h"

enum { WmKeydownId = 0x100, WmSyskeydownId = 0x104, VK_ALT = 0x12 };

uint8_t CityHotkey(const CityHotkeyState *s,
    const CityHotkeyOperations *o, int32_t message, int32_t key)
{
    const uint16_t alt = (uint16_t)o->asyncKeyState(o->userData, VK_ALT);

    if (*s->currentWindow != WindowCity) {
        return 0;
    }
    if (message != WmKeydownId) {
        if (message != WmSyskeydownId) {
            return 0;
        }
        if (key == '1') {
            o->screenshot(o->userData, "shot1.bmp");
        } else if (key == '2') {
            o->screenshot(o->userData, "shot2.bmp");
        }
    }
    switch (key) {
    case 'C': case 'c':
        if (*s->cheatsAllowed != 0 && (alt & 0xff00u) != 0) {
            o->showCheatInput(o->userData);
            return 1;
        }
        break;
    case 'F': case 'f':
        if (*s->cheatsAllowed != 0 && (alt & 0xff00u) != 0 && *s->campaignLoaded != 0 &&
                *s->currentWindow != WindowNameInput) {
            o->unlockAll(o->userData);
            o->saveProfile(o->userData);
            return 1;
        }
        break;
    default:
        break;
    }
    return 0;
}
