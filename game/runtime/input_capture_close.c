#include "pharaoh/runtime/input_capture_close.h"

/* Complete PascalCase migration of Pharaoh.exe 0x00416BC0. Component values
   are reloaded after each dispatcher call because the native callbacks may
   mutate the shared capture state. */
void pharaoh_input_capture_close(PharaohInputCaptureCloseContext *c)
{
    uint32_t argument;
    int32_t i;
    argument=*c->primary_component;
    if(argument==0u)return;
    (void)pharaoh_quicktime_stub_0002000c(c->quicktime,&argument);
    argument=*c->secondary_component;
    *c->capture_state=0;
    if(argument!=0u)(void)pharaoh_quicktime_stub_0002018b(c->quicktime,&argument);
    argument=*c->primary_component;
    if(argument!=0u)(void)pharaoh_quicktime_stub_00020023(c->quicktime,&argument);
    for(i=0;i<68;++i)c->input_slots[i]=0;
}
