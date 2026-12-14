#pragma once

#include "ui/BuildingInfoLive.h"

enum {
    InfoProgramGenericCount=68,
    InfoProgramActionCount=23,
    InfoProgramTutorialCount=15,
    InfoProgramLimitCount=60,
    InfoProgramImageSeedCount=17
};

/* Exact Native28-byte evidence view, not the normalized C input record.
 * Function addresses remain tokens and are never cast to function pointers. */
typedef struct InfoNativeGenericButton {
    MenuRect bounds;
    uint32_t leftToken,rightToken;
    uint8_t reserved10,activated,reserved12,trigger;
    int32_t primaryParameter,secondaryParameter;
} InfoNativeGenericButton;

typedef struct InfoProgramGenericRow {
    uint32_t nativeAddress;
    int32_t count,firstRecord;
    const InfoNativeGenericButton *nativeRecords;
    const MenuRect *rectangles;
} InfoProgramGenericRow;

typedef struct InfoProgramImageSeed {
    uint32_t nativeAddress;
    int32_t count;
    int16_t trailingTrigger; /* real WORD at base+count*36+8 */
    const ImageButtonRecord *records;
} InfoProgramImageSeed;

typedef struct InfoProgramSquareSeed {
    uint32_t nativeAddress;
    SquareButtonRecord record;
} InfoProgramSquareSeed;

/* Immutable sidecars preserve the pinned records, dense geometry and tokens
 * needed by host action wiring. Image seed0=helpClose,1=limits,2..16=tutorial.
 * Square seed0=scrollDown,1=scrollUp. Native tutorial addresses are labels;
 * the actual UI pointers are relocated to owned records by bind(). */
extern const InfoNativeGenericButton
    infoProgramNativeGeneric[InfoProgramGenericCount];
extern const MenuRect
    infoProgramRectangles[InfoProgramGenericCount];
extern const InfoProgramGenericRow
    infoProgramGenericRows[InfoRowCount];
extern const InfoProgramImageSeed
    infoProgramImageSeeds[InfoProgramImageSeedCount];
extern const InfoProgramSquareSeed infoProgramSquareSeeds[2];
extern const uint32_t
    infoProgramTutorialAddresses[InfoProgramTutorialCount];
extern const uint32_t infoProgramActionTokens[InfoProgramActionCount];

/* Required resolver for all23 nonzero tokens, including image/square actions.
 * Return a genuine C adapter with the original effects. NULL rejects init.
 * The callback is an action resolver, not native-address execution/emulation.
 * Host image/square dispatch may use action() after publishing actual Native
 * primary/secondary parameters, and pass the genuine shared action context. */
typedef GenericButtonAction (*InfoProgramActionResolver)(
    void *userData,uint32_t nativeToken);

/* Borrow these real host/program-owned objects. No PE-zero snapshot replaces
 * an SG3 load, sound-bank initializer, input clock, scenario tutorial state or
 * phrase producer. soundChannels points at the first roam DWORD (F5467C),
 * within the same initialized237x20-byte F54670 bank used by sound providers.
 * textWidth aliases the real bitmap cursor E20778. The common bridge must
 * publish both input parameters to D3B198/D3B194 before invoking actions. */
typedef struct InfoProgramBorrowed {
    const int32_t *displayMode;
    int32_t *focusPrimary,*focusSecondary,*focusBuilding;
    int32_t *buttonParameter,*buttonSecondaryParameter,*textWidth;
    const int32_t *resourceImages,*panelButtonImages;
    const int32_t *fontBlack,*fontGreen,*fontWhite,*fontRed,*fontTitle;
    const uint8_t *tutorialFlags,*phraseCounts;
    const int32_t *soundChannels,*soundVolume;
    const uint8_t *soundEnabled;
    SquareButtonInputState *squareInput;
    ImageButtonInputState *imageInput;
    ButtonHitState *imageFocus;
    GenericButtonInputState *genericInput;
    GenericButtonFocusState *genericFocus;
    ButtonLayoutState *buttonLayout;
    const ButtonLayoutOperations *buttonLayoutOperations;
} InfoProgramBorrowed;

enum InfoProgramSupport {
    InfoProgramReady,
    InfoProgramMissingContext,
    InfoProgramNotInitialized,
    InfoProgramMissingResolver,
    InfoProgramMissingAction,
    InfoProgramMissingBorrowedData,
    InfoProgramStateMismatch
};

typedef struct InfoProgramResult {
    enum InfoProgramSupport support;
    uint32_t nativeToken;
    const char *field;
} InfoProgramResult;

/* Zero-initialize once before the first initialize_once(). Keep this object
 * at a stable address while bound. Subsequent initialize_once()/bind() calls
 * preserve every mutable button byte, activation/countdown and input state.
 * Native NULL callbacks exist only in six zero/trigger0 policy padding slots;
 * they stay NULL. They never receive invented actions. */
typedef struct BuildingInfoProgramData {
    uint32_t initialized;
    GenericButtonAction actions[InfoProgramActionCount];
    GenericButton generic[InfoProgramGenericCount];
    ImageButtonRecord helpClose[2];
    ImageButtonRecord limits[InfoProgramLimitCount];
    ImageButtonRecord tutorials[InfoProgramTutorialCount];
    BuildingInfoLiveImageRow tutorialRows[InfoProgramTutorialCount];
    SquareButtonRecord scrollDown,scrollUp;
    InfoProgramBorrowed borrowed;
    BuildingInfoLiveContext *ui;
} BuildingInfoProgramData;

InfoProgramResult BuildingInfoProgramDataInitializeOnce(
    BuildingInfoProgramData *,InfoProgramActionResolver,void *userData);
InfoProgramResult BuildingInfoProgramDataSupport(
    const BuildingInfoProgramData *);
InfoProgramResult BuildingInfoProgramDataBind(
    BuildingInfoProgramData *,BuildingInfoLiveContext *,
    const InfoProgramBorrowed *);
GenericButtonAction BuildingInfoProgramDataAction(
    const BuildingInfoProgramData *,uint32_t nativeToken);
