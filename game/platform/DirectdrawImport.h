#pragma once
#include <stdint.h>
struct _GUID;
struct IDirectDraw;
struct IUnknown;
#if defined(_MSC_VER)
#define DdrawStdcall __stdcall
#elif defined(__i386__) && defined(__GNUC__)
#define DdrawStdcall __attribute__((stdcall))
#else
#define DdrawStdcall
#endif
/* Exact imported DirectDrawCreate ABI; Windows supplies the actual implementation. */
typedef int32_t (DdrawStdcall *DirectDrawCreateProc)(struct _GUID *,struct IDirectDraw **,struct IUnknown *);
typedef struct DirectDrawImport {
    DirectDrawCreateProc const *create; /* IAT 0x0056F000 */
} DirectDrawImport;
int32_t DirectdrawCreateImport(const DirectDrawImport *c,struct _GUID *guid,struct IDirectDraw **out,struct IUnknown *outer); /* 0x0055C0E0 */
