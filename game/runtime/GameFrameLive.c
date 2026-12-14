#include "runtime/GameFrameLive.h"
#include "walker/WalkerTypeIds.h"
#include "ui/WindowIds.h"
#include "military/FormationIds.h"
#include "scenario/PlayerRecord.h"

static void SelectCursor(const GameFrameLiveState *c,uint32_t selector)
{
    CursorSelect(c->window,c->cursorOperations,selector);
}
static int32_t CanTransport(const GameFrameLiveState *c,int32_t id,int land)
{
    TransportCursorGrid grid=*c->transportGrid;
    grid.currentColumn=*c->transportColumn;
    grid.currentRow=*c->transportRow;
    grid.tileOrigin=*c->transportOrigin;
    TransportCursorContext ctx={*c->transportEnabled,&grid};
    return land?TransportCursorCanLand(&ctx,id):
        TransportCursorCanEmbark(&ctx,id);
}
static int32_t Fighter(const GameFrameLiveState *c)
{
    return FighterAtGridOffset(c->transportGrid,*c->selectedTile);
}
/* The cursor block of native 0x004D6B60 (its 0x004CF460 calls). */
void GameFrameUpdateCursor(const GameFrameLiveState *c)
{
    uint32_t selector=0;
    int32_t id;
    switch(*c->windowId) {
    case WindowLegionCommand: {
        int32_t found=Fighter(c);
        const FormationRecord *f=c->formations+*c->selectedFormation;
        if(found!=0) selector=f->walkerType==Infantry?8u:9u;
        else switch(f->layout) {
            case FormationLayoutTightLine: selector=11; break;
            case FormationLayoutTightLineTurned: selector=12; break;
            case FormationLayoutLooseLine: selector=13; break;
            case FormationLayoutLooseLineTurned: selector=14; break;
            case FormationLayoutCharge: selector=15; break;
            default: selector=1; break;
        }
        break;
    }
    case WindowFortLegionCommand: selector=10; break;
    case WindowCity: selector=*c->editorTool==9?2u:0u; break;
    case WindowTransportCommand:
        id=*c->selectedTransport;
        /* Native keeps the original ID even after selecting the default cursor. */
        if(id<=0) SelectCursor(c,0);
        switch(c->walkers[id].actionState) {
        case 9:
            if(CanTransport(c,id,0)!=0) selector=5;
            else selector=CanTransport(c,id,1)!=0?4u:18u;
            break;
        case 10: selector=16; break;
        case 11:
            if(*c->transportEnabled!=0) selector=18;
            else if(CanTransport(c,id,0)!=0) selector=5;
            else if(CanTransport(c,id,1)!=0) selector=4;
            else return;
            break;
        case 12: selector=CanTransport(c,id,0)!=0?5u:18u; break;
        case 13: selector=CanTransport(c,id,1)!=0?4u:18u; break;
        case 20: if(*c->transportEnabled==0) return; selector=6; break;
        default: selector=3; break;
        }
        break;
    case WindowWarshipCommand:
        if(Fighter(c)!=0) { selector=9; break; }
        id=*c->selectedShip;
        if(id<=0) SelectCursor(c,0);
        switch(c->walkers[id].actionState) {
        case 10: selector=17; break;
        case 20: if(*c->shipEnabled==0) return; selector=7; break;
        case 23: selector=3; break;
        default: selector=0; break;
        }
        break;
    default: break;
    }
    SelectCursor(c,selector);
}
void GameFrameLive(const GameFrameLiveState *c)
{
    const GameFrameOperationsLive *o=c->operations;
    void *u=o->userData;
    FrameMessageLive msg;
    *c->frameCounter+=1u;
    *c->currentTick=o->timeGetTime(u);
    AnimationFrameStateUpdate(c->animation,*c->currentTick);
    int32_t ticks=GameTickGatePoll(c->tickGate,c->tickOperations);
    for(int32_t i=0;i<ticks;i++) {
        *c->simulationCounter+=1u;
        SimulationTickRun(c->simulation);
        if(*c->simulationRunning!=0) {
            if(o->peekMessage(u,&msg,0,0x205,0x205,0)!=0) {
                while(o->peekMessage(u,&msg,0,0x200,0x209,1)!=0) {}
                while(o->peekMessage(u,&msg,0,0x100,0x108,1)!=0) {}
                *c->simulationRunning=0;
                ticks=0;
            } else if(*c->simulationRunning==0) ticks=0;
        } else ticks=0;
        /* Autosave is called even on the iteration that cancels simulation. */
        AutosaveDispatch(c->autosave,c->autosaveOperations);
    }
    o->mouseUpdate(u);
    o->background(u,0);
    o->invalidateView(u);
    o->renderDispatch(u);
    o->inputDispatch(u);
    o->resetInput(u);
    o->handleTooltipHover(u);
    o->handleTooltipOverlay(u);
    o->topbar(u,0);
    o->sidebar(u,1);
    o->drawWarnings(u);
    if(*c->pending!=0) {
        o->pendingPrepare(u);
        if(*c->pendingWindow==WindowTooltip) o->cityMouseSelect(u);
        o->pendingCommit(u);
    }
    o->drawNetworkHint(u);
    if(*c->captureActive!=0) {
        uint32_t arg=*c->captureArgument;
        if((uint8_t)QuicktimeStub000200dd(c->quicktime,&arg)!=0)
            o->closeCapture(u);
    }
    if(*c->captureActive==0) o->refresh(u,0);
    o->citySound(u);
    GameFrameUpdateCursor(c);
    const CityRecord *p=c->players+*c->currentPlayer;
    if(p->enemiesInCity<=15 && p->boatsOut<=4) {
        if(*c->battleActive==1) {
            *c->musicFadeRequested=1;
            *c->battleActive=0;
        }
        if(DigitalSoundStreamIsPlaying(c->sound,0,c->soundOperations)==0 &&
            *c->musicBlocked==0) {
            if(*c->windowId!=WindowCity) goto ambient;
            o->musicUpdate(u);
        }
    } else if(*c->battleEnabled!=0 && *c->battleActive==0 && *c->soundEnabled!=0) {
        (void)DigitalSoundStreamPlay(c->sound,c->battleMusicPath,0,0,c->soundOperations);
        *c->battleActive=1;
    }
    if(*c->windowId==WindowCity && CrtRandomNext(c->random)*50u/32768u==1u)
        o->randomAmbient(u);
ambient:
    if(*c->locusts==0 && *c->hailstormCountdown==0 && *c->frogPlagueCountdown==0) {
        if(*c->ambientFade!=0) SoundStreamFadeDown(c->fade,2);
        else {
            uint8_t w=*c->windowId;
            if(w==WindowCity || w==WindowBuildingInfo || w==WindowMessageDialog) o->ambientUpdate(u);
            else if(DigitalSoundStreamIsPlaying(c->sound,2,c->soundOperations)!=0)
                DigitalSoundStreamClose(c->sound,2,c->soundOperations);
        }
    }
    if(*c->musicFadeRequested!=0) SoundStreamFadeDown(c->fade,0);
    if(*c->speechFadeRequested!=0) SoundStreamFadeDown(c->fade,1);
}
