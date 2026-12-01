#include "pharaoh/runtime/crt_math_two_arg_live.h"
void pharaoh_crt_math_two_arg_error_live(const PharaohCrtMathTwoArgLive *c,
    int32_t type,const char *name,uint32_t operation,uint16_t saved_control,
    uint64_t arg1,uint64_t arg2,uint64_t st0_stored_bits)
{
    PharaohCrtMathExceptionRecord record={type,name,arg1,arg2,st0_stored_bits};
    pharaoh_crt_math_dispatch(operation,&record,&saved_control,c->math_hook_mode,c->error_code);
    /* 567543 FLD precedes the conditional FLDCW at 56754E. */
    c->load_st0(c->user_data,record.result);
    if(saved_control!=0x027f) c->load_control(c->user_data,saved_control);
}
