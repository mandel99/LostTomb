#include "runtime/ScreenBackgroundDispatch.h"
#include "ui/WindowIds.h"

enum {
    ScreenFrontMenu = 0x00,
    ScreenCity = 0x01,
    ScreenTopMenu = 0x03,
    ScreenIntermezzo = 0x04,
    ScreenMessageDialog = 0x05,
    ScreenBuildMenu = 0x06,
    ScreenAdvisors = 0x07,
    ScreenOverlayMenu = 0x08,
    ScreenBuildingInfo = 0x09,
    ScreenFileDialog = 0x0d,
    ScreenSelectList = 0x0f,
    ScreenMapFileDialog = 0x10,
    ScreenMessageList = 0x11,
    ScreenEmpire = 0x14,
    ScreenEditorEmpire = 0x15,
    ScreenEditorStartYear = 0x16,
    ScreenMissionSelection = 0x17,
    ScreenEditorEvent = 0x18,
    ScreenEditorFlood = 0x19,
    ScreenEditorAllowedBuildings = 0x1b,
    ScreenEditorWinCriteria = 0x1c,
    ScreenCityLegionSelected = 0x1e,
    ScreenCityTransportSelected = 0x1f,
    ScreenCityWarshipSelected = 0x20,
    ScreenEditorSettings = 0x25,
    ScreenEditorEventList = 0x27,
    ScreenResourceSettings = 0x28,
    ScreenLaborPriority = 0x2a,
    ScreenFestivalDialog = 0x2b,
    ScreenSetSalary = 0x2c,
    ScreenDonateToCity = 0x2d,
    ScreenSendGift = 0x2e,
    ScreenPlayerSelection = 0x2f,
    ScreenMainMenu = 0x30,
    ScreenMissionEnd = 0x33,
    ScreenMissionChoice = 0x34,
    ScreenBriefing = 0x35,
    ScreenNameInput = 0x36,
    ScreenEndPicture1 = 0x37,
    ScreenEndPicture2 = 0x38,
    ScreenEndPicture3 = 0x39,
    ScreenEndPictureFinal = 0x3a,
    ScreenBriefing2 = 0x3b,
    ScreenLogo = 0x3c,
    ScreenMapSelection = 0x3d,
    ScreenDisplayModeConfirmation = 0x3e,
    ScreenPopupDialog = 0x3f,
    ScreenVictory = 0x43,
    ScreenEditorGods = 0x46,
    ScreenCityLegionOrder = 0x49,
    ScreenEditorMonuments = 0x4b,
    ScreenBurialProvisions = 0x4c,
    ScreenSetSalaryPanel = 0x4d,
    ScreenAdvisorComment = 0x4f,
    ScreenAdvisorText = 0x50,
    ScreenNameList = 0x51,
    ScreenHoldFestival = 0x52,
    ScreenHighScores = 0x53,
    ScreenLoading = 0x57
};

static void DrawAction(
    const ScreenBackgroundDispatchContext *context,
    ScreenBackgroundAction action)
{
    context->operations->drawAction(context->operations->userData, action);
}

void ScreenBackgroundDispatch(
    const ScreenBackgroundDispatchContext *context,
    int32_t forceRedraw)
{
    uint32_t windowId;

    if (forceRedraw == 0) {
        if (*context->redrawRequested == 0) {
            return;
        }
    } else {
        *context->redrawRequested = 1;
    }

    windowId = context->tooltipWindowOverrideId;
    if (context->tooltipWindowOverrideActive == 0) {
        windowId = context->currentWindowId;
    }

    switch (windowId) {
    case ScreenFrontMenu:
        TitleMenuBackgroundDraw(context->titleMenuBackground, 0);
        break;
    case ScreenCity:
    case ScreenTopMenu:
    case ScreenEditorStartYear:
    case ScreenEditorEvent:
    case ScreenEditorFlood:
    case ScreenEditorAllowedBuildings:
    case ScreenEditorWinCriteria:
    case ScreenCityLegionSelected:
    case ScreenCityTransportSelected:
    case ScreenCityWarshipSelected:
    case ScreenEditorSettings:
    case ScreenEditorEventList:
    case ScreenEditorGods:
    case ScreenCityLegionOrder:
    case ScreenEditorMonuments:
        DrawAction(context, ScreenBackgroundSidebar);
        break;
    case ScreenIntermezzo:
        DrawAction(context, ScreenBackgroundIntermezzo);
        break;
    case ScreenMessageDialog:
        DrawAction(context, ScreenBackgroundMessageDialog);
        break;
    case ScreenBuildMenu:
        DrawAction(context, ScreenBackgroundBuildMenu);
        break;
    case ScreenAdvisors:
        DrawAction(context, ScreenBackgroundAdvisors);
        break;
    case ScreenOverlayMenu:
        DrawAction(context, ScreenBackgroundOverlayMenu);
        break;
    case ScreenBuildingInfo:
        DrawAction(context, ScreenBackgroundSidebar);
        DrawAction(context, ScreenBackgroundBuildingInfo);
        break;
    case ScreenFileDialog:
        DrawAction(context, ScreenBackgroundFileDialog);
        break;
    case ScreenSelectList:
        context->operations->drawSelectList(
            context->operations->userData, context->selectListX,
            context->selectListY, context->selectListRows);
        break;
    case ScreenMapFileDialog:
        DrawAction(context, ScreenBackgroundMapFileDialog);
        break;
    case ScreenMessageList:
        DrawAction(context, ScreenBackgroundSidebar);
        DrawAction(context, ScreenBackgroundMessageList);
        break;
    case ScreenEmpire:
        DrawAction(context, ScreenBackgroundEmpire);
        break;
    case ScreenEditorEmpire:
        DrawAction(context, ScreenBackgroundEditorEmpire);
        break;
    case ScreenMissionSelection:
        DrawAction(context, ScreenBackgroundMissionSelection);
        break;
    case WindowTooltip:
        DrawAction(context, ScreenBackgroundTooltip);
        break;
    case WindowTradeRouteOpened:
        DrawAction(context, ScreenBackgroundCityIntro);
        break;
    case ScreenResourceSettings:
        DrawAction(context, ScreenBackgroundAdvisor);
        DrawAction(context, ScreenBackgroundAdvisorTrade);
        DrawAction(context, ScreenForegroundAdvisorTrade);
        context->operations->setInitialDispatchTraining(
            context->operations->userData, 1);
        break;
    case ScreenLaborPriority:
        DrawAction(context, ScreenBackgroundAdvisor);
        DrawAction(context, ScreenBackgroundAdvisorLabor);
        DrawAction(context, ScreenForegroundAdvisorLabor);
        DrawAction(context, ScreenBackgroundLaborPriority);
        break;
    case ScreenFestivalDialog:
        DrawAction(context, ScreenBackgroundAdvisor);
        DrawAction(context, ScreenBackgroundFestivalDialog);
        break;
    case ScreenSetSalary:
        DrawAction(context, ScreenBackgroundAdvisor);
        /* Native 004D7355 runs on into window 0x4D's call at 004D735A. */
    case ScreenSetSalaryPanel:
        DrawAction(context, ScreenBackgroundSetSalary);
        break;
    case ScreenDonateToCity:
        DrawAction(context, ScreenBackgroundAdvisor);
        DrawAction(context, ScreenBackgroundDonateToCity);
        break;
    case ScreenSendGift:
        DrawAction(context, ScreenBackgroundAdvisor);
        DrawAction(context, ScreenBackgroundSendGift);
        break;
    case ScreenPlayerSelection:
        DrawAction(context, ScreenBackgroundPlayerSelection);
        break;
    case ScreenMainMenu:
        DrawAction(context, ScreenBackgroundMainMenu);
        break;
    case ScreenMissionEnd:
        DrawAction(context, ScreenBackgroundVictory);
        break;
    case ScreenMissionChoice:
        DrawAction(context, ScreenBackgroundMissionChoice);
        break;
    case ScreenBriefing:
    case ScreenBriefing2:
        DrawAction(context, ScreenBackgroundBriefing);
        break;
    case ScreenNameInput:
        DrawAction(context, ScreenBackgroundNameInput);
        break;
    case ScreenEndPicture1:
        DrawAction(context, ScreenBackgroundEndPicture1);
        break;
    case ScreenEndPicture2:
        DrawAction(context, ScreenBackgroundEndPicture2);
        break;
    case ScreenEndPicture3:
        DrawAction(context, ScreenBackgroundEndPicture3);
        break;
    case ScreenEndPictureFinal:
        DrawAction(context, ScreenBackgroundEndPictureFinal);
        break;
    case ScreenLogo:
        LogoWindowDraw(context->logoScreen);
        break;
    case ScreenMapSelection:
        DrawAction(context, ScreenBackgroundMapSelection);
        break;
    case ScreenDisplayModeConfirmation:
        DrawAction(context,
            ScreenBackgroundDisplayModeConfirmation);
        break;
    case ScreenPopupDialog:
        DrawAction(context, ScreenBackgroundPopupDialog);
        break;
    case ScreenVictory:
        DrawAction(context, ScreenBackgroundVictoryDialog);
        break;
    case ScreenBurialProvisions:
        DrawAction(context, ScreenBackgroundAdvisor);
        DrawAction(context, ScreenBackgroundBurialProvisions);
        break;
    case ScreenAdvisorComment:
        DrawAction(context, ScreenBackgroundAdvisorComment);
        break;
    case ScreenAdvisorText:
        DrawAction(context, ScreenBackgroundAdvisorText);
        break;
    case ScreenNameList:
        DrawAction(context, ScreenBackgroundNameList);
        break;
    case ScreenHoldFestival:
        DrawAction(context, ScreenBackgroundHoldFestival);
        break;
    case ScreenHighScores:
        DrawAction(context, ScreenBackgroundHighScores);
        break;
    case ScreenLoading:
        DrawAction(context, ScreenBackgroundLoading);
        break;
    default:
        break;
    }

    *context->redrawRequested = 0;
}
