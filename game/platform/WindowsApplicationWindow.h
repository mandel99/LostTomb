#pragma once

#include "runtime/ApplicationWindow.h"

/* Binds the typed application-window owner to the ANSI Win32 APIs used by the
   original x86 executable. */
void WindowsApplicationWindowOperationsInitialize(
    ApplicationWindowOperations *operations);
