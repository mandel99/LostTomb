/* Empire editor object placement. */
#include "ui/EmpireObjectPlace.h"

#include "commerce/EmpireQueries.h"
#include "assets/SpriteLibraries.h"

#include <stddef.h>
#include <string.h>
#include "editor/EmpireEditorToolIds.h"

_Static_assert(offsetof(EmpireObjectRecord, imageId) == 0x0c &&
    offsetof(EmpireObjectRecord, secondaryX) == 0x14 &&
    offsetof(EmpireObjectRecord, cityType) == 0x18 &&
    sizeof(EmpireCityRecord) == 0x6a &&
    offsetof(EmpireRouteRecord, pathLength) == 0x134 &&
    offsetof(EmpireRouteRecord, pointCount) == 0x141 &&
    sizeof(EmpireRouteRecord) == 0x144,
    "empire editor records keep the native layout");

/* The native addresses the sprite image records (0x010D69F8) through the
   +8 cell of record 0: 0x010D6A0C/0x010D6A0E are the width and height. */
static const SpriteImageRecordContext *ImageRecord(const uint8_t *imageRecords, int32_t record)
{
    return (const SpriteImageRecordContext *)(const void *)
        (imageRecords - offsetof(SpriteImageRecordContext, isometricTopBytes)) + record;
}

void EmpireObjectPlace(const EmpireObjectPlaceContext *c,
    const EmpireObjectPlaceOperations *o, int32_t index, int32_t keepPrimary)
{
    EmpireObjectRecord *r = (EmpireObjectRecord *)(void *)c->objects + index;
    /* routeInUse is the inUse byte of city 1 (0x0077DE00 + 0x6A) */
    const EmpireCityRecord *cities =
        (const EmpireCityRecord *)(const void *)c->routeInUse - 1;
    int32_t x = *c->mouseX, y = *c->mouseY, w, h, image, record;
    int rebuild = 0;

    if (*c->mouseLeft == 0 && *c->mouseRight == 0 && *c->mouseMiddle == 0) {
        return;
    }
    if (x < *c->insetX || x >= *c->windowWidth - *c->insetX * 2) {
        return;
    }
    if (y < *c->insetTop || y >= *c->windowHeight - *c->insetBottom - *c->insetTop) {
        return;
    }
    if (r->inUse == 0) {
        r->kind = (uint8_t)*c->placingKind;
        r->imageId = (uint16_t)*c->placingImage;
        if (*c->placingKind == 1) {
            int32_t used = 1;
            for (int32_t i = 0; i < 60; ++i) {
                if (cities[1 + i].inUse != 0) {
                    ++used;
                }
            }
            if (used > 0x3c) {
                *c->warningKind = 4;
                o->showWarning(o->userData, 0x22, 1);
                return;
            }
            rebuild = 1;
        } else if (*c->placingKind == 0) {
            int32_t variant = *c->placingImage - *c->ornamentBase;
            if (variant >= *c->ornamentMax) {
                variant = *c->ornamentMax;
            }
            r->imageOffset = (uint16_t)variant;
        }
    }
    *c->selectedObject = index;
    r->inUse = *c->mouseRight != 0 ? 2 : 1;
    image = r->imageId; /* native zero-extends the WORD */
    record = image < *c->imageCount ? image : 0;
    w = ImageRecord(c->imageRecords, record)->width;
    h = ImageRecord(c->imageRecords, record)->height;
    if (r->kind == EmpireRouteSea) {
        w = 90;
        h = 20;
    }
    x = x - w / 2 - *c->insetX + *c->scrollX;
    y = y - h / 2 - *c->insetTop + *c->scrollY;
    if (*c->editingSecondary != 0) {
        r->secondaryX = (int16_t)x;
        r->secondaryY = (int16_t)y;
        if (keepPrimary == 0) {
            r->x = (int16_t)x;
            r->y = (int16_t)y;
        }
    } else {
        r->x = (int16_t)x;
        r->y = (int16_t)y;
    }
    r->imageWidth = (uint16_t)w;
    r->imageHeight = (uint16_t)h;
    if (rebuild) {
        r->cityType = EmpireCityEgyptianTrade;
        o->rebuildRoutes(o->userData);
        o->refreshCities(o->userData);
    }
    *c->dragState = 0;
    *c->redraw = 1;
}

enum {
    EmpireEditorWindow = 0x15
};

static EmpireObjectRecord *EditorObject(const EmpireEditorButtons *b, int32_t index)
{
    return (EmpireObjectRecord *)(void *)b->objects + index;
}

/* Complete C translation of native 0x004075A0: button 1 selects the
   previous object, 0 the next, clamped to the object count. */
void EmpireEditorStepObject(const EmpireEditorButtons *b)
{
    if (*b->currentWindow != EmpireEditorWindow) return;
    int32_t selected = *b->selectedObject;
    if (*b->buttonParameter == 1) *b->selectedObject = --selected;
    else if (*b->buttonParameter == 0) *b->selectedObject = ++selected;
    if (selected < 0) *b->selectedObject = selected = 0;
    if (selected >= *b->objectCount)
        *b->selectedObject = selected = *b->objectCount - 1;
    const EmpireObjectRecord *object = EditorObject(b, selected);
    if (object->inUse != 0) *b->selectedImage = object->imageId;
    *b->redrawRequested = 1;
}

/* Complete C translation of native 0x00407370. Button 8 leaves the editor
   when the food kinds are valid; 3 deletes the selected object; 14 starts
   a new object; 15 marks the new object; 2 edits the selected object. */
void EmpireEditorTool(const EmpireEditorButtons *b)
{
    const int32_t button = *b->buttonParameter;
    if (button == 8) {
        if (!b->foodKindsValid(b->userData)) {
            b->openPopup(b->userData, 0x7d, b->noOperation, 1);
            return;
        }
        b->cityReturn(b->userData);
        return;
    }
    if (button == 2) {
        if (*b->objectCount <= 0) return;
    } else if (button == 3) {
        b->removeObject(b->userData, *b->selectedObject);
        b->updateHitIndex(b->userData);
        b->initCities(b->userData);
        *b->buttonParameter = 0;
        EmpireEditorStepObject(b);
        return;
    }
    *b->tool = button;
    if (button == 14) {
        const int32_t slot = b->freeSlot(b->userData);
        *b->newObject = slot;
        EmpireRouteRecord *placement =
            (EmpireRouteRecord *)(void *)b->placements + slot;
        placement->pointCount = 0;
        placement->pathLength = 0;
    } else if (button == 15) {
        *b->newObject = 1;
        *b->redrawRequested = 1;
        return;
    }
    if (*b->tool == EmpireEditorToolObjectSelected) {
        const int32_t selected = *b->selectedObject;
        EmpireObjectRecord *object = EditorObject(b, selected);
        if (object->inUse != 0) {
            if (object->kind == EmpireObjectCity) {
                const uint16_t image = b->cityImage(b->userData, selected);
                object->imageId = image;
                *b->redrawRequested = 1;
                *b->selectedImage = image;
                return;
            }
            if (object->kind == EmpireObjectOrnament) {
                const int32_t image = *b->imageBase + object->imageOffset;
                if (image < *b->imageLimit) {
                    *b->selectedImage = image;
                    *b->redrawRequested = 1;
                    return;
                }
                *b->selectedImage = *b->imageLimit;
            } else {
                *b->selectedImage = object->imageId;
            }
        }
    }
    *b->redrawRequested = 1;
}

/* Complete C translation of native 0x004074C0. */
void EmpireEditorLoad(const EmpireEditorButtons *b)
{
    b->loadEmpire(b->userData, 0);
    *b->redrawRequested = 1;
}

/* Complete C translation of native 0x004074E0: button 1 the previous
   image, 0 the next, 2 the first, 3 the middle and 4 the last; the range
   wraps. Editing an object stores the image and its offset. */
void EmpireEditorStepImage(const EmpireEditorButtons *b)
{
    const int32_t base = *b->imageBase;
    const int32_t limit = *b->imageLimit;
    int32_t image = *b->selectedImage;
    switch (*b->buttonParameter) {
    case 1: image -= 1; break;
    case 0: image += 1; break;
    case 2: image = base; break;
    case 3: image = base + (limit - base) / 2; break;
    case 4: image = limit; break;
    default: break;
    }
    *b->selectedImage = image;
    if (image > limit) *b->selectedImage = image = base;
    if (image < base) *b->selectedImage = image = limit;
    if (*b->tool == EmpireEditorToolObjectSelected) {
        EmpireObjectRecord *object = EditorObject(b, *b->selectedObject);
        if (object->inUse != 0) {
            object->imageId = (uint16_t)image;
            object->imageOffset = (uint16_t)(image - base);
        }
    }
    *b->redrawRequested = 1;
}
