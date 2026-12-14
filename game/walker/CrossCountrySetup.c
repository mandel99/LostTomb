#include "walker/CrossCountrySetup.h"
#include "core/ProjectileDirection.h"
#include "map/TerrainQueries.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(offsetof(WalkerQueryRecord,crossCountrySetup)==0x4e,"cross-country target");
_Static_assert(offsetof(WalkerQueryRecord,crossCountrySetup.error)==0x56,"cross-country error");
_Static_assert(offsetof(WalkerQueryRecord,crossCountrySetup.axis)==0x58,"cross-country axis");

/* Reuse current/old MenuDragActorMove.c. WORD stores and signed comparisons
 * are distinct: the error arithmetic observes only the low WORD result. */
void WalkerCrossCountrySetup(WalkerQueryRecord *walker,
    int32_t fromX,int32_t fromY,int32_t targetX,int32_t targetY,int32_t mode)
{
    uint32_t dx,dy,error;
    uint8_t direction;
    int32_t sx,sy;
    walker->crossCountrySetup.targetX=(int16_t)targetX;
    walker->crossCountrySetup.targetY=(int16_t)targetY;
    dx=fromX>targetX?(uint32_t)fromX-(uint32_t)targetX:
        (uint32_t)targetX-(uint32_t)fromX;
    walker->crossCountrySetup.deltaX=(int16_t)dx;
    dy=fromY>targetY?(uint32_t)fromY-(uint32_t)targetY:
        (uint32_t)targetY-(uint32_t)fromY;
    walker->crossCountrySetup.deltaY=(int16_t)dy;
    dx=(uint16_t)walker->crossCountrySetup.deltaX;
    dy=(uint16_t)walker->crossCountrySetup.deltaY;
    if((int16_t)dx<(int16_t)dy)error=dx*2u-dy;
    else if((int16_t)dx>(int16_t)dy)error=dy*2u-dx;
    else error=0;
    walker->crossCountrySetup.error=(int16_t)error;
    if(mode){
        walker->direction=ProjectileDirection(fromX,fromY,targetX,targetY);
    }else{
        direction=(uint8_t)MapGeneralDirection(fromX,fromY,targetX,targetY);
        walker->direction=direction;
        sx=walker->crossCountrySetup.deltaX;sy=walker->crossCountrySetup.deltaY;
        if(sy>sx*2){
            if(direction==WalkerDirectionTopRight||direction==WalkerDirectionTopLeft)walker->direction=WalkerDirectionTop;
            else if(direction==WalkerDirectionBottomRight||direction==WalkerDirectionBottomLeft)walker->direction=WalkerDirectionBottom;
        }
        sy=walker->crossCountrySetup.deltaY;sx=walker->crossCountrySetup.deltaX;
        if(sx>sy*2){
            direction=walker->direction;
            if(direction==WalkerDirectionTopRight||direction==WalkerDirectionBottomRight)walker->direction=WalkerDirectionRight;
            else if(direction==WalkerDirectionBottomLeft||direction==WalkerDirectionTopLeft)walker->direction=WalkerDirectionLeft;
        }
    }
    sy=walker->crossCountrySetup.deltaY;sx=walker->crossCountrySetup.deltaX;
    walker->crossCountrySetup.axis=sy>sx?2:1;
}
