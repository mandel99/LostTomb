#pragma once

#include "runtime/GraphicsStartup.h"

/* Installs the Win32, GDI and DirectDraw operations. Game-owned operations
   such as status reporting, display-mode state changes and warning resets are
   left for the startup host context to bind. */
void WindowsGraphicsBindPlatformOperations(
    GraphicsStartupOperations *operations);
