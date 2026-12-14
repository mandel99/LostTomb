#ifdef NDEBUG
#undef NDEBUG
#endif

#include "runtime/SoundFileTable.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>

typedef struct SoundFileTestMemory {
    bool failNextArrayAllocation;
    int32_t arraysAllocated;
    int32_t arraysReleased;
    int32_t buffersReleased;
} SoundFileTestMemory;

static SoundNameArray *AllocateArray(void *userData, int32_t count)
{
    SoundFileTestMemory *state = userData;
    size_t bytes;
    SoundNameArray *array;

    if (state->failNextArrayAllocation) {
        state->failNextArrayAllocation = false;
        return NULL;
    }
    bytes = offsetof(SoundNameArray, entries) +
        (size_t)count * sizeof(SoundNameEntry);
    array = malloc(bytes);
    if (array != NULL) {
        ++state->arraysAllocated;
    }
    return array;
}

static void ReleaseArray(void *userData, SoundNameArray *array)
{
    SoundFileTestMemory *state = userData;
    ++state->arraysReleased;
    free(array);
}

static void ReleaseBuffer(void *userData, void *buffer)
{
    SoundFileTestMemory *state = userData;
    ++state->buffersReleased;
    free(buffer);
}

int main(void)
{
    SoundFileTestMemory state = {false, 0, 0, 0};
    const SoundFileMemoryOperations memory = {
        &state, AllocateArray, ReleaseArray, ReleaseBuffer, NULL
    };
    SoundFileTable table;
    SoundNameEntry standalone;
    uint32_t liveTableBytes = 0;
    char *ownedBuffer;
    char borrowedBuffer;

    assert(SoundFileTableConstruct(&table, &liveTableBytes) ==
        &table);
    assert(liveTableBytes == 12u);
    assert(table.storage == NULL && table.count == 0 && table.capacity == 0);

    assert(SoundFileTableResize(&table, 3, &memory) == 1);
    assert(table.capacity == 3 && table.count == 0);
    assert(table.storage->allocationCount == 3);
    for (int32_t index = 0; index < 3; ++index) {
        assert(table.storage->entries[index].buffer == NULL);
        assert(table.storage->entries[index].ownsBuffer == 0u);
    }

    ownedBuffer = malloc(4);
    assert(ownedBuffer != NULL);
    table.storage->entries[0].buffer = ownedBuffer;
    table.storage->entries[0].ownsBuffer = 1u;
    table.storage->entries[1].buffer = &borrowedBuffer;
    table.storage->entries[1].ownsBuffer = 0u;
    table.count = 2;
    assert(SoundFileTableResize(&table, 2, &memory) == 1);
    assert(state.buffersReleased == 1);
    assert(state.arraysReleased == 1);
    assert(table.capacity == 2 && table.count == 0);
    assert(table.storage->allocationCount == 2);

    {
        SoundNameArray *oldStorage = table.storage;
        const int32_t oldCapacity = table.capacity;
        table.count = 1;
        assert(SoundFileTableResize(&table, 0, &memory) == 0);
        assert(table.storage == oldStorage && table.capacity == oldCapacity);
        assert(table.count == 1);
        assert(state.arraysReleased == 1);
    }

    state.failNextArrayAllocation = true;
    assert(SoundFileTableResize(&table, 4, &memory) == 0);
    assert(table.storage == NULL);
    assert(table.capacity == 2 && table.count == 1);
    assert(state.arraysReleased == 2);

    assert(SoundNameEntryConstruct(&standalone) == &standalone);
    assert(standalone.buffer == NULL && standalone.ownsBuffer == 0u);
    standalone.buffer = malloc(4);
    assert(standalone.buffer != NULL);
    standalone.ownsBuffer = 1u;
    SoundNameEntryDestroy(&standalone, &memory);
    assert(standalone.buffer == NULL && standalone.ownsBuffer == 1u);
    assert(state.buffersReleased == 2);

    SoundFileTableDestroy(&table, &liveTableBytes, &memory);
    assert(liveTableBytes == 0);
    return 0;
}
