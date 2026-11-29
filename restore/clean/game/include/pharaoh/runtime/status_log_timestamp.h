#ifndef PHARAOH_RUNTIME_STATUS_LOG_TIMESTAMP_H
#define PHARAOH_RUNTIME_STATUS_LOG_TIMESTAMP_H

#include "pharaoh/runtime/status_log_format.h"
#include "pharaoh/runtime/crt_calendar.h"

#include <stdint.h>

char *pharaoh_crt_write_two_digits(char *destination, int32_t value);
char *pharaoh_crt_format_broken_down_time(
    const PharaohCrtBrokenDownTime *time,
    char output[PHARAOH_STATUS_LOG_TIMESTAMP_TEXT_LENGTH]);

/* Typed replacement for native helper 0x004CE8E0; the unused context matches
   PharaohStatusLogFormatOperations.refresh_timestamp_text. */
void pharaoh_status_log_refresh_timestamp_text(void *user_data,
    char timestamp_text[PHARAOH_STATUS_LOG_TIMESTAMP_TEXT_LENGTH]);

#endif
