/* QuickTime for Windows component glue linked into Pharaoh.exe. */
#include "runtime/CrtQuicktimeGlue.h"

#include <string.h>

#include "core/MemoryStrings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static const char quicktimeLibrary[] = "QuickTime.qts";

/* Complete typed translation of Pharaoh.exe 0x005603F0. */
void *QuicktimeLoadLibrary(void)
{
    char path[MAX_PATH];
    HMODULE module = GetModuleHandleA(quicktimeLibrary);
    char *cursor;

    if (module && GetModuleFileNameA(module, path, MAX_PATH))
        return LoadLibraryA(path);
    if (GetModuleFileNameA(NULL, path, MAX_PATH)) {
        for (cursor = path + strlen(path) - 1; cursor >= path; --cursor) {
            if (*cursor == '\\' || *cursor == '/') {
                cursor[1] = '\0';
                StringCopy(path + strlen(path), quicktimeLibrary);
                module = LoadLibraryA(path);
                if (module) return module;
                break;
            }
        }
    }
    if (!GetSystemDirectoryA(path, MAX_PATH)) return NULL;
    StringCopy(path + strlen(path), "\\");
    StringCopy(path + strlen(path), quicktimeLibrary);
    return LoadLibraryA(path);
}

/* Complete typed translation of Pharaoh.exe 0x00560360. */
void QuicktimeBind(QuickTimeGlue *glue)
{
    int loadedHere = 0;
    HMODULE module;

    if (!*glue->module) {
        *glue->module = QuicktimeLoadLibrary();
        if (!*glue->module) return;
        loadedHere = 1;
    }
    module = (HMODULE)*glue->module;
    *glue->callWithStorage = (void *)GetProcAddress(module, "_CallComponentFunctionWithStorage");
    if (*glue->callWithStorage) {
        *glue->callComponent = (void *)GetProcAddress(module, "_CallComponent");
        if (*glue->callComponent) {
            *glue->dispatcher = (QuickTimeDispatch)(void *)GetProcAddress(module,
                "theQuickTimeDispatcher");
            if (*glue->dispatcher) *glue->initialize = NULL;
        }
    }
    if (loadedHere) {
        FreeLibrary((HMODULE)*glue->module);
        *glue->module = NULL;
    }
}

/* Shared body of the selector stubs: run the pending initializer, then
   forward the selector and the caller's arguments to the dispatcher. */
int32_t QuicktimeCall(QuickTimeGlue *glue, uint32_t selector,
    const void *arguments)
{
    if (*glue->initialize) (*glue->initialize)();
    return (*glue->dispatcher)(selector, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x00560330. */
int32_t QuicktimeStub001d000a(QuickTimeGlue *glue, const void *arguments)
{
    return QuicktimeCall(glue, 0x001d000au, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x00560560. */
int32_t QuicktimeStub0002000c(QuickTimeGlue *glue, const void *arguments)
{
    return QuicktimeCall(glue, 0x0002000cu, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x00560580. */
int32_t QuicktimeStub00020023(QuickTimeGlue *glue, const void *arguments)
{
    return QuicktimeCall(glue, 0x00020023u, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005605A0. */
int32_t QuicktimeStub000200dd(QuickTimeGlue *glue, const void *arguments)
{
    return QuicktimeCall(glue, 0x000200ddu, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005605C0. */
int32_t QuicktimeStub0002018b(QuickTimeGlue *glue, const void *arguments)
{
    return QuicktimeCall(glue, 0x0002018bu, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005605E0. */
int32_t QuicktimeStub00010000(QuickTimeGlue *glue, const void *arguments)
{
    return QuicktimeCall(glue, 0x00010000u, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005602F0: builds the
   {0, 4, 7, value} selector record and calls stub 0x00010000 with
   (component, &record) as its stack arguments. */
int32_t QuicktimeCallSelectorRecord(QuickTimeGlue *glue,
    uint32_t component, uint32_t value)
{
    QuickTimeSelectorRecord record;
    uintptr_t arguments[2];

    record.flags = 0;
    record.parameterSize = 4;
    record.selector = 7;
    record.value = value;
    arguments[0] = component;
    arguments[1] = (uintptr_t)&record;
    return QuicktimeStub00010000(glue, arguments);
}
