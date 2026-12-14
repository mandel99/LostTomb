#include "runtime/CrtMathTwoArgLive.h"
__declspec(noinline) void CrtMathTwoArgErrorLive(int32_t type,const char *name,
    uint32_t operation,uint64_t arg1,uint64_t arg2,const uint16_t *savedControl,
    const volatile uint32_t *mathHookMode,int32_t *errorCode)
{
    CrtMathExceptionRecord record;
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
    CrtMathDispatch(operation,&record,savedControl,
        mathHookMode,errorCode);
    /* 567543 FLD precedes the conditional FLDCW at 56754E. */
    __asm {
        mov eax,result
        fld qword ptr[eax]
    }
    if(*savedControl!=0x27fu) {
        __asm {
            mov eax,savedControl
            fldcw word ptr[eax]
        }
    }
}
