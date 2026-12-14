#pragma once

#include "runtime/FilePathState.h"

/* Native entry 0x004CE310 copies three caller bytes into the persistent
   extension state, then applies the native replacement operation. */
void FileChangeExtension(FilePathState *state,
                                   char *path,
                                   const char extension[3]);

/* Native entry 0x004CE370 replaces the three bytes after the first dot when
   one exists, and writes a NUL one byte after them. */
void FileReplaceExtension(FilePathState *state,
                                    char *path);

/* Native entry 0x004CE3A0 truncates a path at its first dot. */
void FileRemoveExtension(char *path);

/* Native entry 0x004CE3C0 appends dot, three stored extension bytes, and NUL. */
void FileAppendExtension(FilePathState *state,
                                   char *path);
