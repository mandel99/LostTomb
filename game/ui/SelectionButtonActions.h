#pragma once

#include <stdint.h>

typedef struct SelectionButtonState {
    uint32_t toggle; /* 0x00EADD44 */
    uint32_t selectionMode; /* 0x00EADCC0 */
    uint32_t selectedBuilding; /* 0x00EADD6C */
    uint32_t buttonParameter; /* 0x00D3B198 */
    uint32_t currentPlayer; /* 0x00EAAC28 */
    int32_t primaryCount; /* 0x00F53DD8 */
    int32_t secondaryCount; /* 0x00F53E6C */
    const uint32_t *offsets; /* 0x00F53E70 */
    /* Storage id BYTE of building record 0, stride 0x108 bytes. */
    const uint8_t *buildingStorageIds; /* 0x00799A99 */
    /* Resource mode bytes of storage record 0, stride 196 bytes. */
    uint8_t *storageRecords; /* 0x007900C2 */
    /* Selected building DWORD of player record 0, stride 0x49D8 bytes. */
    uint32_t *playerSelectedBuilding; /* 0x00EA5EE4 */
    uint8_t redrawRequested; /* 0x00E38DCA */
} SelectionButtonState;

/* Concrete borrowed fields for the same four algorithms. resourceStates is
 * the selected196-byte storage record's actual36-byte mode field; the caller
 * resolves storageId from its real building view, not a copied owner array.
 * playerSelectedBuilding is the actual selected player's EA5EE4 DWORD.
 * Unused branch fields may be NULL; a reached branch requires its real field. */
typedef struct SelectionButtonBorrowedState {
    volatile uint32_t *toggle;                    /* 0x00EADD44 */
    volatile uint32_t *selectionMode;            /* 0x00EADCC0 */
    const volatile uint32_t *selectedBuilding;   /* 0x00EADD6C */
    const volatile uint32_t *buttonParameter;    /* 0x00D3B198 */
    const volatile int32_t *primaryCount;        /* 0x00F53DD8 */
    const volatile int32_t *secondaryCount;      /* 0x00F53E6C */
    const uint32_t *offsets;                      /* 0x00F53E70 */
    volatile uint8_t *resourceStates;            /* 0x007900C2 + owner*196 */
    volatile uint32_t *playerSelectedBuilding;  /* 0x00EA5EE4 + player*0x49D8 */
    volatile uint8_t *redrawRequested;           /* 0x00E38DCA */
} SelectionButtonBorrowedState;

void SelectionToggleBorrowed(const SelectionButtonBorrowedState *);
void SelectionEnableModeBorrowed(const SelectionButtonBorrowedState *);
void SelectionMarkPrimaryBorrowed(const SelectionButtonBorrowedState *);
void SelectionApplyBorrowed(const SelectionButtonBorrowedState *);

void SelectionToggle(SelectionButtonState *state);
void SelectionEnableMode(SelectionButtonState *state);
void SelectionMarkPrimary(SelectionButtonState *state);
void SelectionApply(SelectionButtonState *state);
