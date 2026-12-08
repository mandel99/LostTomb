#ifndef PHARAOH_RUNTIME_CRT_MESSAGE_BOX_LIVE_H
#define PHARAOH_RUNTIME_CRT_MESSAGE_BOX_LIVE_H
#include <stdint.h>
#if defined(_WIN32) && defined(_M_IX86)
#define PHARAOH_MESSAGE_API __stdcall
#else
#define PHARAOH_MESSAGE_API
#endif
/* The untyped GetProcAddress result; it is cast before any call. */
typedef void (*PharaohWinProc)(void);
typedef int32_t (PHARAOH_MESSAGE_API *PharaohMessageBoxProc)(void *,const char *,const char *,uint32_t);
typedef void *(PHARAOH_MESSAGE_API *PharaohActiveWindowProc)(void);
typedef void *(PHARAOH_MESSAGE_API *PharaohLastPopupProc)(void *);
typedef struct PharaohCrtMessageBoxContext {
    PharaohMessageBoxProc *message_box; /* 0x012666E8 */
    PharaohActiveWindowProc *active_window; /* 0x012666EC */
    PharaohLastPopupProc *last_popup; /* 0x012666F0 */
    void *user_data;
    void *(*load_library)(void *,const char *); /* LoadLibraryA, IAT 0x0056F10C */
    PharaohWinProc (*get_proc)(void *,void *,const char *); /* GetProcAddress, IAT 0x0056F118 */
} PharaohCrtMessageBoxContext;
int32_t pharaoh_crt_message_box(const PharaohCrtMessageBoxContext *c,const char *text,const char *caption,uint32_t flags); /* 0x00569C11 */
#endif
