#include "runtime/CrtAsin.h"
#include "runtime/CrtNumericBits.h"
#include "runtime/CrtMathDispatch.h"
#include "runtime/CrtX87Math.h"

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error These inherited-precision x87 entries require MSVC Win32.
#endif

/* Exact Ghidra bytes6050A0/6050AA/604960; never host long-double constants. */
static const uint8_t asinIndefinite80[10]=
    {0,0,0,0,0,0,0,0xc0,0xff,0xff};
static const uint8_t asinHalfPi80[10]=
    {0x35,0xc2,0x68,0x21,0xa2,0xda,0x0f,0xc9,0xff,0x3f};
static const char asinName[]="asin";

/* Reused live primitives from current/old CrtAsinMath C. */
static __declspec(noinline) void ReplaceIndefiniteLive(void)
{
    __asm {
        fstp st(0)
        fld tbyte ptr asinIndefinite80
    }
}

static __declspec(noinline) void ReplaceHalfPiLive(uint32_t negative)
{
    __asm {
        fstp st(0)
        fld tbyte ptr asinHalfPi80
    }
    if(negative) { __asm { fchs } }
}

static __declspec(noinline) void AsinInteriorLive(void)
{
    __asm {
        fld1
        fadd st(0),st(1)
        fld1
        fsub st(0),st(2)
        fmulp st(1),st(0)
        fsqrt
        fpatan
    }
}

/* Native5675FE is the second body range of562D1D. */
static __declspec(noinline) void RestoreControlIfNeeded(
    const CrtX87ControlSlot *slot)
{
    if(slot->original!=0x27fu) {
        __asm {
            mov eax,slot
            fldcw word ptr[eax]
        }
    }
}

static void ErrorOrRestoreLive(int32_t type,uint64_t operand,
    const CrtX87ControlSlot *slot,
    const CrtMathEnvironment *environment)
{
    if(*environment->bypassErrors==0)
        CrtMathOneArgErrorLive(type,asinName,0xeu,operand,
            &slot->original,environment->hookMode,environment->errorCode);
    else RestoreControlIfNeeded(slot);
}

/* Whole00562D1D. Its sole observed producer5675E8's CMP sets ZF exactly for
 * exponent7FF. Derive that condition from the real classification result;
 * unobserved flags and scratch upper bits are not extra C API inputs. */
__declspec(noinline) void CrtAsinCoreLive(uint32_t classification,
    uint64_t operand,const CrtMathEnvironment *environment)
{
    CrtX87ControlSlot slot;
    __asm {
        lea eax,slot
        fstcw word ptr[eax]
    }
    const uint32_t high=(uint32_t)(operand>>32),low=(uint32_t)operand;
    if((classification&0x7ff00000u)==0x7ff00000u) {
        int32_t type;
        if((classification&0xfffffu)!=0 || low!=0)
            type=(int32_t)CrtX87QuietNanLive(classification);
        else { ReplaceIndefiniteLive();type=1; }
        ErrorOrRestoreLive(type,operand,&slot,environment);
        return;
    }
    if(slot.original!=0x27fu)
        (void)CrtX87NormalizeControlLive(&slot);
    if(classification<0x3ff00000u)AsinInteriorLive();
    else if(classification==0x3ff00000u && (high&0xfffffu)==0 && low==0)
        ReplaceHalfPiLive(high&0x80000000u);
    else {
        ReplaceIndefiniteLive();
        ErrorOrRestoreLive(1,operand,&slot,environment);
        return;
    }
    if(*environment->bypassErrors==0)
        CrtMathFinishLive(&slot.original,operand,0xeu,asinName,
            environment->hookMode,environment->errorCode);
    else RestoreControlIfNeeded(&slot);
}

/* Whole00562D00. FST snapshots binary64 while retaining actual extended ST0. */
__declspec(noinline) void CrtAsinLive(
    const CrtMathEnvironment *environment)
{
    uint64_t operand;
    __asm { fst qword ptr operand }
    const uint32_t classification=CrtDoubleExponentClass(
        (uint32_t)(operand>>32));
    CrtAsinCoreLive(classification,operand,environment);
}
