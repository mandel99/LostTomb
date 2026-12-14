#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { EditorSelectListCapacity = 78 };

typedef void EditorSelectAction(void);

typedef struct EditorSelectButton {
    int16_t left;
    int16_t top;
    int16_t right;
    int16_t bottom;
    EditorSelectAction *leftAction;
    EditorSelectAction *rightAction;
    uint8_t activated;
    uint8_t unknown11;
    uint8_t unknown12;
    uint8_t trigger;
    int32_t parameter;
    int16_t parameter2;
    int16_t parameter3;
} EditorSelectButton;

/* The native list globals; the actions are the fixed code addresses
   0x00403950 (choose) and 0x0051F780 (no right-click action). */
typedef struct EditorSelectListState {
    int32_t *x;                                 /* 0x00605954 */
    int32_t *y;                                 /* 0x0060594C */
    int32_t *count;                             /* 0x00605948 */
    int32_t *rows;                              /* 0x00605950 */
    int32_t *columns;                           /* 0x006057EC */
    int32_t *languageGroup;                    /* 0x00605944 */
    int32_t *textBase;                         /* 0x00605940 */
    uint8_t **target8;                          /* 0x00605930 */
    int16_t **target16;                         /* 0x00605934 */
    int32_t **target32;                         /* 0x00605938 */
    int32_t *use;                               /* 0x0060593C */
    int32_t *targetKind;                       /* 0x0060592C */
    uint8_t *heading;                           /* 0x006057F0 */
    EditorSelectAction **onChoose;     /* 0x00605A50 */
    int32_t *items;                             /* 0x006057F4, 78 entries */
    EditorSelectButton *buttons;         /* 0x00704DC8, 78 entries */
    uint32_t *previousWindow;                  /* 0x00605958 */
    uint8_t *currentWindow;                    /* 0x00E38DDA */
    uint32_t *windowRefreshInterval;          /* 0x00E38DDC */
    EditorSelectAction *selectAction;
    EditorSelectAction *noAction;
} EditorSelectListState;

/* Complete C translation of Pharaoh.exe 0x00403C00; the native reads
   keepItems and inEditor as bytes. */
void EditorSelectListOpen(const EditorSelectListState *state,
    int32_t x, int32_t y, int32_t count, int32_t group,
    int32_t textBase, uint8_t *target8, int16_t *target16,
    int32_t *target32, int32_t use, int32_t targetKind,
    uint8_t keepItems, EditorSelectAction *onChoose,
    uint8_t inEditor, int32_t rows, int32_t heading);

/* The cells of the list's choose action 0x00403950. */
struct EmpireObjectRecord;
typedef struct EditorSelectChooseState {
    const uint8_t *heading;                     /* 0x006057F0 */
    const int32_t *buttonParameter;            /* 0x00D3B198 */
    const int32_t *rows;                        /* 0x00605950 */
    int32_t *hasFooter;                        /* 0x00605A58 */
    const int32_t *targetKind;                 /* 0x0060592C */
    uint8_t *currentWindow;                    /* 0x00E38DDA */
    const int32_t *selectedObject;             /* 0x0077591C */
    struct EmpireObjectRecord *objects;  /* 0x0077F748 */
    const int32_t *items;                       /* 0x006057F4, 78 entries */
    uint8_t *const *target8;                    /* 0x00605930 */
    int16_t *const *target16;                   /* 0x00605934 */
    int32_t *const *target32;                   /* 0x00605938 */
    const int32_t *textBase;                   /* 0x00605940 */
    const int32_t *use;                         /* 0x0060593C */
    const int32_t *newMapSize;                /* 0x00605A18 */
    const int32_t *editorFlag;                 /* 0x00605A3C */
    const uint32_t *previousWindow;            /* 0x00605958 */
    uint32_t *windowRefreshInterval;          /* 0x00E38DDC */
    uint8_t *redraw;                            /* 0x00E38DCA */
    EditorSelectAction **onChoose;      /* 0x00605A50 */
} EditorSelectChooseState;
typedef struct EditorSelectChooseOperations {
    void *userData;
    int32_t (*countFoodKinds)(void *userData);                   /* 0x00443710 */
    uint8_t (*resourceAvailable)(void *userData, int32_t resource); /* 0x00442870 AL */
    void (*warning)(void *userData, int32_t text);                 /* 0x005344C0 */
    void (*mapReset)(void *userData, int32_t size);               /* 0x004DE430 */
    void (*recordPoolClear)(void *userData);                     /* 0x00444B10 */
    void (*walkersReset)(void *userData);                         /* 0x004BB090 */
} EditorSelectChooseOperations;
/* Complete C translation of Pharaoh.exe 0x00403950, the list buttons'
   choose action: stores the chosen item through the target of its kind
   (the empire editor's food rows keep at most four food kinds and meat
   needs straw), resets the map for the New map list and returns to the
   previous window. */
void EditorSelectListChoose(const EditorSelectChooseState *state,
    const EditorSelectChooseOperations *ops);
