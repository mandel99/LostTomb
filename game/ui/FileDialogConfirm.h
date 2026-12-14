#pragma once

#include <stdint.h>

typedef struct FileDialogConfirmOperations {
    void *userData;
    void (*removeExtension)(void *, char *name);                         /* 0x004CE3A0 */
    void (*appendExtension)(void *, char *name);                         /* 0x004CE3C0 */
    const char *(*playerDirectory)(void *);                              /* 0x005169C0 */
    int32_t (*fileExists)(void *, const char *path);                     /* 0x004CE3F0 */
    void (*closeSound)(void *, int32_t channel);                         /* 0x0055F561 on 0x00E92BF8 */
    void (*loadGame)(void *, const char *path);                          /* 0x004D5100 */
    void (*deleteSave)(void *, const char *path);                        /* 0x004D4D80 */
    void *(*openFile)(void *, const char *path, const char *mode);      /* 0x00561A0A */
    int32_t (*closeFile)(void *, void *file);                            /* 0x00561994 */
    void (*selectText)(void *, int32_t group, int32_t entry);            /* 0x004CC110 */
    void (*selectTextSecondary)(void *, int32_t group, int32_t entry);  /* 0x004CC160 */
    int32_t (*messageBox)(void *, const char *title, const char *body, uint32_t type); /* 0x00538CD0 */
    void (*saveGame)(void *, const char *path);                          /* 0x004D4E20 */
    const char *(*recordPath)(void *);                                   /* 0x00516A20 */
    void (*saveProfile)(void *, const char *path);                       /* 0x0041B8A0 on 0x006FDD08 */
} FileDialogConfirmOperations;

typedef struct FileDialogConfirmContext {
    const int32_t *button;               /* 0x00D3B198 */
    int32_t *focusA, *focusB, *focusC, *focusD; /* 0x007056C4/0x007056C8/0x007056B8/0x007056C0 */
    uint8_t *lastWindow;                /* 0x00E38DDA */
    const uint8_t *previousWindow;      /* 0x00D3B1BC */
    uint8_t *redraw;                     /* 0x00E38DCA */
    char *fileName;                     /* 0x00E37100 */
    char *extension;                     /* 0x00E38AEC, 3 bytes copied */
    const uint8_t *mode;                 /* 0x00D3B1C0: 0 save, 1 load, 2 delete */
    uint8_t *error;                      /* 0x00D3B1B3 */
    const char **currentText, **secondaryText; /* 0x00E20768/0x00E20764 */
    const uint8_t *campaignReplay;      /* 0x007027B4 */
    char *replayPath;                   /* 0x00700998 */
    char *lastFile;                     /* 0x00E370BC */
    const char *readMode;               /* 0x005761CC: "r" */
} FileDialogConfirmContext;

/* Complete typed C translation of Pharaoh.exe 0x00402720: the load/save
   dialog's OK (button 1) builds "<player dir>\\<name>.sav" and loads,
   deletes or saves it (asking before overwriting, 5:0x6E/0x6F; No keeps
   the dialog); a missing file to load or delete sets error 100. Cancel
   (button 0) returns to the previous window. */
void FileDialogConfirm(const FileDialogConfirmContext *c,
    const FileDialogConfirmOperations *o);
