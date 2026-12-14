#pragma once

#include <stdint.h>

/* MSVC 6 classic iostream (iostream.h) objects linked into Pharaoh.exe.
   Virtual calls go through typed slot tables; the native slots are
   __thiscall and are bound by the host. */
typedef struct CrtStreambuf CrtStreambuf;

typedef struct CrtStreambufVtable {
    void *(*scalarDelete)(CrtStreambuf *self, uint32_t flags);         /* +0x00 */
    int32_t (*sync)(CrtStreambuf *self);                                 /* +0x04 */
    void *slot08;
    int32_t (*seekoff)(CrtStreambuf *self, int32_t offset,
        int32_t direction, int32_t mode);                                       /* +0x0C */
    void *slot10;
    int32_t (*xsputn)(CrtStreambuf *self, const char *text, int32_t count); /* +0x14 */
    void *slot18;
    int32_t (*overflow)(CrtStreambuf *self, int32_t character);          /* +0x1C */
    int32_t (*underflow)(CrtStreambuf *self);                            /* +0x20 */
    int32_t (*pbackfail)(CrtStreambuf *self, int32_t character);         /* +0x24 */
} CrtStreambufVtable;

struct CrtStreambuf {
    const CrtStreambufVtable *vtable;
    int32_t allocated;       /* 0x04 _fAlloc */
    int32_t unbuffered;      /* 0x08 _fUnbuf */
    int32_t lastCharacter;  /* 0x0C */
    char *base;              /* 0x10 */
    char *ebuf;              /* 0x14 */
    char *pbase;             /* 0x18 */
    char *pptr;              /* 0x1C */
    char *epptr;             /* 0x20 */
    char *eback;             /* 0x24 */
    char *gptr;              /* 0x28 */
    char *egptr;             /* 0x2C */
};

typedef struct CrtStrstreambuf {
    CrtStreambuf streambuf;
    int32_t dynamic;                          /* 0x30 x_dynamic */
    int32_t minimum;                          /* 0x34 x_bufmin */
    int32_t constant;                         /* 0x38 */
    int32_t reserved3c;                      /* 0x3C */
    void *(*allocate)(int32_t size);          /* 0x40 x_alloc */
    void (*release)(void *buffer);            /* 0x44 x_free */
} CrtStrstreambuf;

typedef struct CrtIos {
    uintptr_t vtable;
    CrtStreambuf *bp;   /* 0x04 */
    uint32_t state;            /* 0x08 */
    uint32_t ispecial;         /* 0x0C */
    uint32_t ospecial;         /* 0x10 */
    uint32_t isfxSpecial;     /* 0x14 */
    uint32_t osfxSpecial;     /* 0x18 */
    int32_t delbuf;            /* 0x1C */
    void *tie;                 /* 0x20 */
    uint32_t flags;            /* 0x24 */
    int32_t precision;         /* 0x28 */
    char fill;                 /* 0x2C */
    uint8_t reserved2d[3];
    uint32_t width;            /* 0x30 */
} CrtIos;

/* Virtual-base table: entry 1 is the displacement of the ios subobject. */
typedef struct CrtVbtable {
    int32_t self;
    int32_t iosDisplacement;
} CrtVbtable;

typedef struct CrtOstream {
    const CrtVbtable *vbtable;   /* 0x00 */
    uint32_t reserved04;               /* 0x04 */
} CrtOstream;

typedef struct CrtIstream {
    const CrtVbtable *vbtable;   /* 0x00 */
    uint32_t reserved04;               /* 0x04 */
    uint32_t gcount;                    /* 0x08 */
} CrtIstream;

typedef struct CrtIostream {
    CrtIstream istream;          /* 0x00 */
    CrtOstream ostream;          /* 0x0C */
} CrtIostream;

/* A strstream: the iostream part, then its virtual ios base at +0x14. */
typedef struct CrtStrstream {
    CrtIostream iostream;        /* 0x00 */
    CrtIos ios;                  /* 0x14 */
} CrtStrstream;

typedef struct CrtIostreamHost {
    void *context;
    void *(*allocate)(void *context, uint32_t size);                    /* 0x00561A1D */
    void (*release)(void *context, void *pointer);                      /* 0x00561A2B */
    int32_t (*prefix)(void *context, CrtOstream *stream);        /* 0x00560BFD */
    int32_t (*sputc)(void *context, CrtStreambuf *buffer, int32_t character); /* 0x00560B2A */
    int32_t (*sputbackc)(void *context, CrtStreambuf *buffer, int32_t character); /* 0x00561178 */
    void (*syncGetArea)(void *context, CrtStreambuf *buffer);  /* 0x005608CC */
    int32_t (*flushFile)(void *context, void *file);                   /* 0x00562BEA */
    void *standardOutput;                                              /* 0x006049C0 */
    void *standardError;                                               /* 0x006049E0 */
    const CrtVbtable *strstreamIstreamVbtable;                 /* 0x00570578 */
    const CrtVbtable *strstreamOstreamVbtable;                 /* 0x00570570 */
    const CrtVbtable *ostreamVbtable;                           /* 0x0057058C */
    const CrtVbtable *istreamVbtable;                           /* 0x005705CC */
    const CrtVbtable *iostreamIstreamVbtable;                  /* 0x005705E4 */
    const CrtVbtable *iostreamOstreamVbtable;                  /* 0x005705DC */
    void (*streambufConstruct)(void *context, CrtStreambuf *buffer); /* 0x00560F02 */
    void (*streambufDestroy)(void *context, CrtStreambuf *buffer);   /* 0x00560F4B */
    void (*iosConstruct)(void *context, CrtIos *ios);           /* 0x005605FA */
    void (*iosInit)(void *context, CrtIos *ios, CrtStreambuf *buffer); /* 0x00560671 */
    void (*iosDestroy)(void *context, CrtIos *ios);             /* 0x00560648 */
    void (*ostreamVbaseDestroy)(void *context, void *atVbase);       /* 0x00560D87 */
    void (*istreamVbaseDestroy)(void *context, void *atVbase);       /* 0x0056123E */
} CrtIostreamHost;

CrtIos *CrtIosOf(void *object);
CrtIos *CrtIosScalarDelete(const CrtIostreamHost *host,
    CrtIos *ios, uint8_t flags);                                                /* 0x0056062C */
CrtStrstreambuf *CrtStrstreambufConstruct(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer);                                                   /* 0x005606A0 */
CrtStrstreambuf *CrtStrstreambufScalarDelete(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer, uint8_t flags);                                    /* 0x005606C6 */
void CrtStrstreambufDestroy(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer);                                                   /* 0x005606E2 */
int32_t CrtStrstreambufDoallocate(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer);                                                   /* 0x0056073C */
int32_t CrtStrstreambufOverflow(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer, int32_t character);                                /* 0x00560855 */
int32_t CrtStrstreambufSeekoff(const CrtIostreamHost *host,
    CrtStrstreambuf *buffer, int32_t offset, int32_t direction, uint32_t mode); /* 0x0056090C */
CrtIostream *CrtStrstreamConstruct(const CrtIostreamHost *host,
    CrtIostream *stream, int32_t mostDerived);                                 /* 0x005609DA */
void CrtStrstreamVbaseDestroy(const CrtIostreamHost *host,
    void *atVbase);                                                                   /* 0x00560A9B */
CrtOstream *CrtOstreamPutChar(const CrtIostreamHost *host,
    CrtOstream *stream, char character);                                        /* 0x00560AAE */
CrtOstream *CrtOstreamPutLong(const CrtIostreamHost *host,
    CrtOstream *stream, int32_t value);                                         /* 0x00560B4C */
void CrtOstreamSuffix(const CrtIostreamHost *host,
    CrtOstream *stream);                                                        /* 0x00560C26 */
CrtOstream *CrtOstreamPutString(const CrtIostreamHost *host,
    CrtOstream *stream, const char *text);                                      /* 0x00560CA6 */
CrtOstream *CrtOstreamConstruct(const CrtIostreamHost *host,
    CrtOstream *stream, CrtStreambuf *buffer, int32_t mostDerived);     /* 0x00560D22 */
CrtOstream *CrtOstreamWritepad(const CrtIostreamHost *host,
    CrtOstream *stream, const char *leader, const char *value);                 /* 0x00560D96 */
CrtStreambuf *CrtStreambufScalarDelete(const CrtIostreamHost *host,
    CrtStreambuf *buffer, uint8_t flags);                                       /* 0x00560F2F */
int32_t CrtStreambufDoallocate(const CrtIostreamHost *host,
    CrtStreambuf *buffer);                                                      /* 0x005610A7 */
void CrtStreambufSetb(const CrtIostreamHost *host, CrtStreambuf *buffer,
    char *base, char *ebuf, int32_t allocated);                                        /* 0x005610D4 */
int32_t CrtStreambufPbackfail(const CrtIostreamHost *host,
    CrtStreambuf *buffer, int32_t character);                                   /* 0x0056111C */
CrtIstream *CrtIstreamConstruct(const CrtIostreamHost *host,
    CrtIstream *stream, CrtStreambuf *buffer, int32_t mostDerived);     /* 0x005611C8 */
CrtIostream *CrtIostreamConstruct(const CrtIostreamHost *host,
    CrtIostream *stream, CrtStreambuf *buffer, int32_t mostDerived);    /* 0x00561278 */
void CrtIostreamVbaseDestroy(const CrtIostreamHost *host,
    void *atVbase);                                                                   /* 0x005612ED */
