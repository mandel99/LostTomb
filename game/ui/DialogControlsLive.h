#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ui/GenericButtonFocus.h"
#include "ui/BitmapFont.h"
#include "ui/MessageDialogLive.h"
#include "ui/RichText.h"
#include "ui/CityMessageRecord.h"

typedef struct DialogPageControls {
    int16_t type, subtype;
    uint8_t reserved[2];
    int16_t x, y; /* read by 0x004C5BF0 */
    int16_t width, height;
    uint8_t reserved2[66];
} DialogPageControls;
_Static_assert(sizeof(DialogPageControls)==80,"native page stride");
_Static_assert(offsetof(DialogPageControls,x)==6 &&
    offsetof(DialogPageControls,width)==10,"native page position and width");
_Static_assert(offsetof(DialogPageControls,height)==12,"native page height");

typedef struct DialogControlsLive {
    const int32_t *category; /* 0x00D3A6E8 */
    const uint16_t *specialFlag; /* 0x00D3B186 */
    const int32_t *video; /* 0x00D3B180 */
    uint8_t *drawActive; /* 0x00E38DC9 */
    uint8_t *forceRefresh; /* 0x00E38DC8 */
    const uint8_t *closeRequested; /* 0x00E38DF8 */
    uint8_t *redraw; /* 0x00E38DCA */
    int32_t *focus; /* 0x007056C8 */
    int32_t *page; /* 0x00D3B124 */
    int32_t *historyCount; /* 0x00D3AAE0 */
    int32_t *historyPage; /* 0x00D3AE04 */
    int32_t *historyScroll; /* 0x00D3AAE4 */
    int32_t *scroll; /* 0x00D3B130 */
    int32_t *drag; /* 0x00D3B138 */
    int32_t *linkState; /* 0x00D3B12C */
    const int32_t *showScroll; /* 0x00D3B134 */
    const int32_t *x,*y; /* 0x00D3B160, 0x00D3B15C */
    const int32_t *panelX,*panelY; /* 0x00D3B154, 0x00D3B150 */
    const int32_t *panelW,*panelH; /* 0x00D3B14C, 0x00D3B148 */
    const int32_t *fontId; /* 0x00F56F8C */
    const DialogPageControls *pages; /* 0x00E209B8 */
    ImageButtonRecord *categoryButtons[8]; /* 0x005C7E48, 0x005C7EC0, 0x005C7F88, 0x005C7FB0, 0x005C7F38, 0x005C7EE8, 0x005C7FD8, 0x005C8050 */
    ImageButtonRecord *back,*dismiss,*up,*down,*extra; /* 0x005C7DA8, 0x005C7DD0, 0x005C7DF8, 0x005C7E20, 0x005C7E70 */
    ImageButtonDrawState *draw;
    const BitmapFont *font;
    BitmapTextDrawState *text;
    TextSelection *selection;
    const MessageDialogLiveCloseContext *close;
    RichTextState *rich;
    void *user;
    /* Live adapters for existing normalized owners; must synchronize shared state on each call. */
    int32_t (*imageMouse)(void *,int32_t,int32_t,ImageButtonRecord *,int32_t); /* 0x00425990 */
    void (*tooltip)(void *,int32_t,int32_t,const ImageButtonRecord *,int32_t,int32_t); /* 0x00425BC0 */
    int32_t (*specialFocus)(void *,int32_t,int32_t,int32_t); /* 0x00426450, table 5E02C0 */
    int32_t (*specialMouse)(void *,int32_t,int32_t,int32_t); /* 0x004261D0, same table */
    void (*specialDraw)(void *); /* 0x004C5CE0 */
    int32_t (*scrollbar)(void *); /* 0x004C7DB0 */
    int32_t (*linkHit)(void *); /* 0x004C7F70 */
} DialogControlsLive;
void MessageDialogDrawControlsLive(const DialogControlsLive *c); /* 004C7340 */

/* The message dialog's line scroll, back and go-to buttons. */
typedef struct DialogButtonActions {
    int32_t buttonParameter;       /* 0x00D3B198 */
    int32_t *scroll;                /* 0x00D3B130 */
    const int32_t *scrollMaximum;  /* 0x00D3B134 */
    int32_t *page;                  /* 0x00D3B124 */
    int32_t *historyCount;         /* 0x00D3AAE0 */
    const int32_t *historyPage;    /* 0x00D3AE04, entry count-1 */
    const int32_t *historyScroll;  /* 0x00D3AAE4, entry count-1 */
    int32_t *drag;                  /* 0x00D3B138 */
    int32_t *linkState;            /* 0x00D3B12C */
    const DialogPageControls *pages; /* 0x00E209B8 */
    const CityMessageRecord *messages; /* 0x00E95228 */
    int32_t currentMessage;        /* 0x00E951E4 */
    uint8_t *currentWindow;        /* 0x00E38DDA */
    uint8_t *redraw;                /* 0x00E38DCA */
    void *userData;
    void (*resetLinks)(void *);                        /* 0x004C8040 */
    int32_t (*problemTile)(void *, int32_t group);     /* 0x004B80B0 */
    void (*focusTile)(void *, int32_t gridOffset);    /* 0x00430CD0 */
} DialogButtonActions;
void MessageDialogScrollLine(const DialogButtonActions *c); /* 0x004C7E90 */
void MessageDialogBack(const DialogButtonActions *c);        /* 0x004C7EE0 */
void MessageDialogGoTo(const DialogButtonActions *c);       /* 0x004E2380 */
void MessageDialogHandleControlsLive(const DialogControlsLive *c); /* 004C7770 */
