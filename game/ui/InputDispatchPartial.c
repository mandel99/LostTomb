#include "ui/InputDispatchPartial.h"
#include "ui/MenuModeIds.h"
#include "ui/WindowIds.h"
#include "scenario/PlayerRecord.h"
#include "commerce/EmpireQueries.h"
#include <math.h>
#include <stddef.h>
#include "ui/AdvisorIds.h"
/* All integer coordinates wrap at 32 bits. No original absolute addresses
   are dereferenced; table pointers are relocated by the integration layer. */
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void Go(const InputDispatchPartialContext *c,uint8_t next){*c->window=next;*c->redraw=1;}
static int32_t Coord(const int32_t *p,int32_t d){return p?Add(*p,d):d;}
static int32_t GenericTo(int32_t *focusOut,const InputDispatchPartialContext *c,GenericButton *t,int32_t count,const int32_t *countLive,const int32_t *x,const int32_t *y,int32_t dx,int32_t dy){
    const InputDispatchOps *o=c->ops;void *u=o->user;
    int32_t hit=o->focus(u,Coord(x,dx),Coord(y,dy),t,countLive?Add(*countLive,count):count,*c->originX,*c->originY);
    int32_t f=o->layout(u,Coord(x,dx),Coord(y,dy),t,countLive?Add(*countLive,count):count,hit);
    *focusOut=f;
    return o->buttons(u,Coord(x,dx),Coord(y,dy),t,countLive?Add(*countLive,count):count);
}
static int32_t Generic(const InputDispatchPartialContext *c,GenericButton *t,int32_t count,const int32_t *countLive,const int32_t *x,const int32_t *y,int32_t dx,int32_t dy){
    return GenericTo(c->focusId,c,t,count,countLive,x,y,dx,dy);
}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static CityRecord *Player(const InputDispatchPartialContext *c){
    return c->players+*c->currentPlayer;
}
static int32_t ImageTipInput(const InputDispatchPartialContext *c,ImageButtonRecord *t,int n,int tip,const int32_t *x,const int32_t *y,int dx,int dy){
    const InputDispatchOps *o=c->ops;void *u=o->user;
    o->imageTip(u,Coord(x,dx),Coord(y,dy),t,n,tip);
    return o->imageButtons(u,Coord(x,dx),Coord(y,dy),t,n);
}
#include "RouteDispatch.inc"
typedef struct GenericBranch {uint8_t window,count,rightFlag,back,panel;int16_t dx,dy;} GenericBranch;
/* Flag 7 and flag 8 are distinct native input bytes; do not merge. */
static const GenericBranch simple[]={
 {0x00,5,0,0,0,0,0},{0x0a,5,8,1,0,0,0},{0x56,14,8,1,0,0,0},
 {0x16,2,7,0x25,0,160,44},{0x19,3,7,1,0,0,80},
 {0x1b,47,7,1,0,16,32},{0x46,20,7,1,0,0,0},{0x4b,19,7,0x1c,0,0,0},
 {0x1c,18,7,1,0,16,32},{0x25,12,7,1,0,12,12},{0x24,16,7,0x15,0,16,32},
 {0x4e,69,7,0x15,0,16,0},{0x2c,12,8,7,1,0,0},{0x4d,12,8,9,1,0,0},
 {0x2e,5,8,7,1,0,0}
};
static const GenericBranch *FindSimple(uint8_t w){for(unsigned i=0;i<sizeof simple/sizeof simple[0];++i)if(simple[i].window==w)return &simple[i];return 0;}
bool InputDispatchPartialSupports(uint8_t w){
 if(FindSimple(w))return true;
 switch(w){case WindowEditorEmpireMap:case WindowCity:case WindowAdvisors:case WindowCityOverlayMenu:case WindowNumericInput:case WindowSelectList:case WindowSelectListAlt:case WindowTradeRouteOpened:case WindowMissionEnd:case WindowMapSelection:case WindowSummaryAdvice:case WindowResourceSettings:case WindowWorldMap:case WindowCitySidebarSlide:case WindowCityTopMenu:case WindowTimedTransition:case WindowMessageDialog:case WindowCityBuildMenu:case WindowBuildingInfo:case WindowSoundOptions:case WindowSpeedOptions:case WindowMessageList:case WindowCityAlternate:case WindowVideo:case WindowCampaignMenu:case WindowEditorEvent:case WindowEndPicture1:case WindowEndPicture2:case WindowEndPicture3:case WindowEndNotice:case WindowLogoScreen:case WindowPopup:case WindowIntroVideo:case WindowCreditsVideo:case WindowCampaignTransition:case WindowMissionWon:case WindowLogoVideo:case WindowDifficultyOptions:case WindowEditorEmpireWarning:case WindowVideoPlayer:case WindowGodHelp:case WindowNameList:case WindowHighScores:case WindowModalMessageBox:case WindowCheatInput:case WindowFileDialog:case WindowMapFileDialog:case WindowEditorEventList:case WindowLaborPriority:case WindowFestival:case WindowHoldFestival:case WindowDonate:case WindowBurialProvisions:case WindowPlayerSelection:case WindowMainMenu:case WindowDisplayConfirm:case WindowNameInput:case WindowMissionChoice:case WindowMissionBriefing:case WindowMissionBriefingAlt:case WindowLegionCommand:case WindowFortLegionCommand:case WindowTransportCommand:case WindowWarshipCommand:return true;default:return false;}
}
bool InputDispatchPartial(const InputDispatchPartialContext *c){
 uint8_t w=*c->window;
 const InputDispatchOps *o=c->ops;void *u=o->user;
 /* 004D8310..004D8364: read these three inputs before clearing scratch. */
 int32_t pending=*c->pendingMode,x=*c->mouseX,y=*c->mouseY;
 *c->inputScratch=0;*c->hoverLast=0;*c->hoverMiddle=0;*c->hoverHeader=0;
 *c->hitX=x;*c->hitY=y;
 if(pending==2){*c->pendingMode=0;*c->redraw=1;}
 const GenericBranch *b=FindSimple(w);
 if(b){if((b->rightFlag==7&&*c->rightButtonPressed)||(b->rightFlag==8&&*c->rightButtonReleased))Go(c,b->back);else (void)Generic(c,c->generic[w],b->count,0,b->panel?c->panelX:c->originX,b->panel?c->panelY:c->originY,b->dx,b->dy);return true;}
 switch(w){
 case WindowCampaignMenu:{int32_t n=o->campaignCount(u);if(n>0&&o->imageButtons(u,*c->originX,*c->originY,c->campaignImages,n))break;
  if(!Generic(c,c->generic[w],11,0,c->originX,c->originY,0,0)&&*c->rightButtonReleased&&(*c->campaignGateA==1||!*c->campaignGateB))o->showMainMenu(u);break;}
 case WindowTimedTransition:TimedWindowTransitionDispatch(c->timed);break;
 case WindowPopup:PopupMessageHandleInput(c->popup,c->popupOps);break;
 case WindowIntroVideo:case WindowCreditsVideo:case WindowLogoVideo:{*c->videoSystemState=2;o->clearVideoBuffer(u);
  int32_t dx=w==WindowCreditsVideo?640:500,dy=w==WindowCreditsVideo?480:292;
  (void)SmackerWindowVideoStart(c->smacker,w==WindowCreditsVideo?c->credits:w==WindowIntroVideo?c->intro:c->logo,Add(*c->width,-dx)/2,Add(*c->height,-dy)/2,1,w==WindowCreditsVideo?WindowLogoScreen:w==WindowIntroVideo?WindowCreditsVideo:WindowIntroVideo,c->smackerOpen);break;}
 case WindowCampaignTransition:*c->transitionReset=0;o->prepareCampaignTransition(u);TimedWindowTransitionStart(c->timedStart,2,WindowMissionEnd,1000);break;
 case WindowMissionWon:{int n=(*c->campaignOption>=2||*c->campaignBlock!=0||*c->campaignExtra!=0)?3:1;
  (void)Generic(c,c->generic[w],n,0,c->campaignX,c->campaignY,0,0);break;}
 case WindowCityAlternate:if(*c->editorMode!=EditorModeMapEditor&&!*c->sidebarMode)(void)o->buttons(u,*c->sidebarX,24,c->sidebarButton,1);break;
 case WindowCityBuildMenu:
  if(*c->rightButtonReleased){Go(c,1);break;}if(CityBuildMenuHandleInput(c->buildMenu))break;
  if(*c->editorMode==EditorModeMapEditor&&o->imageButtons(u,*c->sidebarX,30,c->editorImages,*c->editorVariant?2:15)){*c->mouseHandled=1;break;}
  if(!*c->sidebarMode){if(o->buttons(u,*c->sidebarX,30,c->sidebarButton,1))break;if(o->imageButtons(u,*c->sidebarX,30,c->sidebarImages,16))*c->mouseHandled=1;}
  else if(*c->sidebarMode==1&&o->imageButtons(u,*c->collapsedX,24,c->collapsedImages,12))*c->mouseHandled=1;
  break;
 case WindowMessageDialog:o->messageInput(u);break;
 case WindowVideo:if(*c->videoMessageActive)o->messageInput(u);else{if(*c->rightButtonReleased)SmackerWindowVideoStop(c->smacker,c->smackerStop);if(*c->leftButtonReleased)SmackerWindowVideoStop(c->smacker,c->smackerStop);}break;
 case WindowVideoPlayer:if(*c->videoMessageActive)o->messageInput(u);else if(*c->binkActive&&(*c->rightButtonReleased||*c->leftButtonReleased))o->binkEnd(u);break;
 case WindowBuildingInfo:o->buildingInfo(u);break;
 case WindowCityTopMenu:if(!o->menuBar(u,*c->editorMode==EditorModeMapEditor?c->menuEditor:c->menuNormal,4)&&*c->rightButtonReleased)o->menuBarClose(u);break;
 case WindowMessageList:o->specialInput(u);break;
 case WindowCitySidebarSlide:CameraScrollApply(c->camera,CameraScrollDirection(c->cameraInput));break;
 case WindowDifficultyOptions:if(*c->rightButtonReleased){
   CityRecord *p=Player(c);int32_t limit=*c->playerLimit;Go(c,1);
   if(p->difficulty>limit)p->difficulty=limit;
  }else (void)o->squareButtons(u,Add(*c->originX,0x120),Add(*c->originY,0x70),c->difficultyArrows,2);break;
 case WindowSoundOptions:case WindowSpeedOptions:if(*c->rightButtonReleased){Go(c,1);break;}if(!Generic(c,c->generic[w],w==0x0b?6:2,0,c->originX,c->originY,0,0)){
  (void)o->squareButtons(u,Add(*c->originX,w==0x0b?208:128),Add(*c->originY,w==0x0b?60:40),w==0x0b?c->soundArrows:c->speedArrows,w==0x0b?8:4);}break;
 case WindowEditorEvent:if(*c->rightButtonPressed)o->eventEditorBack(u);else (void)Generic(c,c->generic[w],30,0,c->originX,c->originY,0,0);break;
 case WindowEditorEmpireWarning:if(*c->rightButtonPressed)Go(c,0x15);break;
 case WindowEndPicture1:if(*c->rightButtonReleased||*c->leftButtonPressed)Go(c,0x38);break;
 case WindowEndPicture2:case WindowEndPicture3:if(*c->rightButtonReleased||*c->leftButtonPressed){*c->videoExit=1;*c->redraw=1;}break;
 case WindowEndNotice:if(*c->rightButtonReleased||*c->leftButtonPressed)Go(c,0);break;
 case WindowLogoScreen:if(*c->rightButtonReleased||*c->leftButtonReleased)Go(c,0);break;
 case WindowNameList:if(*c->rightButtonReleased){*c->enterPressed=0;Go(c,0x36);}break;
 case WindowGodHelp:if(*c->rightButtonReleased)Go(c,7);break;
 case WindowHighScores:if(*c->rightButtonReleased)Go(c,0);else if(!o->highScoresDrag(u))(void)o->imageButtons(u,*c->originX,*c->originY,c->scoresImages,2);break;
 case WindowModalMessageBox:(void)Generic(c,c->generic[w],0,c->dynamicCount,0,0,0,0);break;
 case WindowCheatInput:o->finalWindowInput(u);break;
 case WindowFileDialog:case WindowMapFileDialog:{
  o->textInput(u,w==0x0d?2:4);
  if(*c->enterPressed){*c->enterPressed=0;*c->buttonParameter=1;if(w==WindowFileDialog)o->saveAccept(u);else o->settingsAccept(u);}
  if(w==0x0d&&*c->rightButtonReleased){uint8_t next=*c->returnWindow;*c->rightButtonReleased=0;Go(c,next);break;}
  if(w==0x10&&*c->rightButtonPressed){Go(c,1);break;}
  if(Generic(c,c->generic[w],12,0,c->originX,c->originY,0,0))break;
  ImageButtonRecord *t=w==0x0d?c->fileDialogImages:c->mapFileDialogImages;
  o->imageTip(u,*c->originX,*c->originY,t,4,10);
  if(!o->imageButtons(u,*c->originX,*c->originY,t,4))o->saveScroll(u);
  break;}
 case WindowEditorEventList:
  if(*c->rightButtonPressed){Go(c,1);break;}
  if(Generic(c,c->generic[w],14,0,c->originX,c->originY,0,0))break;
  o->imageTip(u,*c->originX,*c->originY,c->eventListImages,2,10);
  if(!o->imageButtons(u,*c->originX,*c->originY,c->eventListImages,2))o->eventScroll(u);
  break;
 case WindowLaborPriority:if(*c->rightButtonReleased)Go(c,7);else (void)Generic(c,c->generic[w],1,c->listCount,c->panelX,c->panelY,0,0);break;
 case WindowFestival:case WindowHoldFestival:{
  if(*c->rightButtonReleased){Go(c,w==0x2b?7:9);break;}
  const int32_t *px=w==0x2b?c->panelX:0,*py=w==0x2b?c->panelY:0;int d=w==0x2b?0:30;
  ImageButtonRecord *t=w==0x2b?c->festivalImages:c->holdFestivalImages;
  o->imageTip(u,Coord(px,d),Coord(py,d),t,4,10);
  if(!o->imageButtons(u,Coord(px,d),Coord(py,d),t,4))(void)Generic(c,c->generic[w],8,0,px,py,d,d);
  break;}
 case WindowDonate:case WindowBurialProvisions:{
  if(*c->rightButtonReleased){Go(c,7);break;}
  if(Generic(c,c->generic[w],w==0x2d?7:3,0,c->panelX,c->panelY,0,0))break;
  int dx=w==0x2d?0:304,dy=w==0x2d?0:233;
  SquareButtonRecord *t=w==0x2d?c->donateArrows:c->burialArrows;
  o->squareTip(u,Add(*c->panelX,dx),Add(*c->panelY,dy),t,2,10);
  (void)o->squareButtons(u,Add(*c->panelX,dx),Add(*c->panelY,dy),t,2);
  if(w==WindowBurialProvisions)o->squareDraw(u,Add(*c->panelX,dx),Add(*c->panelY,dy),t,2);
  break;}
 case WindowPlayerSelection:{
  if(o->playerDrag(u))break;
  int n=o->playerCount(u);
  if(o->imageButtons(u,*c->originX,*c->originY,c->playerSelectionImages,n))break;
  if(!Generic(c,c->generic[w],16,0,c->originX,c->originY,0,0)&&*c->rightButtonReleased)o->playerBack(u);
  break;}
 case WindowMainMenu:if(!Generic(c,c->generic[w],5,0,c->originX,c->originY,0,0)&&*c->rightButtonReleased)o->playerMenu(u);break;
 case WindowDisplayConfirm:if(!Generic(c,c->generic[w],1,0,c->originX,c->originY,80,64)){
  int32_t tick=(int32_t)o->clockMs(u);if(tick>Add(*c->displayStarted,10000))o->displayTimeout(u);}break;
 case WindowNameInput:o->textInput(u,1);if(!o->imageButtons(u,Add(*c->originX,464),Add(*c->originY,249),c->campaignBack,1)&&*c->enterPressed)o->briefingAccept(u);break;
 case WindowMissionChoice:if(!*c->missionExtra||!o->imageButtons(u,Add(*c->campaignPanelX,580),Add(*c->campaignPanelY,410),c->campaignBack,1))o->missionInput(u);break;
 case WindowMissionBriefing:case WindowMissionBriefingAlt:
  if(o->imageButtons(u,Add(*c->campaignPanelX,564),Add(*c->campaignPanelY,410),c->campaignBack,1))break;
  if(o->imageButtons(u,Add(*c->campaignPanelX,110),Add(*c->campaignPanelY,416),c->campaignControls,2))break;
  if(w==0x35&&o->campaignExtraAvailable(u)&&o->imageButtons(u,Add(*c->campaignPanelX,10),Add(*c->campaignPanelY,412),c->campaignExtraButton,1))break;
  o->campaignInput(u);break;
 case WindowLegionCommand:case WindowFortLegionCommand:case WindowTransportCommand:case WindowWarshipCommand:
  o->cityCursor(u);
  if(!*c->sidebarMode){o->citySidebarHover(u);if(o->citySidebarInput(u,1))break;}
  CameraScrollApply(c->camera,CameraScrollDirection(c->cameraInput));
  if(*c->rightButtonReleased){*c->window=WindowCity;if(w==WindowTransportCommand)*c->selectedShip=0;if(w==WindowWarshipCommand)*c->selectedTransport=0;o->cityClearOverlay(u);*c->redraw=1;break;}
  o->cityCursor(u);if(*c->leftButtonPressed){if(w==WindowLegionCommand)o->legionOrder(u);else if(w==WindowFortLegionCommand)o->fortLegionOrder(u);else if(w==WindowTransportCommand)o->transportOrder(u);else o->warshipOrder(u);}break;
 case WindowCity:{
  *c->cityInputReset=0;
  const MenuBarFocusRecord *menu=*c->editorMode==EditorModeMapEditor?c->menuEditor:c->menuNormal;
  *c->hoverHeader=o->topMenuFocus(u,menu,4);
  if(o->topMenuSelect(u,menu,4))break;
  if(*c->editorMode==EditorModeGame)o->tutorialUpdate(u);
  CameraScrollApply(c->camera,CameraScrollDirection(c->cameraInput));
  if(*c->editorMode==EditorModeMapEditor){
   if(*c->editorVariant>0){
    int32_t hit=o->focus(u,Add(*c->originX,12),Add(*c->originY,40),c->editorDialog,8,*c->originX,*c->originY);
    *c->focusId=o->layout(u,Add(*c->originX,12),Add(*c->originY,40),c->editorDialog,8,hit);
   }else o->imageTip(u,*c->sidebarX,30,c->editorImages,15,1);
   o->citySidebarHover(u);if(o->citySidebarInput(u,0)||o->rotateInput(u))break;
   int n=15;
   if(*c->editorVariant){
    if(*c->rightButtonPressed){*c->editorVariant=0;*c->redraw=1;break;}
    o->textInput(u,5);n=2;
    if(Generic(c,c->editorDialog,10,0,c->originX,c->originY,12,40))break;
    if(o->squareButtons(u,Add(*c->originX,12),Add(*c->originY,40),c->editorDialogSquare,2))break;
   }
   if(o->imageButtons(u,*c->sidebarX,24,c->editorImages,n)){*c->mouseHandled=1;break;}
   if(*c->editorVariant==1)break;
  }else if(!*c->sidebarMode){
   o->citySidebarHover(u);if(o->citySidebarInput(u,0)||o->rotateInput(u))break;
   o->topMenuHover(u);if(*c->topMenuHoverIndex&&*c->rightButtonReleased){o->topMenuHelp(u);break;}
   if(ImageTipInput(c,c->cityTopImages,2,10,c->sidebarX,0,0,30)){*c->mouseHandled=1;break;}
   o->imageTip(u,*c->sidebarX,30,c->sidebarImages,16,30);
   if(o->buttons(u,*c->sidebarX,30,c->sidebarButton,1))break;
   if(o->imageButtons(u,*c->sidebarX,30,c->sidebarImages,16)||ImageTipInput(c,c->cityBottomImages,2,50,c->sidebarX,0,0,30)){*c->mouseHandled=1;break;}
  }else if(*c->sidebarMode==1){
   if(o->rotateInput(u))break;
   o->topMenuHover(u);if(*c->topMenuHoverIndex&&*c->rightButtonReleased){o->topMenuHelp(u);break;}
   if(ImageTipInput(c,c->collapsedTopImages,1,10,c->collapsedX,0,0,24)||ImageTipInput(c,c->collapsedImages,12,30,c->collapsedX,0,0,24)){*c->mouseHandled=1;break;}
  }
  o->cityCursor(u);*c->citySelectionReset=0;
  if(!*c->cityTileSelected)break;
  if(*c->leftButtonPressed){if(!o->selectLegion(u)&&!o->selectTransport(u)&&!o->selectWarship(u))o->constructionBegin(u);}
  else if(*c->leftButtonDown)o->constructionDrag(u);
  else if(*c->leftButtonReleased)o->constructionFinish(u);
  else if(*c->rightButtonReleased&&!o->constructionCancel(u))o->buildingInfoOpen(u);
  break;}
 case WindowAdvisors:{
  int32_t tabX=*c->originX,tabY=Add(*c->panelY,432);
  o->imageTip(u,tabX,tabY,c->advisorTabs,14,10);
  if(o->imageButtons(u,tabX,tabY,c->advisorTabs,14))break;
  o->imageTip(u,*c->panelX,Add(*c->panelY,Mul(Add(*c->panelHeightBlocks,-2),16)),c->advisorClose,1,25);
  if(o->imageButtons(u,*c->panelX,Add(*c->panelY,Mul(Add(*c->panelHeightBlocks,-2),16)),c->advisorClose,1))break;
  if(*c->rightButtonReleased){CityRecord *p=Player(c);Go(c,1);p->resourceListFilter=0;break;}
  int32_t advisor=*c->advisorKind;
  static const uint8_t counts[15]={0,9,20,20,8,4,0,2,0,0,0,1,0,12,8};
  if(advisor==AdvisorTrade){
   int32_t rows=*c->advisorRows,n=Add(rows>15?15:rows,3);
   GenericButton *t=c->advisorButtons[6];
   int32_t hit=o->focus(u,*c->panelX,*c->panelY,t,n,*c->originX,*c->originY);
   *c->focusId=o->layout(u,*c->panelX,*c->panelY,t,n,hit);
   rows=*c->advisorRows;n=Add(rows>15?15:rows,3);
   if(!o->buttons(u,*c->panelX,*c->panelY,t,n))o->advisorScroll(u);
  }else if(advisor>=0&&advisor<15){
   if(counts[advisor]&&Generic(c,c->advisorButtons[advisor],counts[advisor],0,c->panelX,c->panelY,0,0))break;
   if(advisor==AdvisorReligion)(void)Generic(c,c->advisorExtra,5,0,c->panelX,c->panelY,0,0);
   if(advisor==AdvisorLabor||advisor==AdvisorFinance){SquareButtonRecord *t=advisor==1?c->laborSquareButtons:c->financeSquareButtons;
    o->squareTip(u,*c->panelX,*c->panelY,t,2,10);(void)o->squareButtons(u,*c->panelX,*c->panelY,t,2);}
  }break;}
 case WindowCityOverlayMenu:
  if(*c->rightButtonPressed){Go(c,1);break;}
  if(Generic(c,c->generic[w],10,0,c->sidebarX,c->overlayY,-170,32))break;
  o->overlaySubmenu(u);
  if(*c->overlayOpen){
   int32_t hit=o->focus(u,Add(*c->sidebarX,-348),Add(Add(*c->overlayY,Mul(*c->overlayRow,24)),32),c->overlaySubButtons,*c->overlayCount,*c->originX,*c->originY);
   *c->focusSecondary=o->layout(u,Add(*c->sidebarX,-348),Add(Add(*c->overlayY,Mul(*c->overlayRow,24)),32),c->overlaySubButtons,*c->overlayCount,hit);
   (void)o->buttons(u,Add(*c->sidebarX,-348),Add(Add(*c->overlayY,Mul(*c->overlayRow,24)),32),c->overlaySubButtons,*c->overlayCount);
  }break;
 case WindowNumericInput:
  if(*c->rightButtonPressed)Go(c,*c->modalReturn);else (void)Generic(c,c->generic[w],12,0,c->modalX,c->modalY,0,0);break;
 case WindowSelectList:case WindowSelectListAlt:
  if(*c->rightButtonPressed){uint8_t next=*c->dialogReturn;*c->dialogReset=0;Go(c,next);}
  else (void)Generic(c,c->generic[w],0,c->dialogCount,c->dialogX,c->dialogY,0,0);break;
 case WindowTradeRouteOpened:(void)ImageTipInput(c,c->tradeRouteImages,2,10,c->originX,c->originY,0,0);break;
 case WindowSummaryAdvice:{
  if(*c->rightButtonReleased){Go(c,7);break;}
  int32_t i=Player(c)->adviceAdvisor;
  if(c->playerOptionEnabled[i]){
   o->imageTip(u,Add(*c->panelX,32),Add(*c->panelY,272),c->playerOptionButtons[i],1,Add(i,40));
   i=Player(c)->adviceAdvisor;
   (void)o->imageButtons(u,Add(*c->panelX,32),Add(*c->panelY,272),c->playerOptionButtons[i],1);
  }break;}
 case WindowMissionEnd:{
  if(*c->victoryState==1){if(*c->rightButtonReleased){o->walkingNoop(u,0);o->walkingNoop(u,1);o->missionAdvance(u);}break;}
  int32_t ox=*c->originX,oy=*c->originY,n=o->defeatCount(u);
  GenericButton *t=o->defeatButtons(u);
  int32_t hit=o->focus(u,*c->campaignX,Add(*c->campaignY,-112),t,n,ox,oy);
  n=o->defeatCount(u);t=o->defeatButtons(u);
  *c->focusId=o->layout(u,*c->campaignX,Add(*c->campaignY,-112),t,n,hit);
  n=o->defeatCount(u);t=o->defeatButtons(u);
  (void)o->buttons(u,*c->campaignX,Add(*c->campaignY,-112),t,n);break;}
 case WindowMapSelection:{
  if(o->mapDrag(u))break;
  int32_t n=o->mapImageCount(u);ImageButtonRecord *t=o->mapRowButtons(u);
  if(o->imageButtons(u,*c->originX,*c->originY,t,n))break;
  if(o->mapDifficultyVisible(u)){t=o->mapDifficultyButtons(u);if(o->imageButtons(u,*c->originX,*c->originY,t,2))break;}
  if(*c->mapKind==1){
   int32_t ox=*c->originX,oy=*c->originY;GenericButton *gt=o->mapToggle(u);
   int32_t hit=o->focus(u,Add(*c->originX,360),Add(*c->originY,410),gt,1,ox,oy);
   gt=o->mapToggle(u);*c->focusSecondary=o->layout(u,Add(*c->originX,360),Add(*c->originY,410),gt,1,hit);
   gt=o->mapToggle(u);if(o->buttons(u,Add(*c->originX,350),Add(*c->originY,410),gt,1))break;
  }
  int32_t ox=*c->originX,oy=*c->originY;n=o->mapGenericCount(u);GenericButton *gt=o->mapGenericButtons(u);
  int32_t hit=o->focus(u,*c->originX,*c->originY,gt,n,ox,oy);
  n=o->mapGenericCount(u);gt=o->mapGenericButtons(u);*c->focusId=o->layout(u,*c->originX,*c->originY,gt,n,hit);
  n=o->mapGenericCount(u);gt=o->mapGenericButtons(u);
  if(!o->buttons(u,*c->originX,*c->originY,gt,n)&&*c->rightButtonReleased)o->mapBack(u);
  break;}
 case WindowResourceSettings:{
  *c->focusId=0;*c->focusSecondary=0;*c->focusThird=0;
  if(*c->rightButtonReleased){Go(c,7);break;}
  if(ImageTipInput(c,c->tradeImages,2,10,c->panelX,c->panelY,0,0))break;
  uint16_t v=(uint16_t)Player(c)->tradeStatus[*c->tradeResource];
  if(v==1||v==2){SquareButtonRecord *t=c->tradeSquares[v-1];o->squareTip(u,*c->panelX,*c->panelY,t,2,10);if(o->squareButtons(u,*c->panelX,*c->panelY,t,2))break;}
  if(Generic(c,c->tradeButtons[0],1,0,c->panelX,c->panelY,0,0))break;
  if(GenericTo(c->focusSecondary,c,c->tradeButtons[1],1,0,c->panelX,c->panelY,0,0))break;
  if(!*c->focusSecondary){if(GenericTo(c->focusSecondary,c,c->tradeButtons[2],1,0,c->panelX,c->panelY,0,0))break;if(*c->focusSecondary)*c->focusSecondary=Add(*c->focusSecondary,1);}
  (void)GenericTo(c->focusThird,c,c->tradeButtons[3],1,0,c->panelX,c->panelY,0,0);break;}
 case WindowEditorEmpireMap:RouteEditDispatch(c,x,y);break;
 case WindowWorldMap:{
  o->empireScroll(u,CameraScrollDirection(c->cameraInput));
  if(ImageTipInput(c,c->empireImages[0],1,10,0,c->height,20,-44))break;
  if(ImageTipInput(c,c->empireImages[1],1,11,c->width,c->height,-44,-44))break;
  if(ImageTipInput(c,c->empireImages[2],1,12,0,c->height,24,-110))break;
  if(*c->leftButtonPressed&&*c->mouseX>=*c->empireInsetX&&*c->mouseX<Sub(*c->empireWidth,Mul(*c->empireInsetX,2))&&*c->mouseY>=*c->empireInsetY&&*c->mouseY<Sub(Sub(*c->empireHeight,*c->empireBottomInset),*c->empireInsetY)){
   o->empirePick(u,c->empireObject,c->empireMarker);*c->redraw=1;
  }
  if(*c->rightButtonPressed){*c->empireObject=0;*c->empireMarker=-1;*c->redraw=1;}
  else if(*c->empireObject!=0){
   int32_t i=Add(*c->empireObject,-1);
   if(c->empireObjects[i].kind==EmpireObjectCity){
    int32_t id=o->empireCityId(u,i);*c->empireCity=id;
    const EmpireCityRecord *city=&c->empireCities[id];
    if((city->kind==EmpireCityPharaohTrade||city->kind==EmpireCityEgyptianTrade||city->kind==EmpireCityForeignTrade)&&!city->isOpen){
     GenericButton *t=c->generic[w];
     int32_t hit=o->focus(u,Add(*c->width,-500)/2,Add(*c->height,-105),t,1,*c->originX,*c->originY);
     *c->focusSecondary=o->layout(u,Add(*c->width,-500)/2,Add(*c->height,-105),t,1,hit);
     if(o->buttons(u,Add(*c->width,-500)/2,Add(*c->height,-105),t,1))break;
    }
   }
  }
  if(*c->rightButtonReleased)o->empireBack(u);break;}
 default:break;
 }
 return true;
}

void InputDispatchLive(const InputDispatchPartialContext *c){(void)InputDispatchPartial(c);}
