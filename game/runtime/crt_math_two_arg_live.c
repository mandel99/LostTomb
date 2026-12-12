#include "pharaoh/runtime/crt_math_two_arg_live.h"
__declspec(noinline) void pharaoh_crt_math_two_arg_error_live(int32_t type,const char *name,
    uint32_t operation,uint64_t arg1,uint64_t arg2,const uint16_t *saved_control,
    const volatile uint32_t *math_hook_mode,int32_t *error_code)
{
    PharaohCrtMathExceptionRecord record;
    uint64_t *result=&record.result;
    record.type=type;
    /* 567520 FSTP m64 pops the live operation result. */
    __asm {
        mov eax,result
        fstp qword ptr[eax]
    }
    record.name=name;
    record.arg1=arg1;
    record.arg2=arg2;
    pharaoh_crt_math_dispatch(operation,&record,saved_control,
        math_hook_mode,error_code);
    /* 567543 FLD precedes the conditional FLDCW at 56754E. */
    __asm {
        mov eax,result
        fld qword ptr[eax]
    }
    if(*saved_control!=0x27fu) {
        __asm {
            mov eax,saved_control
            fldcw word ptr[eax]
        }
    }
}
