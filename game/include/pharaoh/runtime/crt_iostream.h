#ifndef PHARAOH_RUNTIME_CRT_IOSTREAM_H
#define PHARAOH_RUNTIME_CRT_IOSTREAM_H

#include <stdint.h>

/* MSVC 6 classic iostream (iostream.h) objects linked into Pharaoh.exe.
   Virtual calls go through typed slot tables; the native slots are
   __thiscall and are bound by the host. */
typedef struct PharaohCrtStreambuf PharaohCrtStreambuf;

typedef struct PharaohCrtStreambufVtable {
    void *(*scalar_delete)(PharaohCrtStreambuf *self, uint32_t flags);         /* +0x00 */
    int32_t (*sync)(PharaohCrtStreambuf *self);                                 /* +0x04 */
    void *slot_08;
    int32_t (*seekoff)(PharaohCrtStreambuf *self, int32_t offset,
        int32_t direction, int32_t mode);                                       /* +0x0C */
    void *slot_10;
    int32_t (*xsputn)(PharaohCrtStreambuf *self, const char *text, int32_t count); /* +0x14 */
    void *slot_18;
    int32_t (*overflow)(PharaohCrtStreambuf *self, int32_t character);          /* +0x1C */
    int32_t (*underflow)(PharaohCrtStreambuf *self);                            /* +0x20 */
    int32_t (*pbackfail)(PharaohCrtStreambuf *self, int32_t character);         /* +0x24 */
} PharaohCrtStreambufVtable;

struct PharaohCrtStreambuf {
    const PharaohCrtStreambufVtable *vtable;
    int32_t allocated;       /* 0x04 _fAlloc */
    int32_t unbuffered;      /* 0x08 _fUnbuf */
    int32_t last_character;  /* 0x0C */
    char *base;              /* 0x10 */
    char *ebuf;              /* 0x14 */
    char *pbase;             /* 0x18 */
    char *pptr;              /* 0x1C */
    char *epptr;             /* 0x20 */
    char *eback;             /* 0x24 */
    char *gptr;              /* 0x28 */
    char *egptr;             /* 0x2C */
};

typedef struct PharaohCrtStrstreambuf {
    PharaohCrtStreambuf streambuf;
    int32_t dynamic;                          /* 0x30 x_dynamic */
    int32_t minimum;                          /* 0x34 x_bufmin */
    int32_t constant;                         /* 0x38 */
    int32_t reserved_3c;                      /* 0x3C */
    void *(*allocate)(int32_t size);          /* 0x40 x_alloc */
    void (*release)(void *buffer);            /* 0x44 x_free */
} PharaohCrtStrstreambuf;

typedef struct PharaohCrtIos {
    uintptr_t vtable;
    PharaohCrtStreambuf *bp;   /* 0x04 */
    uint32_t state;            /* 0x08 */
    uint32_t ispecial;         /* 0x0C */
    uint32_t ospecial;         /* 0x10 */
    uint32_t isfx_special;     /* 0x14 */
    uint32_t osfx_special;     /* 0x18 */
    int32_t delbuf;            /* 0x1C */
    void *tie;                 /* 0x20 */
    uint32_t flags;            /* 0x24 */
    int32_t precision;         /* 0x28 */
    char fill;                 /* 0x2C */
    uint8_t reserved_2d[3];
    uint32_t width;            /* 0x30 */
} PharaohCrtIos;

/* Virtual-base table: entry 1 is the displacement of the ios subobject. */
typedef struct PharaohCrtVbtable {
    int32_t self;
    int32_t ios_displacement;
} PharaohCrtVbtable;

typedef struct PharaohCrtOstream {
    const PharaohCrtVbtable *vbtable;   /* 0x00 */
    uint32_t reserved_04;               /* 0x04 */
} PharaohCrtOstream;

typedef struct PharaohCrtIstream {
    const PharaohCrtVbtable *vbtable;   /* 0x00 */
    uint32_t reserved_04;               /* 0x04 */
    uint32_t gcount;                    /* 0x08 */
} PharaohCrtIstream;

typedef struct PharaohCrtIostream {
    PharaohCrtIstream istream;          /* 0x00 */
    PharaohCrtOstream ostream;          /* 0x0C */
} PharaohCrtIostream;

/* A strstream: the iostream part, then its virtual ios base at +0x14. */
typedef struct PharaohCrtStrstream {
    PharaohCrtIostream iostream;        /* 0x00 */
    PharaohCrtIos ios;                  /* 0x14 */
} PharaohCrtStrstream;

typedef struct PharaohCrtIostreamHost {
    void *context;
    void *(*allocate)(void *context, uint32_t size);                    /* 0x00561A1D */
    void (*release)(void *context, void *pointer);                      /* 0x00561A2B */
    int32_t (*prefix)(void *context, PharaohCrtOstream *stream);        /* 0x00560BFD */
    int32_t (*sputc)(void *context, PharaohCrtStreambuf *buffer, int32_t character); /* 0x00560B2A */
    int32_t (*sputbackc)(void *context, PharaohCrtStreambuf *buffer, int32_t character); /* 0x00561178 */
    void (*sync_get_area)(void *context, PharaohCrtStreambuf *buffer);  /* 0x005608CC */
    int32_t (*flush_file)(void *context, void *file);                   /* 0x00562BEA */
    void *standard_output;                                              /* 0x006049C0 */
    void *standard_error;                                               /* 0x006049E0 */
    const PharaohCrtVbtable *strstream_istream_vbtable;                 /* 0x00570578 */
    const PharaohCrtVbtable *strstream_ostream_vbtable;                 /* 0x00570570 */
    const PharaohCrtVbtable *ostream_vbtable;                           /* 0x0057058C */
    const PharaohCrtVbtable *istream_vbtable;                           /* 0x005705CC */
    const PharaohCrtVbtable *iostream_istream_vbtable;                  /* 0x005705E4 */
    const PharaohCrtVbtable *iostream_ostream_vbtable;                  /* 0x005705DC */
    void (*streambuf_construct)(void *context, PharaohCrtStreambuf *buffer); /* 0x00560F02 */
    void (*streambuf_destroy)(void *context, PharaohCrtStreambuf *buffer);   /* 0x00560F4B */
    void (*ios_construct)(void *context, PharaohCrtIos *ios);           /* 0x005605FA */
    void (*ios_init)(void *context, PharaohCrtIos *ios, PharaohCrtStreambuf *buffer); /* 0x00560671 */
    void (*ios_destroy)(void *context, PharaohCrtIos *ios);             /* 0x00560648 */
    void (*ostream_vbase_destroy)(void *context, void *at_vbase);       /* 0x00560D87 */
    void (*istream_vbase_destroy)(void *context, void *at_vbase);       /* 0x0056123E */
} PharaohCrtIostreamHost;

PharaohCrtIos *pharaoh_crt_ios_of(void *object);
PharaohCrtIos *pharaoh_crt_ios_scalar_delete(const PharaohCrtIostreamHost *host,
    PharaohCrtIos *ios, uint8_t flags);                                                /* 0x0056062C */
PharaohCrtStrstreambuf *pharaoh_crt_strstreambuf_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer);                                                   /* 0x005606A0 */
PharaohCrtStrstreambuf *pharaoh_crt_strstreambuf_scalar_delete(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer, uint8_t flags);                                    /* 0x005606C6 */
void pharaoh_crt_strstreambuf_destroy(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer);                                                   /* 0x005606E2 */
int32_t pharaoh_crt_strstreambuf_doallocate(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer);                                                   /* 0x0056073C */
int32_t pharaoh_crt_strstreambuf_overflow(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer, int32_t character);                                /* 0x00560855 */
int32_t pharaoh_crt_strstreambuf_seekoff(const PharaohCrtIostreamHost *host,
    PharaohCrtStrstreambuf *buffer, int32_t offset, int32_t direction, uint32_t mode); /* 0x0056090C */
PharaohCrtIostream *pharaoh_crt_strstream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtIostream *stream, int32_t most_derived);                                 /* 0x005609DA */
void pharaoh_crt_strstream_vbase_destroy(const PharaohCrtIostreamHost *host,
    void *at_vbase);                                                                   /* 0x00560A9B */
PharaohCrtOstream *pharaoh_crt_ostream_put_char(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, char character);                                        /* 0x00560AAE */
PharaohCrtOstream *pharaoh_crt_ostream_put_long(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, int32_t value);                                         /* 0x00560B4C */
void pharaoh_crt_ostream_suffix(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream);                                                        /* 0x00560C26 */
PharaohCrtOstream *pharaoh_crt_ostream_put_string(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, const char *text);                                      /* 0x00560CA6 */
PharaohCrtOstream *pharaoh_crt_ostream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, PharaohCrtStreambuf *buffer, int32_t most_derived);     /* 0x00560D22 */
PharaohCrtOstream *pharaoh_crt_ostream_writepad(const PharaohCrtIostreamHost *host,
    PharaohCrtOstream *stream, const char *leader, const char *value);                 /* 0x00560D96 */
PharaohCrtStreambuf *pharaoh_crt_streambuf_scalar_delete(const PharaohCrtIostreamHost *host,
    PharaohCrtStreambuf *buffer, uint8_t flags);                                       /* 0x00560F2F */
int32_t pharaoh_crt_streambuf_doallocate(const PharaohCrtIostreamHost *host,
    PharaohCrtStreambuf *buffer);                                                      /* 0x005610A7 */
void pharaoh_crt_streambuf_setb(const PharaohCrtIostreamHost *host, PharaohCrtStreambuf *buffer,
    char *base, char *ebuf, int32_t allocated);                                        /* 0x005610D4 */
int32_t pharaoh_crt_streambuf_pbackfail(const PharaohCrtIostreamHost *host,
    PharaohCrtStreambuf *buffer, int32_t character);                                   /* 0x0056111C */
PharaohCrtIstream *pharaoh_crt_istream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtIstream *stream, PharaohCrtStreambuf *buffer, int32_t most_derived);     /* 0x005611C8 */
PharaohCrtIostream *pharaoh_crt_iostream_construct(const PharaohCrtIostreamHost *host,
    PharaohCrtIostream *stream, PharaohCrtStreambuf *buffer, int32_t most_derived);    /* 0x00561278 */
void pharaoh_crt_iostream_vbase_destroy(const PharaohCrtIostreamHost *host,
    void *at_vbase);                                                                   /* 0x005612ED */

#endif
