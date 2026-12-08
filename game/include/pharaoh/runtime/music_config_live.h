#ifndef PHARAOH_MUSIC_CONFIG_LIVE_H
#define PHARAOH_MUSIC_CONFIG_LIVE_H
#include "pharaoh/runtime/music_manager.h"
#include "pharaoh/core/byte_tokenizer.h"
#include "pharaoh/runtime/crt_stream_open_dispatch.h"
#include "pharaoh/runtime/crt_integer_parse_live.h"
typedef struct PharaohMusicConfigLive {
    PharaohMusicManager *destination; /* ECX; AMBIENT affects this receiver */
    PharaohMusicManager *global_manager; /* 0x00E39180; other tracks go here */
    const uint8_t *drive; /* 0x00E38E62 */
    PharaohByteTokenizer *tokenizer;
    const PharaohCrtStreamOpenContext *open;
    const PharaohCrtIntegerParseLive *parse;
    char *(*read_line)(char *,int32_t,PharaohLegacyStream *); /* fgets 0x00561E4D */
    int32_t (*close)(PharaohLegacyStream *); /* fclose 0x00561994 */
    const char *config_path; /* 0x005F9094 */
    const char *text_mode; /* 0x005F90A0 */
    const char *binary_mode; /* 0x005763BC */
    const char *delimiters; /* 0x005F908C */
    const char *ambient_marker; /* 0x005F9084 */
    const char *ambient_flag; /* 0x005F9080 */
    const char *local_format; /* 0x005F9070 */
    const char *media_format; /* 0x005F905C */
} PharaohMusicConfigLive;
void pharaoh_music_read_config_live(const PharaohMusicConfigLive *c); /* 0x00539250 */
#endif
