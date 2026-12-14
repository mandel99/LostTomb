#pragma once

#include <stdint.h>

typedef struct EditorPermissionRecord {
    uint8_t type;
    uint8_t enabled;
    uint8_t reserved02[22];
    uint8_t permissionStateEnabled;
    uint8_t reserved19[5];
    uint8_t primary[14];
    uint8_t reserved2c[7];
    uint8_t selectionMarker;
    uint8_t secondary[8];
    uint8_t reserved3c[2];
    uint8_t permissionState[36];
} EditorPermissionRecord;

enum EditorPermissionCompletion {
    PermissionCompletionNone,
    PermissionCompletionPrimary,
    PermissionCompletionSecondary
};

typedef struct EditorPermissionState {
    EditorPermissionRecord *records; /* 0x0077F748, 98-byte empire object rows */
    int32_t currentRecord;            /* 0x0077591C */
    int32_t buttonParameter;          /* 0x00D3B198 */
    const int32_t *buildingKindByButton; /* 0x005CF58C */
    uint16_t *allowedBuildings;       /* 0x00784CE0 */
    int32_t *selectedSlot;            /* 0x00605990 */
    uint32_t *previousChoice;         /* 0x00605794 */
    int32_t *selectionMode;           /* 0x005D2A2C */
    int32_t *selectItems;             /* 0x006057F4 */
    uint8_t *redrawRequested;         /* 0x00E38DCA */
} EditorPermissionState;

typedef struct EditorPermissionOperations {
    void *userData;
    void (*openList)(void *userData, int32_t x, int32_t y,
        int32_t count, int32_t languageGroup, uint8_t *target,
        enum EditorPermissionCompletion completion, int32_t rows); /* 0x00403C00 */
    int32_t (*hasSpecialAssignment)(void *userData,
        int32_t record, int32_t kind); /* 0x00444A00 */
    int32_t (*findPrimaryAssignment)(void *userData,
        int32_t record, int32_t kind); /* 0x00443040 */
    int32_t (*findSecondaryAssignment)(void *userData,
        int32_t record, int32_t kind); /* 0x00443000 */
    int32_t (*requirementAvailable)(void *userData,
        int32_t requirement); /* 0x00442870 */
    void (*showPopup)(void *userData, int32_t message); /* 0x004264D0 */
} EditorPermissionOperations;

/* Complete typed translations of native 0x00408610, 0x00408840 and
   0x00408920. */
void EditorOpenRestrictedPrimaryPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations);
void EditorOpenPrimaryPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations);
void EditorOpenSecondaryPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations);

/* Complete typed translations of native 0x00444A40, 0x00408710,
   0x00408820 and 0x00408830. */
void EditorPermissionSet(EditorPermissionState *state,
    int32_t record, int32_t kind, int32_t value);
void EditorPermissionUpdate(EditorPermissionState *state,
    const EditorPermissionOperations *operations,
    int32_t secondary);
void EditorPrimaryPermissionSelected(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations);
void EditorSecondaryPermissionSelected(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations);

/* Complete typed translation of native 0x00408CE0. */
void EditorToggleBuildingPermission(
    EditorPermissionState *state,
    const EditorPermissionOperations *operations);
