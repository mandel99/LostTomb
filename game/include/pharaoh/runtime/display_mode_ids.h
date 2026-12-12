#ifndef PHARAOH_RUNTIME_DISPLAY_MODE_IDS_H
#define PHARAOH_RUNTIME_DISPLAY_MODE_IDS_H
/* The screen resolution setting (PharaohSettingsFile.display_mode,
   0x00E38E68). The settings load picks 1 below the low and 2 below the
   medium primary screen width; the initial window geometry renders 2 at
   800x600 and 3 at 1024x768. This is not the pixel format 0x00E92DFC. */
typedef enum PharaohDisplayMode {
    DisplayMode640x480 = 1,
    DisplayMode800x600 = 2,
    DisplayMode1024x768 = 3
} PharaohDisplayMode;
#endif
