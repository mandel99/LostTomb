#ifndef PHARAOH_PLATFORM_DIRECTDRAW_IMPORT_H
#define PHARAOH_PLATFORM_DIRECTDRAW_IMPORT_H
#include <stdint.h>
struct _GUID;
struct IDirectDraw;
struct IUnknown;
#if defined(_MSC_VER)
#define PHARAOH_DDRAW_STDCALL __stdcall
#elif defined(__i386__) && defined(__GNUC__)
#define PHARAOH_DDRAW_STDCALL __attribute__((stdcall))
#else
#define PHARAOH_DDRAW_STDCALL
#endif
/* Exact imported DirectDrawCreate ABI; Windows supplies the actual implementation. */
typedef int32_t (PHARAOH_DDRAW_STDCALL *PharaohDirectDrawCreateProc)(struct _GUID *,struct IDirectDraw **,struct IUnknown *);
typedef struct PharaohDirectDrawImport {
    PharaohDirectDrawCreateProc const *create; /* IAT 0x0056F000 */
} PharaohDirectDrawImport;
int32_t pharaoh_directdraw_create_import(const PharaohDirectDrawImport *c,struct _GUID *guid,struct IDirectDraw **out,struct IUnknown *outer); /* 0x0055C0E0 */
#endif
