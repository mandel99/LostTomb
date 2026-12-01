#ifndef PHARAOH_MUSIC_CONFIG_LIVE_H
#define PHARAOH_MUSIC_CONFIG_LIVE_H
#include "pharaoh/runtime/music_manager.h"
#include "pharaoh/core/byte_tokenizer.h"
#include "pharaoh/runtime/crt_stream_open_dispatch.h"
#include "pharaoh/runtime/crt_integer_parse_live.h"
typedef struct PharaohMusicConfigLive {
    PharaohMusicManager *destination; /* ECX; AMBIENT affects this receiver */
    PharaohMusicManager *global_manager; /* E39180; other tracks go here */
    const uint8_t *drive; /* E38E62 */
    PharaohByteTokenizer *tokenizer;
    const PharaohCrtStreamOpenContext *open;
    const PharaohCrtIntegerParseLive *parse;
    char *(*read_line)(char *,int32_t,PharaohLegacyStream *); /* 561E4D, adapt FILE view */
    int32_t (*close)(PharaohLegacyStream *); /* 561994 */
    const char *config_path,*text_mode,*binary_mode; /* 5F9094,5F90A0,5763BC */
    const char *delimiters,*ambient_marker,*ambient_flag; /* 5F908C,5F9084,5F9080 */
    const char *local_format,*media_format; /* 5F9070,5F905C */
} PharaohMusicConfigLive;
void pharaoh_music_read_config_live(const PharaohMusicConfigLive *); /* 00539250 */
#endif
