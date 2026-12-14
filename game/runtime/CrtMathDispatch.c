#include "runtime/CrtMathDispatch.h"
#include "runtime/CrtIeeeRaise.h"
#include "runtime/CrtX87Math.h"
#include "runtime/CrtErrorTranslation.h"

#include <stddef.h>

_Static_assert(sizeof(CrtMathExceptionRecord)==32 &&
    offsetof(CrtMathExceptionRecord,arg1)==8 &&
    offsetof(CrtMathExceptionRecord,arg2)==16 &&
    offsetof(CrtMathExceptionRecord,result)==24,"Native math record");

/* Whole0056971F, reused from current/old CrtAsinMath C. */
void CrtMathDispatch(uint32_t operation,
    CrtMathExceptionRecord *record, const uint16_t *savedControl,
    const volatile uint32_t *mathHookMode, int32_t *errorCode)
{
    uint32_t control=*savedControl,exceptions=0;
    switch(record->type) {
    case 1:case 5:exceptions=8;break;
    case 2:exceptions=4;break;
    case 3:exceptions=0x11;break;
    case 4:exceptions=0x12;break;
    case 7:record->type=1;break;
    case 8:exceptions=0x10;break;
    default:break;
    }
    if(exceptions && !CrtX87HandleMaskedError(
            exceptions,&record->result,control)) {
        CrtIeeeRecord ieee;
        CrtIeeePrepareSecondOperand(&ieee,operation,&record->arg2);
        CrtIeeeRaise(&ieee,&control,exceptions,operation,
            &record->arg1,&record->result);
    }
    (void)CrtX87ControlWord(control,0xffffu);
    if(record->type!=8 && *mathHookMode==0 &&
            CrtMathHookDisabled()!=0)return;
    CrtSetMathError(record->type,errorCode);
}


/* Whole00567517. Native writes type, pops live result, then name/operand.
 * Unary arg2 remains the caller-owned record's unspecified bytes. */
__declspec(noinline) void CrtMathOneArgErrorLive(int32_t type, const char *name,
    uint32_t operation, uint64_t operand, const uint16_t *savedControl,
    const volatile uint32_t *mathHookMode, int32_t *errorCode)
{
    CrtMathExceptionRecord record;
    uint64_t *result=&record.result;
    record.type=type;
    __asm {
        mov eax,result
        fstp qword ptr[eax]
    }
    record.name=name;
    record.arg1=operand;
    CrtMathDispatch(operation,&record,savedControl,
        mathHookMode,errorCode);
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

/* Whole0056760B logical FP/CW tail. Native shared-stack POP/RET is folded
 * into its typed C callers; no scratch high bits or GPR result are invented. */
__declspec(noinline) void CrtMathFinishLive(const uint16_t *savedControl,
    uint64_t operand, uint32_t operation, const char *name,
    const volatile uint32_t *mathHookMode, int32_t *errorCode)
{
    const uint16_t control=*savedControl;
    if(control==0x27fu)return;
    if((control&0x20u)!=0 &&
            ((uint32_t)CrtX87StatusWait()&0x20u)!=0) {
        CrtMathOneArgErrorLive(8,name,operation,operand,
            savedControl,mathHookMode,errorCode);
        return;
    }
    __asm {
        mov eax,savedControl
        fldcw word ptr[eax]
    }
}
