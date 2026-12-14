#pragma once

#include <stdint.h>

#pragma pack(push,1)
typedef struct Float80 {
    uint64_t mantissa;
    uint16_t exponentSign;
} Float80;
#pragma pack(pop)
_Static_assert(sizeof(Float80)==10,"native TBYTE");

/* Typed memory input replaces the native live ST(0) argument. The current
 * thread's real x87 control word remains an inherited machine input. */
int64_t X87Truncate80(const Float80 *value);
/* Whole0056133C (_ftol) with its native contract: it pops the operand its
 * caller left in ST(0) and returns the truncated signed 64-bit integer. */
int64_t X87FtolLive(void);
int32_t X87ScaledProgress(int32_t stage, const double *step);
int32_t X87TombPercent(int32_t sum, int32_t count);
int32_t X87IntegerRatio(int32_t numerator, int32_t denominator);
int32_t X87FloodplainFertility(uint32_t fertility);
int32_t X87I32MultiplyPair(int32_t value,const double *first,const double *second);
int32_t X87I32DivideMultiply(int32_t value,const double *divisor,const double *scale);

extern const double libraryProgressStep;
extern const double abuSimbelProgressStep;

int32_t X87ScaledIntegerRatio(int32_t numerator,int32_t denominator,const double *scale);
int32_t X87I32RatioMultiply(
    int32_t numerator,int32_t denominator,int32_t multiplier);

uint32_t X87RouteLength(int32_t deltaX,int32_t deltaY);
uint32_t X87RouteRatio(int32_t delta,uint32_t lengthBits);
void X87RouteCoordinate(int32_t origin,uint32_t ratioBits,
    int32_t distance,Float80 *value);
uint32_t X87RouteCompare(int32_t integer,uint32_t floatBits);

int64_t X87SqrtTruncateI32(int32_t squared);

/* Single x87 operations with the inherited precision and rounding. */
Float80 X87FromI32(int32_t value);
Float80 X87FromDouble(double value);
Float80 X87Multiply80(Float80 first,Float80 second);
Float80 X87Divide80(Float80 first,Float80 second);
Float80 X87Subtract80(Float80 first,Float80 second);
/* FCOMPP status C0: 1 when first < second (or unordered). */
uint8_t X87CompareC0(Float80 first,Float80 second);
