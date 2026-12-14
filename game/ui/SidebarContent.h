#pragma once
#include "ui/GenericButtonFocus.h"
#include "ui/SidebarBackground.h"

typedef struct SidebarContent {
    const int32_t *collapsed;                     /* 0x00F53F78 */
    const int32_t *sidebarX;                     /* 0x00F53F64 */
    const int32_t *collapsedX;                   /* 0x00F53F60 */
    const int32_t *category;                      /* 0x007056EC */
    const int32_t *categoryImageBase;           /* 0x00F567C4 */
    const int32_t *caption;                       /* 0x00E94E0C */
    const int32_t *bodyFont;                     /* 0x00F56F8C */
    const int32_t *originX;                      /* 0x00E38DA8 */
    const int32_t *originY;                      /* 0x00E38DA4 */
    int32_t *previousCaption;                    /* 0x00F53DB0 */
    const uint8_t *uiRedraw;                     /* 0x00E38DC9 */
    const int32_t *commandA;                     /* 0x00BC968C */
    const int32_t *commandB;                     /* 0x00BC9694 */
    ImageButtonRecord *commandButton;     /* 0x005C7520, enabled at 0x005C7538 */
    ImageButtonRecord *expandedControls;  /* 0x005C7300 */
    ImageButtonRecord *expandedBuildings; /* 0x005C7370 */
    ImageButtonRecord *expandedExtra;     /* 0x005C7980 */
    ImageButtonRecord *collapsedControl;  /* 0x005C7348 */
    ImageButtonRecord *collapsedBuildings; /* 0x005C75B0 */
    const int32_t *editorActive;                 /* 0x00605A3C */
    const int32_t *editorDirty;                  /* 0x006059E4 */
    const uint32_t *mapDirty;                    /* 0x00E38DCC, camera-scroll request DWORD */
    int32_t *minimapDirty;                       /* 0x00F53FD0 */
    void *userData;
    void (*drawButtons)(void *,int32_t x,int32_t y,ImageButtonRecord *,int32_t count); /* 0x00425730 */
    void (*drawSprite)(void *,int32_t image,int32_t x,int32_t y); /* 0x0053E590 */
    void (*drawCenteredLanguage)(void *,int32_t group,int32_t entry,int32_t x,int32_t y,
        int32_t width,int32_t font,int32_t color,int32_t originX,int32_t originY); /* 0x004D6250 */
    void (*drawMinimap)(void *,int32_t x,int32_t y,int32_t width,int32_t height); /* 0x0043E810 */
    void (*drawLine)(void *,int32_t x0,int32_t y0,int32_t x1,int32_t y1,int32_t color); /* 0x004CD510 */
    const uint8_t *windowId;                     /* 0x00E38DDA */
    const int32_t *messageCount;                 /* 0x00E951EC */
    const int32_t *problemCount;                 /* 0x00E951D8 */
    const int32_t *scenarioMode;                 /* 0x00E38EBC */
    const int32_t *smallFont;                    /* 0x00F56F84 */
    int32_t *previousMessageCount;              /* 0x00F53DA0 */
    ImageButtonRecord *messageButton;     /* 0x005C7544, enabled at 0x005C755C */
    ImageButtonRecord *problemButton;     /* 0x005C7568, enabled at 0x005C7580 */
    ImageButtonRecord *scenarioButton;    /* 0x005C758C, enabled at 0x005C75A4 */
    void (*drawNumberCentered)(void *,int32_t value,int32_t prefix,int32_t x,
        int32_t y,int32_t width,int32_t font,int32_t color); /* 0x004CCE90; native empty prefix */
    void *minimapUserData; /*NULL retains userData*/
} SidebarContent;

void SidebarDrawButtons(SidebarContent *);
void SidebarDrawCaption(SidebarContent *,int32_t force,int32_t x);
void SidebarDrawCategory(SidebarContent *,int32_t force,int32_t x);
void SidebarDrawMinimap(SidebarContent *,int32_t force);
void SidebarDrawMessageCount(SidebarContent *,int32_t force);
/* Binds five actual C children and their live state; other providers retain
 * their caller-owned callbacks and userData. Must outlive background use. */
void SidebarBindContent(SidebarBackgroundOperations *,SidebarContent *);
