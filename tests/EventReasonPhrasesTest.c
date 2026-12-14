#include "runtime/EventReasonPhrases.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) abort(); } while (0)

typedef struct FakeReasonPhraseRuntime {
    char fileText[EventReasonTextBufferBytes];
    int32_t loadResult;
    int32_t promptResult;
    uint32_t promptCalls;
    uint32_t reportCalls;
    const char *lastMessage;
    const char *lastTitle;
    const char *lastStatus;
    void *expectedOwner;
} FakeReasonPhraseRuntime;

static int32_t FakeLoadTextFile(void *userData, const char *filename,
    char *destination, uint32_t capacity, int32_t mode)
{
    FakeReasonPhraseRuntime *runtime = userData;
    CHECK(strcmp(filename, "auto reason phrases.txt") == 0);
    CHECK(capacity == EventReasonTextBufferBytes);
    CHECK(mode == 0);
    if (runtime->loadResult != 0) {
        memcpy(destination, runtime->fileText, strlen(runtime->fileText) + 1);
    }
    return runtime->loadResult;
}

static int32_t FakeTextFileSize(void *userData, const char *filename)
{
    FakeReasonPhraseRuntime *runtime = userData;
    CHECK(strcmp(filename, "auto reason phrases.txt") == 0);
    return (int32_t)strlen(runtime->fileText);
}

static int32_t FakeShowYesNo(void *userData, void *ownerWindow,
    const char *message, const char *title)
{
    FakeReasonPhraseRuntime *runtime = userData;
    CHECK(ownerWindow == runtime->expectedOwner);
    ++runtime->promptCalls;
    runtime->lastMessage = message;
    runtime->lastTitle = title;
    return runtime->promptResult;
}

static void FakeReportStatus(void *userData, const char *message)
{
    FakeReasonPhraseRuntime *runtime = userData;
    ++runtime->reportCalls;
    runtime->lastStatus = message;
}

static void MakeCompleteTableFile(FakeReasonPhraseRuntime *runtime)
{
    size_t used = 0;
    for (uint32_t row = 0; row < EventReasonPhraseRows; ++row) {
        int written = snprintf(runtime->fileText + used,
            sizeof(runtime->fileText) - used, "{");
        CHECK(written > 0);
        used += (size_t)written;
        for (uint32_t column = 0;
             column < EventReasonPhraseColumns; ++column) {
            if (row == 0 && column == 0) {
                written = snprintf(runtime->fileText + used,
                    sizeof(runtime->fileText) - used, "-1,");
            } else {
                written = snprintf(runtime->fileText + used,
                    sizeof(runtime->fileText) - used, "%u,", column);
            }
            CHECK(written > 0);
            used += (size_t)written;
        }
        written = snprintf(runtime->fileText + used,
            sizeof(runtime->fileText) - used, "}\n");
        CHECK(written > 0);
        used += (size_t)written;
    }
}

static EventReasonPhraseOperations MakeOperations(
    FakeReasonPhraseRuntime *runtime)
{
    const EventReasonPhraseOperations operations = {
        runtime,
        FakeLoadTextFile,
        FakeTextFileSize,
        FakeShowYesNo,
        FakeReportStatus
    };
    return operations;
}

static void TestLoadsAllNativeTableCells(void)
{
    FakeReasonPhraseRuntime runtime = {0};
    runtime.loadResult = 1;
    MakeCompleteTableFile(&runtime);
    EventReasonPhraseOperations operations = MakeOperations(&runtime);
    char scratch[EventReasonTextBufferBytes];
    EventReasonPhraseTable table = {0};
    char ownerToken;
    EventReasonPhraseContext context = {
        scratch, EventReasonTextBufferBytes, &ownerToken,
        &table, &operations
    };
    runtime.expectedOwner = context.ownerWindow;

    CHECK(EventReasonPhrasesLoad(&context) == 1);
    CHECK(runtime.promptCalls == 0);
    CHECK(runtime.reportCalls == 1);
    CHECK(strcmp(runtime.lastStatus, " OK: reason table loaded") == 0);
    CHECK(table.value[0][0] == 255);
    CHECK(table.value[0][35] == 35);
    CHECK(table.value[53][0] == 0);
    CHECK(table.value[53][35] == 35);
}

static void TestDeclinedInvalidRowCount(void)
{
    FakeReasonPhraseRuntime runtime = {0};
    runtime.loadResult = 1;
    runtime.promptResult = 7;
    memcpy(runtime.fileText, "{1,}\n", sizeof("{1,}\n"));
    EventReasonPhraseOperations operations = MakeOperations(&runtime);
    char scratch[EventReasonTextBufferBytes];
    EventReasonPhraseTable table = {0};
    char ownerToken;
    EventReasonPhraseContext context = {
        scratch, EventReasonTextBufferBytes, &ownerToken,
        &table, &operations
    };
    runtime.expectedOwner = context.ownerWindow;

    CHECK(EventReasonPhrasesLoad(&context) == 0);
    CHECK(runtime.promptCalls == 1);
    CHECK(strcmp(runtime.lastTitle, "reason phrase data invalid") == 0);
    CHECK(strstr(runtime.lastMessage,
        "ERR: reason file has too many lines, expected 54") != NULL);
    CHECK(runtime.reportCalls == 1);
}

static void TestMissingFileReportsNativeStatus(void)
{
    FakeReasonPhraseRuntime runtime = {0};
    EventReasonPhraseOperations operations = MakeOperations(&runtime);
    char scratch[EventReasonTextBufferBytes];
    EventReasonPhraseTable table = {0};
    EventReasonPhraseContext context = {
        scratch, EventReasonTextBufferBytes, NULL, &table,
        &operations
    };

    CHECK(EventReasonPhrasesLoad(&context) == 0);
    CHECK(runtime.promptCalls == 0);
    CHECK(strcmp(runtime.lastStatus,
        "ERR:No auto reason phrases file") == 0);
}

static void TestMissingSpareBufferReportsNativeStatus(void)
{
    FakeReasonPhraseRuntime runtime = {0};
    EventReasonPhraseOperations operations = MakeOperations(&runtime);
    EventReasonPhraseTable table = {0};
    EventReasonPhraseContext context = {
        NULL, EventReasonTextBufferBytes, NULL, &table,
        &operations
    };

    CHECK(EventReasonPhrasesLoad(&context) == 0);
    CHECK(runtime.reportCalls == 1);
    CHECK(strcmp(runtime.lastStatus,
        "ERR:no spare screen for reason table") == 0);
}

int main(void)
{
    TestLoadsAllNativeTableCells();
    TestDeclinedInvalidRowCount();
    TestMissingFileReportsNativeStatus();
    TestMissingSpareBufferReportsNativeStatus();
    return 0;
}
