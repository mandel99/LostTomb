/* The mission speech file names of the speech screen 0x0041A850: one
 * 0x28-byte row per mission id under audio\voice\mission\ (0x005F90B8).
 * Rows 54-59 are empty in the executable. */
#include "pharaoh/ui/mission_speech_screen.h"

/* 0x00579804: the mission briefing speeches. */
const PharaohSpeechFileName pharaoh_mission_intro_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT] = {
    "200_mission.mp3", "201_mission.mp3", "202_mission.mp3",
    "203_mission.mp3", "204_mission.mp3", "205_mission.mp3",
    "206_mission.mp3", "207_mission.mp3", "208_mission.mp3",
    "209_mission.mp3", "210_mission.mp3", "211_mission.mp3",
    "212_mission.mp3", "213_mission.mp3", "214_mission.mp3",
    "215_mission.mp3", "216_mission.mp3", "217_mission.mp3",
    "218_mission.mp3", "219_mission.mp3", "220_mission.mp3",
    "221_mission.mp3", "222_mission.mp3", "223_mission.mp3",
    "224_mission.mp3", "225_mission.mp3", "226_mission.mp3",
    "227_mission.mp3", "228_mission.mp3", "229_mission.mp3",
    "230_mission.mp3", "231_mission.mp3", "232_mission.mp3",
    "233_mission.mp3", "234_mission.mp3", "235_mission.mp3",
    "236_mission.mp3", "237_mission.mp3", "C38_mission.mp3",
    "C39_mission.mp3", "C40_mission.mp3", "C41_mission.mp3",
    "C42_mission.mp3", "C43_mission.mp3", "C44_mission.mp3",
    "C45_mission.mp3", "C46_mission.mp3", "C47_mission.mp3",
    "C48_mission.mp3", "C49_mission.mp3", "C50_mission.mp3",
    "C51_mission.mp3", "C52_mission.mp3", "C53_mission.mp3",
};

/* 0x0057A164: the briefing speeches with classical names. */
const PharaohSpeechFileName pharaoh_mission_intro_classic_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT] = {
    "200_mission_classic.mp3", "201_mission.mp3", "202_mission_classic.mp3",
    "203_mission_classic.mp3", "204_mission_classic.mp3", "205_mission.mp3",
    "206_mission_classic.mp3", "207_mission_classic.mp3", "208_mission.mp3",
    "209_mission_classic.mp3", "210_mission_classic.mp3", "211_mission.mp3",
    "212_mission_classic.mp3", "213_mission_classic.mp3", "214_mission.mp3",
    "215_mission.mp3", "216_mission_classic.mp3", "217_mission_classic.mp3",
    "218_mission_classic.mp3", "219_mission.mp3", "220_mission_classic.mp3",
    "221_mission_classic.mp3", "222_mission_classic.mp3",
    "223_mission_classic.mp3", "224_mission_classic.mp3",
    "225_mission_classic.mp3", "226_mission_classic.mp3", "227_mission.mp3",
    "228_mission_classic.mp3", "229_mission_classic.mp3",
    "230_mission_classic.mp3", "231_mission.mp3", "232_mission_classic.mp3",
    "233_mission_classic.mp3", "234_mission_classic.mp3",
    "235_mission_classic.mp3", "236_mission.mp3", "237_mission_classic.mp3",
    "C38_mission.mp3", "C39_mission.mp3", "C40_mission.mp3",
    "C41_mission.mp3", "C42_mission.mp3", "C43_mission.mp3",
    "C44_mission.mp3", "C45_mission.mp3", "C46_mission_classic.mp3",
    "C47_mission.mp3", "C48_mission.mp3", "C49_mission.mp3",
    "C50_mission_classic.mp3", "C51_mission.mp3", "C52_mission.mp3",
    "C53_mission.mp3",
};

/* 0x0057AAC4: the victory speeches. */
const PharaohSpeechFileName pharaoh_mission_victory_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT] = {
    "200_victory.mp3", "201_victory.mp3", "202_victory.mp3",
    "203_victory.mp3", "204_victory.mp3", "205_victory.mp3",
    "206_victory.mp3", "207_victory.mp3", "208_victory.mp3",
    "209_victory.mp3", "210_victory.mp3", "211_victory.mp3",
    "212_victory.mp3", "213_victory.mp3", "214_victory.mp3",
    "215_victory.mp3", "216_victory.mp3", "217_victory.mp3",
    "218_victory.mp3", "219_victory.mp3", "220_victory.mp3",
    "221_victory.mp3", "222_victory.mp3", "223_victory.mp3",
    "224_victory.mp3", "225_victory.mp3", "226_victory.mp3",
    "227_victory.mp3", "228_victory.mp3", "229_victory.mp3",
    "230_victory.mp3", "231_victory.mp3", "232_victory.mp3",
    "233_victory.mp3", "234_victory.mp3", "235_victory.mp3",
    "236_victory.mp3", "237_victory.mp3", "C38_victory.mp3",
    "C39_victory.mp3", "C40_victory.mp3", "C41_victory.mp3",
    "C42_victory.mp3", "C43_victory.mp3", "C44_victory.mp3",
    "C45_victory.mp3", "C46_victory.mp3", "C47_victory.mp3",
    "C48_victory.mp3", "C49_victory.mp3", "C50_victory.mp3",
    "C51_victory.mp3", "C52_victory.mp3", "C53_victory.mp3",
};

/* 0x0057B424: the victory speeches with classical names. */
const PharaohSpeechFileName pharaoh_mission_victory_classic_speech_files[PHARAOH_MISSION_SPEECH_FILE_COUNT] = {
    "200_victory.mp3", "201_victory.mp3", "202_victory.mp3",
    "203_victory.mp3", "204_victory.mp3", "205_victory.mp3",
    "206_victory.mp3", "207_victory.mp3", "208_victory.mp3",
    "209_victory.mp3", "210_victory.mp3", "211_victory.mp3",
    "212_victory.mp3", "213_victory.mp3", "214_victory.mp3",
    "215_victory.mp3", "216_victory.mp3", "217_victory.mp3",
    "218_victory.mp3", "219_victory.mp3", "220_victory.mp3",
    "221_victory.mp3", "222_victory.mp3", "223_victory.mp3",
    "224_victory.mp3", "225_victory_classic.mp3", "226_victory.mp3",
    "227_victory.mp3", "228_victory_classic.mp3", "229_victory_classic.mp3",
    "230_victory.mp3", "231_victory.mp3", "232_victory.mp3",
    "233_victory.mp3", "234_victory.mp3", "235_victory.mp3",
    "236_victory.mp3", "237_victory.mp3", "C38_victory.mp3",
    "C39_victory.mp3", "C40_victory.mp3", "C41_victory.mp3",
    "C42_victory.mp3", "C43_victory.mp3", "C44_victory.mp3",
    "C45_victory.mp3", "C46_victory.mp3", "C47_victory.mp3",
    "C48_victory.mp3", "C49_victory.mp3", "C50_victory.mp3",
    "C51_victory.mp3", "C52_victory.mp3", "C53_victory.mp3",
};
