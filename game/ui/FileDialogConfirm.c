/* Load / save dialog confirmation. */
#include "ui/FileDialogConfirm.h"
#include "ui/WindowIds.h"

#include <stdio.h>
#include <string.h>

#include "core/MemoryStrings.h"

void FileDialogConfirm(const FileDialogConfirmContext *c,
    const FileDialogConfirmOperations *o)
{
    char path[100];

    *c->focusA = 0;
    *c->focusB = 0;
    *c->focusC = 0;
    *c->focusD = 0;
    if (*c->button == 0) {
        *c->lastWindow = *c->previousWindow;
        *c->redraw = 1;
        return;
    }
    if (*c->button != 1) {
        return;
    }
    o->removeExtension(o->userData, c->fileName);
    MemoryCopyForward((const unsigned char *)"sav", (unsigned char *)c->extension, 3);
    o->appendExtension(o->userData, c->fileName);
    snprintf(path, sizeof path, "%s\\%s", o->playerDirectory(o->userData), c->fileName);
    if (*c->mode >= 1) {
        if (o->fileExists(o->userData, path) == 0) {
            o->removeExtension(o->userData, c->fileName);
            *c->error = 100;
            return;
        }
    }
    if (*c->mode == 1) {
        o->closeSound(o->userData, 0);
        o->loadGame(o->userData, path);
    } else if (*c->mode == 2) {
        o->deleteSave(o->userData, path);
    } else {
        void *const existing = o->openFile(o->userData, path, c->readMode);
        if (existing != NULL) {
            (void)o->closeFile(o->userData, existing);
            o->selectText(o->userData, 5, 0x6e);
            o->selectTextSecondary(o->userData, 5, 0x6f);
            if (o->messageBox(o->userData, *c->currentText, *c->secondaryText, 4) == 7) {
                o->removeExtension(o->userData, c->fileName);
                return;
            }
        }
        o->saveGame(o->userData, path);
        if (*c->campaignReplay == 1) {
            memcpy(c->replayPath, path, strlen(path) + 1);
            o->saveProfile(o->userData, o->recordPath(o->userData));
        }
    }
    o->removeExtension(o->userData, c->fileName);
    memcpy(c->lastFile, c->fileName, strlen(c->fileName) + 1);
    if (*c->mode < 2) {
        *c->lastWindow = WindowCity;
    }
    *c->redraw = 1;
}
