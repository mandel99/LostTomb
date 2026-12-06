#ifndef PHARAOH_RUNTIME_CRT_FILE_LENGTH_H
#define PHARAOH_RUNTIME_CRT_FILE_LENGTH_H

#include "pharaoh/runtime/crt_lowio.h"

int32_t pharaoh_crt_file_length(PharaohCrtLowioState *state,
    uint32_t descriptor);

#endif
