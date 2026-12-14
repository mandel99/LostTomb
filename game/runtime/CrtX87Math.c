#include "runtime/CrtX87Math.h"
#include "runtime/CrtNumericBits.h"

#include <stddef.h>

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error These live x87 owners require the configured MSVC Win32 target.
#endif

/* Exact constants read from pinned Ghidra memory5707B0/6052E8/6052F4. */
static const uint64_t binary64One = UINT64_C(0x3ff0000000000000);
static const uint8_t exceptionHuge80[10] =
    {0,0,0,0,0,0,0,0x80,0x10,0x44};
static const uint8_t exceptionTiny80[10] =
    {1,0,0,0,0,0,0,0x80,0x00,0x30};

/* Whole0056758C. Reuse the old CrtAsinMath C algorithm and its live ST0. */
__declspec(noinline) uint32_t CrtX87QuietNanLive(
    uint32_t classification)
{
    if (classification & 0x80000u) return 7;
    __asm { fadd qword ptr binary64One }
    return 1;
}

/* Whole00568448. Native snapshots the source top WORD before FLD/FSTP;
 * a signaling NaN can change that word during the round trip. */
__declspec(noinline) void CrtX87SetExponentLive(
    uint64_t value, int32_t exponent)
{
    const uint16_t originalTop = (uint16_t)(value >> 48) & 0x800fu;
    const uint16_t resultTop = (uint16_t)(
        (((uint32_t)exponent + 0x3feu) << 4) | originalTop);
    uint64_t rounded;
    __asm {
        fld qword ptr value
        fstp qword ptr rounded
    }
    rounded = (rounded & UINT64_C(0x0000ffffffffffff)) |
        ((uint64_t)resultTop << 48);
    __asm { fld qword ptr rounded }
}

/* Whole00568540. FNSTSW, FNCLEX and signed WORD result, without a WAIT. */
__declspec(noinline) int32_t CrtX87ClearStatus(void)
{
    uint16_t status;
    __asm {
        fnstsw status
        fnclex
    }
    return (int32_t)(int16_t)status;
}

/* Whole00568572. Reuse the real x87 exception operations in Native order;
 * the caller's control word decides whether they trap or set sticky flags. */
__declspec(noinline) void CrtX87GenerateExceptions(
    uint32_t exceptions)
{
    uint64_t spill;
    int32_t integer;
    if (exceptions & 1u) {
        __asm {
            fld tbyte ptr exceptionHuge80
            fistp integer
            fwait
        }
    }
    if (exceptions & 8u) {
        __asm {
            fstsw ax
            fld tbyte ptr exceptionHuge80
            fstp qword ptr spill
            fwait
            fstsw ax
        }
    }
    if (exceptions & 0x10u) {
        __asm {
            fld tbyte ptr exceptionTiny80
            fstp qword ptr spill
            fwait
        }
    }
    if (exceptions & 4u) {
        __asm {
            fldz
            fld1
            fdivrp st(1),st(0)
            fstp st(0)
            fwait
        }
    }
    if (exceptions & 0x20u) {
        __asm {
            fldpi
            fstp qword ptr spill
            fwait
        }
    }
}


/* Shared live primitives reused from the confirmed CrtAsinMath C. */
static const uint64_t binary64Zero = 0;
static const uint64_t overflowInfinity = UINT64_C(0x7ff0000000000000);
static const uint64_t overflowMaximum = UINT64_C(0x7fefffffffffffff);

static __declspec(noinline) uint64_t X87Roundtrip64(uint64_t value)
{
    __asm {
        fld qword ptr value
        fstp qword ptr value
    }
    return value;
}

static __declspec(noinline) uint16_t X87CompareZero64(uint64_t value)
{
    uint16_t status;
    __asm {
        fld qword ptr value
        fcomp qword ptr binary64Zero
        fnstsw status
    }
    return status;
}

static __declspec(noinline) void X87Load64(uint64_t value)
{
    __asm { fld qword ptr value }
}

static __declspec(noinline) uint64_t X87Pop64(void)
{
    uint64_t value;
    __asm { fstp qword ptr value }
    return value;
}

/* Native result stores are FSTP qword directly to the caller's buffer. */
static __declspec(noinline) void X87Store64(uint64_t value, uint64_t *destination)
{
    __asm {
        fld qword ptr value
        mov eax,destination
        fstp qword ptr[eax]
    }
}

/* Whole00568471. Preserve unordered/zero and subnormal branches. */
__declspec(noinline) void CrtX87FrexpLive(uint64_t value,int32_t *exponent)
{
    uint64_t fraction;int32_t scale;uint16_t status=X87CompareZero64(value);
    if(status&0x4000u){ /* Native JZ includes unordered. */
        fraction=0;scale=0;
    }else if((value&UINT64_C(0x7ff0000000000000))==0&&
             (value&UINT64_C(0x000fffffffffffff))!=0){
        uint32_t negative=(X87CompareZero64(value)&0x100u)!=0;
        scale=-0x3fd;
        while((value&UINT64_C(0x0010000000000000))==0){value<<=1;--scale;}
        value&=~UINT64_C(0x0010000000000000);
        if(negative)value|=UINT64_C(0x8000000000000000);
        /* Native caller materializes this binary64 argument with FLD/FSTP
           before the set-exponent helper's own binary64 round trip. */
        value=X87Roundtrip64(value);
        CrtX87SetExponentLive(value,0);
        fraction=X87Pop64();
    }else{
        scale=(int32_t)((value>>52)&0x7ffu)-0x3fe;
        value=X87Roundtrip64(value);
        CrtX87SetExponentLive(value,0);
        fraction=X87Pop64();
    }
    /* Native loads ST0 before publishing the exponent. */
    X87Load64(fraction);
    *exponent=scale;
}

/* Whole0056820B. Native mask priority, saturation, underflow and inexact. */
__declspec(noinline) uint32_t CrtX87HandleMaskedError(uint32_t exceptions,uint64_t *result,uint32_t control)
{
    uint32_t remaining=exceptions&0x1fu;
    if((exceptions&8u)&&(control&1u)){
        CrtX87GenerateExceptions(1);remaining&=~8u;
    }else if((exceptions&4u)&&(control&4u)){
        CrtX87GenerateExceptions(4);remaining&=~4u;
    }else if((exceptions&1u)&&(control&8u)){
        uint32_t rounding=control&0xc00u;
        uint16_t status;
        uint64_t replacement;
        CrtX87GenerateExceptions(8);
        status=X87CompareZero64(*result);
        /* JA: positive, ordered. NaNs use the non-positive branch. */
        if(rounding==0x400u)replacement=(status&0x4100u)?overflowInfinity:overflowMaximum;
        else if(rounding==0x800u)replacement=(status&0x4100u)?overflowMaximum:overflowInfinity;
        else if(rounding==0xc00u)replacement=overflowMaximum;
        else replacement=overflowInfinity;
        if(status&0x4100u)replacement|=UINT64_C(0x8000000000000000);
        /* Native FLD/FSTP local followed by FLD/FSTP result. */
        replacement=X87Roundtrip64(replacement);
        X87Store64(replacement,result);
        remaining&=~1u;
    }else if((exceptions&2u)&&(control&0x10u)){
        uint32_t inexact=(exceptions&0x10u)!=0;
        uint64_t value=X87Roundtrip64(*result);
        if(X87CompareZero64(value)&0x4000u)inexact=1;
        else {
            int32_t scale;uint32_t negative;
            value=X87Roundtrip64(value); /* Native FLD/FSTP call argument. */
            CrtX87FrexpLive(value,&scale);
            value=X87Pop64();scale-=0x600;
            if(scale< -0x432){value=0;inexact=1;}
            else {
                negative=(X87CompareZero64(value)&0x100u)!=0;
                value=(value&UINT64_C(0x000fffffffffffff))|UINT64_C(0x0010000000000000);
                if(scale< -0x3fd){
                    int32_t shifts=-0x3fd-scale;
                    do {if(value&1u)inexact=1;value>>=1;}while(--shifts);
                }
                if(negative){
                    X87Load64(value);
                    __asm { fchs }
                    value=X87Pop64();
                }
            }
            X87Store64(value,result);
        }
        if(inexact)CrtX87GenerateExceptions(0x10u);
        remaining&=~2u;
    }
    if((exceptions&0x10u)&&(control&0x20u)){
        CrtX87GenerateExceptions(0x20u);remaining&=~0x10u;
    }
    return remaining==0;
}


_Static_assert(sizeof(CrtX87ControlSlot)==4 &&
    offsetof(CrtX87ControlSlot,upper)==2,"Native shared CW slot");

/* Whole00567575. Reuse the solved bits; perform the real partial store/load. */
__declspec(noinline) uint32_t CrtX87NormalizeControlLive(
    CrtX87ControlSlot *slot)
{
    const uint16_t normalized=CrtDefaultX87ControlWord(slot->original);
    slot->upper=normalized;
    __asm {
        mov eax,slot
        fldcw word ptr[eax+2]
    }
    return normalized;
}

/* Whole00568532. Waiting hardware read and solved signed result conversion. */
__declspec(noinline) int32_t CrtX87StatusWait(void)
{
    uint16_t status;
    __asm { fstsw status }
    return CrtX87StatusWord((int16_t)status);
}

/* Whole0056854F. Always execute both waiting read and control load. Native's
 * high scratch/mask-slot bits are discarded by its sole direct consumer. */
__declspec(noinline) int32_t CrtX87ControlWord(
    uint32_t value,uint32_t mask)
{
    uint16_t original,updated;
    int32_t result;
    __asm { fstcw original }
    result=CrtUpdateX87ControlWord((int16_t)original,value,mask,&updated);
    __asm { fldcw updated }
    return result;
}
