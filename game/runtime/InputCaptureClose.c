#include "runtime/InputCaptureClose.h"

/* Complete PascalCase migration of Pharaoh.exe 0x00416BC0. Component values
   are reloaded after each dispatcher call because the native callbacks may
   mutate the shared capture state. */
void InputCaptureClose(InputCaptureCloseContext *c)
{
    uint32_t argument;
    int32_t i;
    argument=*c->primaryComponent;
    if(argument==0u)return;
    (void)QuicktimeStub0002000c(c->quicktime,&argument);
    argument=*c->secondaryComponent;
    *c->captureState=0;
    if(argument!=0u)(void)QuicktimeStub0002018b(c->quicktime,&argument);
    argument=*c->primaryComponent;
    if(argument!=0u)(void)QuicktimeStub00020023(c->quicktime,&argument);
    for(i=0;i<68;++i)c->inputSlots[i]=0;
}
