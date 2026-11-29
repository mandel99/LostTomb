/* QuickTime for Windows component glue linked into Pharaoh.exe. */
#include "pharaoh/runtime/crt_quicktime_glue.h"

#include <string.h>

#include "pharaoh/core/memory_strings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static const char quicktime_library[] = "QuickTime.qts";

/* Complete typed translation of Pharaoh.exe 0x005603F0. */
void *pharaoh_quicktime_load_library(void)
{
    char path[MAX_PATH];
    HMODULE module = GetModuleHandleA(quicktime_library);
    char *cursor;

    if (module && GetModuleFileNameA(module, path, MAX_PATH))
        return LoadLibraryA(path);
    if (GetModuleFileNameA(NULL, path, MAX_PATH)) {
        for (cursor = path + strlen(path) - 1; cursor >= path; --cursor) {
            if (*cursor == '\\' || *cursor == '/') {
                cursor[1] = '\0';
                pharaoh_string_copy(path + strlen(path), quicktime_library);
                module = LoadLibraryA(path);
                if (module) return module;
                break;
            }
        }
    }
    if (!GetSystemDirectoryA(path, MAX_PATH)) return NULL;
    pharaoh_string_copy(path + strlen(path), "\\");
    pharaoh_string_copy(path + strlen(path), quicktime_library);
    return LoadLibraryA(path);
}

/* Complete typed translation of Pharaoh.exe 0x00560360. */
void pharaoh_quicktime_bind(PharaohQuickTimeGlue *glue)
{
    int loaded_here = 0;
    HMODULE module;

    if (!*glue->module) {
        *glue->module = pharaoh_quicktime_load_library();
        if (!*glue->module) return;
        loaded_here = 1;
    }
    module = (HMODULE)*glue->module;
    *glue->call_with_storage = (void *)GetProcAddress(module, "_CallComponentFunctionWithStorage");
    if (*glue->call_with_storage) {
        *glue->call_component = (void *)GetProcAddress(module, "_CallComponent");
        if (*glue->call_component) {
            *glue->dispatcher = (PharaohQuickTimeDispatch)(void *)GetProcAddress(module,
                "theQuickTimeDispatcher");
            if (*glue->dispatcher) *glue->initialize = NULL;
        }
    }
    if (loaded_here) {
        FreeLibrary((HMODULE)*glue->module);
        *glue->module = NULL;
    }
}

/* Shared body of the selector stubs: run the pending initializer, then
   forward the selector and the caller's arguments to the dispatcher. */
int32_t pharaoh_quicktime_call(PharaohQuickTimeGlue *glue, uint32_t selector,
    const void *arguments)
{
    if (*glue->initialize) (*glue->initialize)();
    return (*glue->dispatcher)(selector, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x00560330. */
int32_t pharaoh_quicktime_stub_001d000a(PharaohQuickTimeGlue *glue, const void *arguments)
{
    return pharaoh_quicktime_call(glue, 0x001d000au, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x00560560. */
int32_t pharaoh_quicktime_stub_0002000c(PharaohQuickTimeGlue *glue, const void *arguments)
{
    return pharaoh_quicktime_call(glue, 0x0002000cu, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x00560580. */
int32_t pharaoh_quicktime_stub_00020023(PharaohQuickTimeGlue *glue, const void *arguments)
{
    return pharaoh_quicktime_call(glue, 0x00020023u, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005605A0. */
int32_t pharaoh_quicktime_stub_000200dd(PharaohQuickTimeGlue *glue, const void *arguments)
{
    return pharaoh_quicktime_call(glue, 0x000200ddu, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005605C0. */
int32_t pharaoh_quicktime_stub_0002018b(PharaohQuickTimeGlue *glue, const void *arguments)
{
    return pharaoh_quicktime_call(glue, 0x0002018bu, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005605E0. */
int32_t pharaoh_quicktime_stub_00010000(PharaohQuickTimeGlue *glue, const void *arguments)
{
    return pharaoh_quicktime_call(glue, 0x00010000u, arguments);
}

/* Complete typed translation of Pharaoh.exe 0x005602F0: builds the
   {0, 4, 7, value} selector record and calls stub 0x00010000 with
   (component, &record) as its stack arguments. */
int32_t pharaoh_quicktime_call_selector_record(PharaohQuickTimeGlue *glue,
    uint32_t component, uint32_t value)
{
    PharaohQuickTimeSelectorRecord record;
    uintptr_t arguments[2];

    record.flags = 0;
    record.parameter_size = 4;
    record.selector = 7;
    record.value = value;
    arguments[0] = component;
    arguments[1] = (uintptr_t)&record;
    return pharaoh_quicktime_stub_00010000(glue, arguments);
}
