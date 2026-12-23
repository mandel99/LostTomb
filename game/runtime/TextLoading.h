#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    TextFileOpenFlags = 0x8000,
    TextPrimaryHeaderBytes = 0x1c,
    TextPrimaryIndexBytes = 8000,
    TextPrimaryGroupCount = 1000,
    TextPrimaryFixedBytes = 0x1f5c,
    TextMediaIndexBytes = 0x13898,
    TextErrorGroup = 5,
    TextErrorCaptionEntry = 0x89,
    TextErrorBodyEntry = 0x8a,
    TextErrorMessageBoxFlags = 0x40001
};

typedef struct TextGroupIndex {
    int32_t textOffset;
    uint32_t unobservedWord;
} TextGroupIndex;

_Static_assert(sizeof(TextGroupIndex) == 8,
               "language text group index record size");
_Static_assert(sizeof(TextGroupIndex) *
               TextPrimaryGroupCount ==
               TextPrimaryIndexBytes,
               "language text group index region size");

/* The file is a CRT descriptor; open returns -1 on failure. */
typedef struct TextFileOperations {
    int32_t (*open)(void *userData, const char *filename,
                    uint32_t openFlags);                     /* 0x00568EAB */
    uint32_t (*size)(void *userData, int32_t file);          /* 0x0056B1B6 */
    int32_t (*readText)(void *userData, int32_t file,
                         void *destination, uint32_t byteCount); /* 0x005660ED */
    void (*close)(void *userData, int32_t file);             /* 0x005647EB */
    void *(*allocate)(void *userData, uint32_t byteCount);  /* 0x00561A1D */
    void (*release)(void *userData, void *allocation);       /* 0x00561A2B */
} TextFileOperations;

/* The native catalog cells are separate globals. */
typedef struct TextCatalog {
    uint8_t *primaryHeader;              /* 0x00E36B78, 0x1C bytes */
    TextGroupIndex *primaryIndex; /* 0x00E34C38, 1000 groups */
    void **primaryText;                  /* 0x00E36C70 */
    uint8_t *mediaIndex;                 /* 0x00E209A0, 0x13898 bytes */
    void **mediaText;                    /* 0x00E36C74 */
} TextCatalog;

/* The MM index holds a 0x18-byte header, then the 80-byte message layouts
   (0x00E209B8). */
enum { MediaIndexHeaderBytes = 0x18 };
static inline uint8_t *TextCatalogMediaLayouts(const TextCatalog *catalog)
{
    return catalog->mediaIndex + MediaIndexHeaderBytes;
}

/* Host storage for the catalog cells. */
typedef struct TextCatalogStorage {
    uint8_t primaryHeader[TextPrimaryHeaderBytes];
    TextGroupIndex primaryIndex[TextPrimaryGroupCount];
    void *primaryText;
    uint8_t mediaIndex[TextMediaIndexBytes];
    void *mediaText;
} TextCatalogStorage;

typedef struct TextLoadContext {
    const TextFileOperations *operations;
    void *userData;
    TextCatalog *catalog;
} TextLoadContext;

typedef struct TextMediaMessageContext {
    const char *title, *subtitle, *body;
} TextMediaMessageContext;

/* Briefing0041A180 reads the final three DWORDs of the selected80-byte
 * media record, after its24-byte header. Native-valid message IDs are0..999. */
TextMediaMessageContext TextMediaMessage(
    const TextCatalog *catalog,int32_t messageId);

typedef struct TextSelection {
    const TextCatalog *catalog;
    const char *current;                  /* value of E20768 (primary) or E20764 (secondary) */
} TextSelection;

/* Native text pointer object: 0x004CBDB0 (thiscall) reads entries at +4 and
   the entry count at +0xC. */
typedef struct TextPointerTable {
    uint32_t native00;
    const char *const *entries;
    uint32_t native08;
    int32_t count;
} TextPointerTable;
_Static_assert(offsetof(TextPointerTable, entries) == 4 &&
    offsetof(TextPointerTable, count) == 0xC, "native text pointer object");

int LoadTextCatalogs(const TextLoadContext *context,
                               const char *primaryFilename,
                               const char *mediaFilename);
void TextSelect(TextSelection *selection, int32_t group,
                         int32_t entry);
void TextSelectSecondary(
    TextSelection *selection, int32_t group, int32_t entry);
int32_t FileLoadRetryPrompt(TextSelection *selection);
const char *TextPointerTableGet(
    const TextPointerTable *table, int32_t index);
