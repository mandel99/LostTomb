#include "core/X87Numeric.h"

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error These inherited-precision x87 owners require the configured MSVC Win32 target.
#endif

/* Exact binary64/32 constants read from pinned Ghidra memory. */
const double libraryProgressStep=0.047619047619047616;
const double abuSimbelProgressStep=0.017857142857142856;
static const double percentScale=100.0;
static const float chamberScale=4.0f;
static const float chamberPercent=100.0f;
static const double completedThreshold=99.900000000000006;

/* Complete typed reuse of CampaignScoreNumeric's conversion. Native0056133C
 * uses FSTCW/WAIT, RC=toward zero, FISTP qword, then restores the actual CW.
 * No binary64 intermediate or emulated register frame is introduced. */
__declspec(noinline) int64_t X87Truncate80(const Float80 *value)
{
    uint16_t original,truncate;
    int64_t result;
    __asm {
        mov eax,value
        fld tbyte ptr[eax]
        fstcw original
        fwait
        mov ax,original
        or ah,0ch
        mov truncate,ax
        fldcw truncate
        fistp qword ptr result
        fldcw original
    }
    return result;
}

/* Whole0056133C with the live ST(0) operand of every native caller (each
 * loads it and CALLs or JMPs here): FSTCW/WAIT, RC=toward zero, FISTP qword
 * pops the operand (0x00561355), then the actual CW is restored. */
__declspec(noinline) int64_t X87FtolLive(void)
{
    uint16_t original,truncate;
    int64_t result;
    __asm {
        fstcw original
        fwait
        mov ax,original
        or ah,0ch
        mov truncate,ax
        fldcw truncate
        fistp qword ptr result
        fldcw original
    }
    return result;
}

__declspec(noinline) int32_t X87ScaledProgress(
    int32_t stage, const double *step)
{
    Float80 value;
    __asm {
        fild stage
        mov eax,step
        fmul qword ptr[eax]
        fmul qword ptr percentScale
        fstp tbyte ptr value
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

/* Exact existing MonumentProgressPercent sequence; the native 99.9 comparison
 * precedes truncation. In particular, it is not an integer division formula. */
__declspec(noinline) int32_t X87TombPercent(int32_t sum,int32_t count)
{
    Float80 value;
    uint16_t status;
    __asm {
        fild count
        fmul dword ptr chamberScale
        fdivr dword ptr chamberPercent
        fimul sum
        fcom qword ptr completedThreshold
        fnstsw status
    }
    if (!(status&0x4100u)) {
        __asm {fstp st(0)}
        return 100;
    }
    __asm {fstp tbyte ptr value}
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

/* Native004683FF..00468410: integer inputs remain extended until __ftol.
 * A zero divisor keeps the original masked x87 invalid/divide behavior. */
__declspec(noinline) int32_t X87IntegerRatio(
    int32_t numerator, int32_t denominator)
{
    Float80 value;
    __asm {
        fild numerator
        fidiv denominator
        fstp tbyte ptr value
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

static const double fertilityScale=12.0,fertilityDivisor=96.0;

/* Native00476B0B..00476B38: retain FCOM's condition codes as well as __ftol. */
__declspec(noinline) int32_t X87FloodplainFertility(uint32_t fertility)
{
    Float80 value;
    uint16_t status;
    __asm {
        fild fertility
        fcom qword ptr percentScale
        fnstsw status
    }
    if (!(status&0x4100u)) {
        __asm {fstp tbyte ptr value}
    } else {
        __asm {
            fld qword ptr fertilityScale
            fdiv qword ptr fertilityDivisor
            fmul st(0),st(1)
            fstp tbyte ptr value
            fstp st(0)
        }
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

__declspec(noinline) int32_t X87I32MultiplyPair(
    int32_t input,const double *first,const double *second)
{
    Float80 value;
    __asm {
        fild input
        mov eax,first
        fmul qword ptr[eax]
        mov eax,second
        fmul qword ptr[eax]
        fstp tbyte ptr value
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

__declspec(noinline) int32_t X87I32DivideMultiply(
    int32_t input,const double *divisor,const double *scale)
{
    Float80 value;
    __asm {
        fild input
        mov eax,divisor
        fdiv qword ptr[eax]
        mov eax,scale
        fmul qword ptr[eax]
        fstp tbyte ptr value
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

/* Native486EFC..486F0A: FIDIV keeps the integer denominator's exact width. */
__declspec(noinline) int32_t X87ScaledIntegerRatio(
    int32_t numerator,int32_t denominator,const double *scale)
{
    Float80 value;
    __asm {
        fild numerator
        fidiv denominator
        mov eax,scale
        fmul qword ptr[eax]
        fstp tbyte ptr value
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

/* Native 0045A127..0045A133: all three operands are signed integers and
 * remain in inherited x87 precision until the shared truncating conversion. */
__declspec(noinline) int32_t X87I32RatioMultiply(
    int32_t numerator,int32_t denominator,int32_t multiplier)
{
    Float80 value;
    __asm {
        fild numerator
        fidiv denominator
        fimul multiplier
        fstp tbyte ptr value
    }
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

/* Reused route numeric primitives; inherited native x87 precision/rounding. */
uint32_t X87RouteLength(int32_t deltaX,int32_t deltaY)
{
    uint32_t result;
    /* Preserve the original extended multiply/add/sqrt sequence and its one
       binary32 spill. Native PC/RC are taken from the current hardware CW. */
    __asm {
        fild deltaY
        fild deltaX
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fsqrt
        fstp Dword ptr result
        fstp st(0)
        fstp st(0)
    }
    return result;
}

uint32_t X87RouteRatio(int32_t delta,uint32_t lengthBits)
{
    uint32_t result;
    __asm {
        fild delta
        fdiv Dword ptr lengthBits
        fstp Dword ptr result
    }
    return result;
}

void X87RouteCoordinate(int32_t origin,uint32_t ratioBits,int32_t distance,Float80 *raw80)
{
    /* Actual route origins are signed WORD coordinates. FILD(origin) is exact,
       as is the native Y-origin FILD then FSTP32/FLD32 for that domain. */
    __asm {
        fild origin
        fild distance
        fld Dword ptr ratioBits
        fmul st(0),st(1)
        fadd st(0),st(2)
        mov eax,raw80
        fstp tbyte ptr[eax]
        fstp st(0)
        fstp st(0)
    }
}

uint32_t X87RouteCompare(int32_t integer,uint32_t floatBits)
{
    uint16_t status;
    __asm {
        fild integer
        fcom Dword ptr floatBits
        fnstsw status
        fstp st(0)
    }
    return status&0x4500u;
}

int64_t X87SqrtTruncateI32(int32_t squared)
{
    Float80 value;
    __asm {
        fild squared
        fsqrt
        fstp tbyte ptr value
    }
    return X87Truncate80(&value);
}

__declspec(noinline) Float80 X87FromI32(int32_t value)
{
    Float80 result;
    __asm {
        fild value
        fstp tbyte ptr result
    }
    return result;
}

__declspec(noinline) Float80 X87FromDouble(double value)
{
    Float80 result;
    __asm {
        fld qword ptr value
        fstp tbyte ptr result
    }
    return result;
}

__declspec(noinline) Float80 X87Multiply80(Float80 first,Float80 second)
{
    Float80 result;
    __asm {
        fld tbyte ptr first
        fld tbyte ptr second
        fmulp st(1),st
        fstp tbyte ptr result
    }
    return result;
}

__declspec(noinline) Float80 X87Divide80(Float80 first,Float80 second)
{
    Float80 result;
    __asm {
        fld tbyte ptr first
        fld tbyte ptr second
        fdivp st(1),st
        fstp tbyte ptr result
    }
    return result;
}

__declspec(noinline) Float80 X87Subtract80(Float80 first,Float80 second)
{
    Float80 result;
    __asm {
        fld tbyte ptr first
        fld tbyte ptr second
        fsubp st(1),st
        fstp tbyte ptr result
    }
    return result;
}

__declspec(noinline) uint8_t X87CompareC0(Float80 first,Float80 second)
{
    uint16_t status;
    __asm {
        fld tbyte ptr second
        fld tbyte ptr first
        fcompp
        fnstsw status
    }
    return (uint8_t)((status>>8)&1u);
}
