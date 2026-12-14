#pragma once

#include "ui/CityIngameDispatch.h"

typedef GenericButtonAction (*CityInputActionResolver)(
    void *userData,uint32_t token);

typedef enum CityInputProgramStatus {
    CityInputProgramReady,
    CityInputProgramMissingAction
} CityInputProgramStatus;

typedef struct CityInputProgramData {
    ImageButtonRecord compass[1];
    int16_t compassTrailing; /* native 5C79DA: trigger after the compass record */
    ImageButtonRecord expandedExtra[2];
    ImageButtonRecord collapsedExpand[1];
    ImageButtonRecord expandedBuild[16];
    ImageButtonRecord collapsedBuild[12];
    ImageButtonRecord expandedTop[2];
    ImageButtonRecord editorFull[15];
    GenericButton problem[1];
    int16_t expandedExtraTrailing,collapsedExpandTrailing;
    int16_t expandedBuildTrailing,collapsedBuildTrailing;
    int16_t expandedTopTrailing;
    int16_t editorFullTrailing,editorPreviewTrailing;
    uint8_t initialized;
} CityInputProgramData;

/* Exact mutable copies of Native5C7300..5C79EB and generic row5C6CB8.
 * Callback DWORDs remain dispatch tokens; only the generic row is converted
 * to typed callbacks through the supplied complete-action resolver. */
CityInputProgramStatus CityInputProgramDataInitializeOnce(
    CityInputProgramData *,CityInputActionResolver,void *userData);
void CityInputProgramDataBindTables(CityInputProgramData *,
    CityIngameButtonTables *);
