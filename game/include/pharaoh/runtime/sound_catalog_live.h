#ifndef PHARAOH_SOUND_CATALOG_LIVE_H
#define PHARAOH_SOUND_CATALOG_LIVE_H
#include "pharaoh/runtime/sound_effect_files.h"
typedef struct PharaohWalkerCatalogLive {
    uint32_t *channels; /* 0x00F54120, 165 DWORDs */
    const char *paths[51];
    /* paths[0] = 005FAB40: audio\wavs\hyena_r.wav */
    /* paths[1] = 005FAB24: audio\wavs\hyenaroam.wav */
    /* paths[2] = 005FAB0C: audio\wavs\hyenaatk.wav */
    /* paths[3] = 005FAAF4: audio\wavs\hyenadie.wav */
    /* paths[4] = 005FAADC: audio\wavs\lion_r.wav */
    /* paths[5] = 005FAAC4: audio\wavs\liondie.wav */
    /* paths[6] = 005FAAA8: audio\wavs\scorpion_r.wav */
    /* paths[7] = 005FAA8C: audio\wavs\scorpiondie.wav */
    /* paths[8] = 005FAA74: audio\wavs\asp_r.wav */
    /* paths[9] = 005FAA5C: audio\wavs\aspdie.wav */
    /* paths[10] = 005FAA40: audio\wavs\ostrich_r.wav */
    /* paths[11] = 005FAA24: audio\wavs\ostrichroam.wav */
    /* paths[12] = 005FAA08: audio\wavs\ostrichdie.wav */
    /* paths[13] = 005FA9EC: audio\wavs\ostrichrun.wav */
    /* paths[14] = 005C92A8: audio\wavs\antelop_r.wav */
    /* paths[15] = 005FA9D0: audio\wavs\anteloproam.wav */
    /* paths[16] = 005FA9B4: audio\wavs\antelopdie.wav */
    /* paths[17] = 005FA998: audio\wavs\anteloprun.wav */
    /* paths[18] = 005FA980: audio\wavs\hippo_r.wav */
    /* paths[19] = 005FA968: audio\wavs\hippoatk.wav */
    /* paths[20] = 005FA950: audio\wavs\hippodie.wav */
    /* paths[21] = 005FA938: audio\wavs\croc_r.wav */
    /* paths[22] = 005FA920: audio\wavs\crocatk.wav */
    /* paths[23] = 005FA908: audio\wavs\crocdie.wav */
    /* paths[24] = 005C92E0: audio\wavs\bird_r.wav */
    /* paths[25] = 005FA8F0: audio\wavs\birdroam.wav */
    /* paths[26] = 005FA8D8: audio\wavs\birddie.wav */
    /* paths[27] = 005FA8BC: audio\wavs\sentry_atk.wav */
    /* paths[28] = 005FA8A0: audio\wavs\police_atk.wav */
    /* paths[29] = 005FA888: audio\wavs\arch_atk.wav */
    /* paths[30] = 005FA86C: audio\wavs\spear_atk.wav */
    /* paths[31] = 005FA850: audio\wavs\chariot_atk.wav */
    /* paths[32] = 005FA834: audio\wavs\chariot_die.wav */
    /* paths[33] = 005FA818: audio\wavs\hunt_ant_atk.wav */
    /* paths[34] = 005FA7FC: audio\wavs\hunt_ost_atk.wav */
    /* paths[35] = 005FA7DC: audio\wavs\hunt_bird_atk.wav */
    /* paths[36] = 005FA7C0: audio\wavs\sword_atk.wav */
    /* paths[37] = 005FA7A4: audio\wavs\ship_arrow.wav */
    /* paths[38] = 005FA78C: audio\wavs\ship_die.wav */
    /* paths[39] = 005FA778: audio\wavs\die1.wav */
    /* paths[40] = 005FA764: audio\wavs\die2.wav */
    /* paths[41] = 005FA750: audio\wavs\die3.wav */
    /* paths[42] = 005FA73C: audio\wavs\die4.wav */
    /* paths[43] = 005FA728: audio\wavs\die5.wav */
    /* paths[44] = 005FA714: audio\wavs\die6.wav */
    /* paths[45] = 005FA700: audio\wavs\die7.wav */
    /* paths[46] = 005FA6EC: audio\wavs\die8.wav */
    /* paths[47] = 005FA6D4: audio\wavs\dieg1.wav */
    /* paths[48] = 005FA6BC: audio\wavs\dieg2.wav */
    /* paths[49] = 005FA6A4: audio\wavs\dieg3.wav */
    /* paths[50] = 005FA68C: audio\wavs\dieg4.wav */
    const PharaohSoundFileIdLoadContext *load;
} PharaohWalkerCatalogLive;
void pharaoh_walker_sound_initialize_catalog(const PharaohWalkerCatalogLive *); /* 0053B130 */
typedef struct PharaohPhraseCatalogLive {
    uint32_t *channels; /* 0x00F54550, 6 x 12 DWORDs */
    const char *paths[48];
    /* paths[0] = 005FB154: audio\wavs\desert_r.wav */
    /* paths[1] = 005FB13C: audio\wavs\desert1.wav */
    /* paths[2] = 005FB124: audio\wavs\desert2.wav */
    /* paths[3] = 005FB10C: audio\wavs\desert3.wav */
    /* paths[4] = 005FB0F4: audio\wavs\desert4.wav */
    /* paths[5] = 005FB0DC: audio\wavs\desert5.wav */
    /* paths[6] = 005FB0C4: audio\wavs\desert6.wav */
    /* paths[7] = 005FB0AC: audio\wavs\desert7.wav */
    /* paths[8] = 005FB094: audio\wavs\water_r.wav */
    /* paths[9] = 005FB07C: audio\wavs\water1.wav */
    /* paths[10] = 005FB064: audio\wavs\water2.wav */
    /* paths[11] = 005FB04C: audio\wavs\water3.wav */
    /* paths[12] = 005FB034: audio\wavs\water4.wav */
    /* paths[13] = 005FB01C: audio\wavs\water5.wav */
    /* paths[14] = 005FB004: audio\wavs\water6.wav */
    /* paths[15] = 005FAFEC: audio\wavs\water7.wav */
    /* paths[16] = 005FAFD4: audio\wavs\rock_r.wav */
    /* paths[17] = 005FAFBC: audio\wavs\rock1.wav */
    /* paths[18] = 005FAFA4: audio\wavs\rock2.wav */
    /* paths[19] = 005FAF8C: audio\wavs\rock3.wav */
    /* paths[20] = 005FAF74: audio\wavs\rock4.wav */
    /* paths[21] = 005FAF5C: audio\wavs\rock5.wav */
    /* paths[22] = 005FAF44: audio\wavs\rock6.wav */
    /* paths[23] = 005FAF2C: audio\wavs\rock7.wav */
    /* paths[24] = 005FAF14: audio\wavs\farm_r.wav */
    /* paths[25] = 005FAEFC: audio\wavs\farm1.wav */
    /* paths[26] = 005FAEE4: audio\wavs\farm2.wav */
    /* paths[27] = 005FAECC: audio\wavs\farm3.wav */
    /* paths[28] = 005FAEB4: audio\wavs\farm4.wav */
    /* paths[29] = 005FAE9C: audio\wavs\farm5.wav */
    /* paths[30] = 005FAE84: audio\wavs\farm6.wav */
    /* paths[31] = 005FAE6C: audio\wavs\farm7.wav */
    /* paths[32] = 005FAE54: audio\wavs\flood_r.wav */
    /* paths[33] = 005FAE3C: audio\wavs\flood1.wav */
    /* paths[34] = 005FAE24: audio\wavs\flood2.wav */
    /* paths[35] = 005FAE0C: audio\wavs\flood3.wav */
    /* paths[36] = 005FADF4: audio\wavs\flood4.wav */
    /* paths[37] = 005FADDC: audio\wavs\flood5.wav */
    /* paths[38] = 005FADC4: audio\wavs\flood6.wav */
    /* paths[39] = 005FADAC: audio\wavs\flood7.wav */
    /* paths[40] = 005FAD94: audio\wavs\forest_r.wav */
    /* paths[41] = 005FAD7C: audio\wavs\forest1.wav */
    /* paths[42] = 005FAD64: audio\wavs\forest2.wav */
    /* paths[43] = 005FAD4C: audio\wavs\forest3.wav */
    /* paths[44] = 005FAD34: audio\wavs\forest4.wav */
    /* paths[45] = 005FAD1C: audio\wavs\forest5.wav */
    /* paths[46] = 005FAD04: audio\wavs\forest6.wav */
    /* paths[47] = 005FACEC: audio\wavs\forest7.wav */
    void (*bind)(int32_t,const char *,int32_t); /* 0053BC80 */
} PharaohPhraseCatalogLive;
void pharaoh_phrase_sound_initialize_catalog(const PharaohPhraseCatalogLive *); /* 0053BCF0 */
#endif
