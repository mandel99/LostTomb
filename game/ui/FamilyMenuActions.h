#pragma once

#include <stdint.h>

enum FamilyDialogAction {
    FamilyDialogDeleteDynasty
};

typedef struct FamilyMenuState {
    uint8_t currentScreen; /* 0x00E38DDA */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uint32_t textEditState; /* 0x00E20998 */
    uint32_t selectedRow; /* 0x00D3B198 */
    uint32_t highlightedRow; /* 0x006059FC */
    uint32_t inputWindow; /* 0x00E94DC0 */
    char familyName[32]; /* 0x00E38E74 */
    /* Selects the text the current text pointer then names. */
    void (*selectText)(void *userData, int32_t group,
        int32_t index); /* 0x004CC110 */
    const char *const *currentText; /* 0x00E20768 */
    void (*prepareTextEditor)(void *userData, int32_t mode); /* 0x004CC500 */
    void (*prepareTextCursor)(void *userData); /* 0x004CC3C0 */
    void (*prepareTextSelection)(void *userData); /* 0x004CC3E0 */
    void (*showDialog)(void *userData, int32_t message,
        enum FamilyDialogAction action, int32_t style); /* 0x004264D0 */
    void *userData;
} FamilyMenuState;

void FamilyOpenNameChoices(FamilyMenuState *state);
void FamilyCloseNameChoices(FamilyMenuState *state);
void FamilyChooseName(FamilyMenuState *state);
void FamilyBeginNew(FamilyMenuState *state);
void FamilyRequestDelete(FamilyMenuState *state);
