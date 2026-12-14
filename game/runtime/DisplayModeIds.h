#pragma once
/* The screen resolution setting (SettingsFile.displayMode,
   0x00E38E68). The settings load picks 1 below the low and 2 below the
   medium primary screen width; the initial window geometry renders 2 at
   800x600 and 3 at 1024x768. This is not the pixel format 0x00E92DFC. */
typedef enum DisplayMode {
    DisplayMode640x480 = 1,
    DisplayMode800x600 = 2,
    DisplayMode1024x768 = 3
} DisplayMode;
