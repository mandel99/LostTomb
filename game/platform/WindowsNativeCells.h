#pragma once

#include <stdint.h>

#include "scenario/SavedSceneStorage.h"

/* Diagnostic registry of the host storage that stands for native Pharaoh.exe
   addresses. The saved chunks resolve through SavedSceneNativeAddress; the
   other cells are registered where the host binds them. The registry lets a
   diagnostic run read LostTomb state by native address (for a state diff
   against the original process) and find two host copies of one native cell. */

void WindowsNativeCellRegister(uint32_t address, void *pointer,
    uint32_t bytes, const char *name);
void WindowsNativeCellsBindStorage(const SavedSceneStorage *storage);
/* Drops the binding when it still names this (released) storage. */
void WindowsNativeCellsUnbindStorage(const SavedSceneStorage *storage);

/* Host storage of `bytes` bytes at a native address, or NULL. */
void *WindowsNativeCellResolve(uint32_t address, uint32_t bytes);
/* The saved chunk storage of a native range only, or NULL. */
void *WindowsNativeCellResolveChunk(uint32_t address, uint32_t bytes);
/* Drop every registered cell whose name starts with `prefix` (its owner is
   being freed). */
void WindowsNativeCellsForget(const char *prefix);
/* "cellload IN": write a "cells" dump back into the host storage (records
   with found == 1 only). Returns the records written, -1 on a file error. */
int32_t WindowsNativeCellsLoad(const char *inPath);

/* "cells IN|OUT": IN has lines "address bytes"; OUT gets one record per line,
   u32 address, u32 bytes, u32 found, then `bytes` bytes (zero if missing). */
int32_t WindowsNativeCellsDump(const char *listPath, const char *outPath);

/* "celllist OUT": lines "address bytes name elementSize" for every saved
   chunk with storage (name "chunkN") and every registered cell. */
/* "cellhash IN|OUT": like Dump, but each record is u32 address, bytes,
   found and an FNV-1a hash of the bytes. */
int32_t WindowsNativeCellsHash(const char *listPath, const char *outPath);
int32_t WindowsNativeCellsList(const char *outPath);

/* "cellcheck OUT": the registry and the conflicts it finds, as text: two
   registered cells over one native range whose host pointers disagree, and a
   registered cell inside a saved chunk that is not the chunk's storage.
   Returns the conflict count. */
int32_t WindowsNativeCellsCheck(const char *outPath);
