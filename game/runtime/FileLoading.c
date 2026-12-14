#include "runtime/FileLoading.h"

int LoadRawFile(const FileReadContext *context,
                          const char *filename, void *destination)
{
    const FileReadOperations *operations = context->operations;
    ReadOnlyFile *file = operations->open(context->userData, filename);
    if (file == NULL) {
        return 0;
    }

    const size_t fileSize = operations->size(context->userData, file);
    (void)operations->read(context->userData, destination, 1, fileSize, file);
    operations->close(context->userData, file);
    return 1;
}
