#pragma once

#include "ui/CityInputProgramData.h"
#include "ui/CityPendingActions.h"
#include "ui/CityUndoLive.h"
#include "ui/AdvisorOpen.h"
#include "ui/EditorCityRouteActionsLive.h"
#include "ui/SmallButtonCallbacks.h"
#include "runtime/CityRotation.h"
#include "ui/EditorCityTools.h"

typedef enum CityInputActionSupport {
    CityInputActionReady,
    CityInputActionMissingContext,
    CityInputActionUnknownToken
} CityInputActionSupport;

typedef struct CityInputActionProviders {
    const CityBuildSelectionContext *build;
    const CitySidebarActionContext *sidebar;
    const CityUndoLiveContext *undo;
    const CityPendingMessageContext *pendingMessages;
    const CityMessageQueueContext *messageHelp;
    const AdvisorOpenContext *advisor;
    const EditorCityRouteLiveContext *editorRoute;
    const EditorCityToolsContext *editorTools;
    CityRotationContext *rotation;
    SmallButtonState *timer;
    uint32_t *buttonParameter,*buttonSecondaryParameter;
    ImageButtonInputState *imageInput;
    GenericButtonInputState *genericInput;
} CityInputActionProviders;

typedef struct CityInputActionBindings {
    CityInputActionProviders providers;
    CityInputActionSupport lastSupport;
    uint32_t lastToken;
} CityInputActionBindings;

CityInputActionSupport CityInputActionBindingsBind(
    CityInputActionBindings *,const CityInputActionProviders *);
GenericButtonAction CityInputActionBindingsResolveCompiled(
    void *userData,uint32_t token);
void CityInputActionBindingsImageDispatch(void *userData,uint32_t token);
