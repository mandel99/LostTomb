#ifndef PHARAOH_RUNTIME_CRT_ERROR_TRANSLATION_H
#define PHARAOH_RUNTIME_CRT_ERROR_TRANSLATION_H

#include <stdint.h>

/* The CRT's process-wide error cells, which every native owner shares. */
typedef struct PharaohCrtErrorState {
    uint32_t *dos_error;  /* 0x01266434 */
    int32_t *errno_value; /* 0x01266430 */
} PharaohCrtErrorState;

/* Native entry 0x005672C8: stores the Win32 error and maps it to CRT errno. */
void pharaoh_crt_error_from_win32(PharaohCrtErrorState *state,
                                  uint32_t win32_error);
int32_t pharaoh_crt_delete_file(PharaohCrtErrorState *state,
    const char *filename);
void pharaoh_crt_set_math_error(int32_t argument, int32_t *error_code);
uint32_t pharaoh_crt_math_hook_disabled(void);

#endif
