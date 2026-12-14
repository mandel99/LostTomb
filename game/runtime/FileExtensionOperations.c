#include "runtime/FileExtensionOperations.h"

void FileChangeExtension(FilePathState *state,
                                   char *path,
                                   const char extension[3])
{
    state->extension[0] = extension[0];
    state->extension[1] = extension[1];
    state->extension[2] = extension[2];
    FileReplaceExtension(state, path);
}

void FileReplaceExtension(FilePathState *state,
                                    char *path)
{
    while (*path != '\0') {
        if (*path == '.') {
            path[1] = state->extension[0];
            path[2] = state->extension[1];
            path[3] = state->extension[2];
            path[4] = '\0';
            return;
        }
        ++path;
    }
}

void FileRemoveExtension(char *path)
{
    while (*path != '\0') {
        if (*path == '.') {
            *path = '\0';
            return;
        }
        ++path;
    }
}

void FileAppendExtension(FilePathState *state,
                                   char *path)
{
    while (*path != '\0') {
        ++path;
    }
    path[0] = '.';
    path[1] = state->extension[0];
    path[2] = state->extension[1];
    path[3] = state->extension[2];
    path[4] = '\0';
}
