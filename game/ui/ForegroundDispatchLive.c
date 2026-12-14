#include "ui/ForegroundDispatchLive.h"
#include "runtime/DisplayModeIds.h"
#include "scenario/PlayerRecord.h"
#include "ui/WindowIds.h"
#include "core/IntegerClamp.h"
#include "core/StaticObjects.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "building/BuildingTypeIds.h"
#include "ui/BuildingInfoLive.h"
#include "ui/AdvisorIds.h"
static int32_t Add(int32_t x,int32_t y){return (int32_t)((uint32_t)x+(uint32_t)y);}
static int32_t Mul16(int32_t x){return (int32_t)((uint32_t)x*16u);}
static int16_t TradeOrder(const ForegroundDispatchLiveState *c){
    return ((const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer)->tradeStatus[*c->tradeResource];
}
#define X (*c->g->originX)
#define Y (*c->g->originY)
#define PX (*c->g->panelX)
#define PY (*c->g->panelY)
#define ScreenW (*c->g->screenWidth)
#define H (*c->g->screenHeight)
#define Redraw (*c->uiRedraw)
#define IMG(x,y,table,n) o->imageButtons(u,(x),(y),c->table,(n))
#define ARR(x,y,table,n) o->squareButtons(u,(x),(y),c->table,(n))
void ForegroundDispatchLive(const ForegroundDispatchLiveState *c){
    const ForegroundDispatchOperations *o=c->ops; void *u=o->user;
    int32_t count,x,y,focus;
    switch(*c->window){
    case WindowFrontMenu:
        if(*c->digitalOk && !o->streamIsPlaying(u,0) && *c->musicEnabled) o->streamPlay(u,c->setupMusic,0,0);
        ActorWalkingNoOperation();o->frontMenuDraw(u);break;
    case WindowCampaignMenu:
        o->campaignMenuDraw(u);count=o->campaignMenuImageButtonCount(u);if(count){Redraw=1;IMG(X,Y,missionButtons,count);}break;
    case WindowPopup:o->popupMessageDrawForeground(u);break;
    case WindowCity:
        if(!*c->editorActive){
            o->cityRenderCurrentView(u);o->sidebarDrawButtons(u);o->sidebarDrawCaption(u,0,Add(*c->cityViewWidth,11));o->sidebarDrawMinimap(u,0);o->cityDrawMissionStatus(u);
            o->placementCostDraw(u);o->debugCityDraw(u);o->debugEvolutionDraw(u);o->debugBuildingDraw(u);o->debugWalkerDraw(u);o->cityMessageQueueProcess(u);o->windowsDebugFrameUpdate(u);
        }else{
            if(!*c->editorPreview)o->cityRenderCurrentView(u);else{o->editorPreviewDraw(u);ARR(Add(X,12),Add(Y,40),previewArrows,2);}
            o->sidebarDrawMinimap(u,0);o->editorSidebarTextDraw(u);o->debugBuildingDraw(u);
        }break;
    case WindowCityTopMenu:o->cityRenderCurrentView(u);o->menuDropdownDraw(u);break;
    case WindowMessageList:o->messageListDrawMessages(u);break;
    case WindowCityBuildMenu:o->cityRenderCurrentView(u);o->cityBuildPopupDrawForeground(u);break;
    case WindowCityOverlayMenu:o->cityRenderCurrentView(u);o->cityOverlayMenuDraw(u);break;
    case WindowMessageDialog:o->messageDialogDraw(u);break;
    case WindowVideo:o->smackerVideoDraw(u,0);if(*c->dialogVideo)o->messageDialogDraw(u);break;
    case WindowVideoPlayer:if(*c->videoPlayer)o->videoBlit(u,*c->videoPlayer);break;
    case WindowTooltip:if(*c->tooltipWindow==WindowCity)o->cityRenderCurrentView(u);o->tooltipDrawComposedTextBox(u);break;
    case WindowBuildingInfo:
        Redraw=1;o->buildingInfoLiveDrawForeground(u);
        if(*c->ordersShown){
            int16_t type=c->buildings[*c->buildingId].buildingType;
            if(type==StorageYard||type==StorageYardUp)count=o->buildingOrderCount(u);
            else if(type==Bazaar||type==BazaarUp){count=0;for(int i=0;i<36;i++)if(NativeTypeIsSupported005013a0(c->orderTypes[i]))++count;}
            else count=*c->orderCount;
            y=count?Add(Mul16(Add(Int32DivideRoundUp((int32_t)((uint32_t)count*4),3),7)),-8):0x1b0;
            IMG(*c->buildingX,y,buildingButtons,2);
        }else{
            int32_t kind=*c->buildingKind;
            IMG(*c->buildingX,Add(Add(Mul16(*c->buildingHeight),*c->buildingY),-40),buildingButtons,2);
            if(kind!=BuildingInfoModeWarship&&kind!=BuildingInfoModeTransport&&*c->buildingKind==BuildingInfoModeBuilding)o->buildingInfoDrawAdvisorButtons(u);
        }break;
    case WindowCitySidebarSlide:o->citySidebarSlide(u);break;
    case WindowDisplayOptions:o->displayOptionsDraw(u);break;
    case WindowGameOptions:o->gameOptionsDraw(u);break;
    case WindowDifficultyOptions:o->difficultyOptionsDraw(u);break;
    case WindowSoundOptions:o->soundOptionsDraw(u);if(*c->soundAnimation>20)ARR(Add(X,208),Add(Y,60),soundArrows,8);break;
    case WindowSpeedOptions:o->speedOptionsDraw(u);if(*c->speedAnimation>20)ARR(Add(X,128),Add(Y,40),speedArrows,4);break;
    case WindowFileDialog:o->fileDialogDraw(u);break;
    case WindowMapFileDialog:o->mapFileDialogDraw(u);break;
    case WindowEditorStartYear:o->editorStartYearDraw(u);break;
    case WindowEditorFlood:o->editorFloodDraw(u);break;
    case WindowEditorEvent:o->eventEditorDraw(u);break;
    case WindowEditorAllowedBuildings:o->editorAllowedBuildingsDraw(u);break;
    case WindowEditorEventList:o->editorEventListDraw(u);break;
    case WindowEditorGods:o->editorGodsWindowDraw(u);break;
    case WindowEditorMonuments:o->editorMonumentsDraw(u);break;
    case WindowEditorWinCriteria:o->editorWinCriteriaDraw(u);break;
    case WindowEditorSettings:o->editorSettingsDraw(u);break;
    case WindowEditorTradeAmounts:o->editorTradeAmountsDraw(u);break;
    case WindowEditorTradePrices:o->editorTradePricesDraw(u);break;
    case WindowWorldMap:
        Redraw=1;o->empireMapDraw(u);o->empireBackgroundDraw(u);o->empireWindowDrawCityName(u);
        IMG(20,Add(H,-44),empireHelp,1);IMG(Add(ScreenW,-44),Add(H,-44),empireExit,1);IMG(24,Add(H,-110),empireAdvisors,1);break;
    case WindowEditorEmpireMap:
        o->empireMapDraw(u);o->empireWindowDrawCityName(u);o->empireEditorModeDraw(u);o->empireEditorInfoDraw(u);ActorWalkingNoOperation();
        if((*c->empireMode==1&&!*c->empireObjectMode)||(*c->empireMode==2&&!c->empireObjects[*c->empireSelected].kind))ARR(223,Add(H,-114),empireArrows,5);
        break;
    case WindowTradeRouteOpened:Redraw=1;IMG(X,Y,cityIntro,2);break;
    case WindowNumericInput:o->numericInputDraw(u,*c->numericX,*c->numericY);break;
    case WindowSelectList:case WindowSelectListAlt:o->selectListDraw(u,*c->listX,*c->listY,*c->listRows);break;
    case WindowAdvisors:
        Redraw=1;o->advisorsDraw(u);IMG(PX,Add(PY,Mul16(Add(*c->g->panelHeight,-2))),advisorHelp,1);
        switch(*c->advisor){
        case AdvisorLabor:ARR(PX,PY,laborArrows,2);o->laborAdvisorDrawCategories(u);break;
        case AdvisorMilitary:o->militaryAdvisorDrawForeground(u);break;case AdvisorNavy:o->navyAdvisorDrawForeground(u);break;case AdvisorPolitical:o->advisorFourDraw(u);break;
        case AdvisorRatings:o->tabStripDrawAll(u);break;case AdvisorTrade:o->resourceOverviewDraw(u);break;case AdvisorPopulation:o->advisorSevenDraw(u);break;
        case AdvisorReligion:o->advisorElevenDraw(u);break;case AdvisorFinance:ARR(PX,PY,advisorTwelveArrows,2);break;
        case AdvisorMonuments:o->provisionDraw(u);break;default:break;
        }break;
    case WindowResourceSettings:
        Redraw=1;o->resourceSettingsDraw(u,0);IMG(PX,PY,resourceButtons,2);
        if(TradeOrder(c)==2)ARR(PX,PY,exportArrows,2);
        if(TradeOrder(c)==1)ARR(PX,PY,importArrows,2);break;
    case WindowLaborPriority:o->laborPriorityPopupDrawFocus(u);break;
    case WindowFestival:Redraw=1;o->festivalDialogDraw(u);IMG(PX,PY,festivalButtons,4);break;
    case WindowHoldFestival:Redraw=1;o->festivalWindowDrawForeground(u);IMG(30,30,holdFestivalButtons,4);break;
    case WindowSalary:case WindowSalaryFromInfo:Redraw=1;o->salaryDraw(u);break;
    case WindowDonate:Redraw=1;o->donateDraw(u);ARR(PX,PY,donateArrows,2);break;
    case WindowGift:Redraw=1;o->giftDraw(u);break;
    case WindowBurialProvisions:Redraw=1;o->burialProvisionsDraw(u);break;
    case WindowMissionWon:o->victoryDialogDrawForeground(u);break;
    case WindowMissionEnd:if(*c->victoryState!=1)o->victoryDialogDrawForeground(u);break;
    case WindowMissionBriefing:case WindowMissionBriefingAlt:
        {uint8_t window=*c->window;Redraw=1;o->missionBriefingDrawScroll(u);
        IMG(Add(*c->briefingX,564),Add(*c->briefingY,410),acceptButton,1);
        IMG(Add(*c->briefingX,110),Add(*c->briefingY,416),difficultyButtons,2);
        if(window==WindowMissionBriefing&&o->campaignHasChoices(u))IMG(Add(*c->briefingX,10),Add(*c->briefingY,412),backButton,1);}break;
    case WindowMissionChoice:Redraw=1;if(*c->missionChoice)IMG(Add(*c->briefingX,580),Add(*c->briefingY,410),acceptButton,1);o->missionChoiceDrawMarkers(u);break;
    case WindowMapSelection:
        Redraw=1;count=o->mapSelectionImageButtonCount(u);{ImageButtonRecord *b=o->mapSelectionRowButtons(u);o->imageButtons(u,X,Y,b,count);}
        if(o->mapSelectionDifficultyButtonsVisible(u)){ImageButtonRecord *b=o->mapSelectionImageButtons(u);o->imageButtons(u,X,Y,b,2);}o->mapSelectionDrawList(u);break;
    case WindowPlayerSelection:Redraw=1;count=o->playerSelectionImageButtonCount(u);IMG(X,Y,playerButtons,count);o->playerSelectionDrawForeground(u);break;
    case WindowMainMenu:o->mainMenuDrawForeground(u);break;
    case WindowDisplayConfirm:o->displayConfirmDraw(u);break;
    case WindowNameInput:
        Redraw=1;o->nameInputDraw(u);IMG(Add(X,464),Add(Y,249),acceptButton,1);
        focus=o->getButtonFocus(u,Add(X,352),Add(Y,246),c->nameButton,1,X,Y);
        focus=o->layoutButtons(u,Add(X,352),Add(Y,246),c->nameButton,1,focus);*c->g->focus=focus;
        if(o->handleButtonMouse(u,Add(X,352),Add(Y,246),c->nameButton,1))return;
        if(*c->rightReleased){*c->rightReleased=0;o->frontMenuOpenPlayerSelection(u);return;}break;
    case WindowNameList:
        if(*c->displayMode==DisplayMode640x480){x=110;y=30;}else if(*c->displayMode==DisplayMode800x600){x=190;y=90;}else{x=302;y=174;}
        focus=o->getButtonFocus(u,x,y,c->nameListButtons,43,X,Y);focus=o->layoutButtons(u,x,y,c->nameListButtons,43,focus);*c->g->focus=focus;
        if(o->handleButtonMouse(u,x,y,c->nameListButtons,43))return;o->nameListDraw(u);break;
    case WindowLegionCommand:case WindowFortLegionCommand:case WindowTransportCommand:case WindowWarshipCommand:o->cityRenderCurrentView(u);o->sidebarDrawMinimap(u,0);o->cityDrawMissionStatus(u);break;
    case WindowHighScores:o->highScoresDrawBackground(u);IMG(X,Y,highScores,2);break;
    case WindowCheatInput:o->cheatInputDraw(u);break;
    default:break;
    }
    Redraw=0;if(*c->fastForwardNote)o->fastForwardNoteDraw(u);ActorWalkingNoOperation();
}
#undef X
#undef Y
#undef PX
#undef PY
#undef ScreenW
#undef H
#undef Redraw
#undef IMG
#undef ARR
