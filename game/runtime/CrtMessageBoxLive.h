#pragma once
#include <stdint.h>
#if defined(_WIN32) && defined(_M_IX86)
#define MessageApi __stdcall
#else
#define MessageApi
#endif
/* The untyped GetProcAddress result; it is cast before any call. */
typedef void (*WinProc)(void);
typedef int32_t (MessageApi *MessageBoxProc)(void *,const char *,const char *,uint32_t);
typedef void *(MessageApi *ActiveWindowProc)(void);
typedef void *(MessageApi *LastPopupProc)(void *);
typedef struct CrtMessageBoxContext {
    MessageBoxProc *messageBox; /* 0x012666E8 */
    ActiveWindowProc *activeWindow; /* 0x012666EC */
    LastPopupProc *lastPopup; /* 0x012666F0 */
    void *userData;
    void *(*loadLibrary)(void *,const char *); /* LoadLibraryA, IAT 0x0056F10C */
    WinProc (*getProc)(void *,void *,const char *); /* GetProcAddress, IAT 0x0056F118 */
} CrtMessageBoxContext;
int32_t CrtMessageBox(const CrtMessageBoxContext *c,const char *text,const char *caption,uint32_t flags); /* 0x00569C11 */
