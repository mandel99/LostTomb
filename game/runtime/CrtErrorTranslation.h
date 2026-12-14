#pragma once

#include <stdint.h>

/* The CRT's process-wide error cells, which every native owner shares. */
typedef struct CrtErrorState {
    uint32_t *dosError;  /* 0x01266434 */
    int32_t *errnoValue; /* 0x01266430 */
} CrtErrorState;

/* Native entry 0x005672C8: stores the Win32 error and maps it to CRT errno. */
void CrtErrorFromWin32(CrtErrorState *state,
                                  uint32_t win32Error);
int32_t CrtDeleteFile(CrtErrorState *state,
    const char *filename);
void CrtSetMathError(int32_t argument, int32_t *errorCode);
uint32_t CrtMathHookDisabled(void);
