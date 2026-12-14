#pragma once

/* The single-threaded CRT strtok position, native 0x012663C8. */
typedef struct ByteTokenizer {
    char *next;
} ByteTokenizer;

/* Complete C translation of Pharaoh.exe 0x00561DB1. */
char *ByteTokenize(ByteTokenizer *tokenizer, char *text,
    const char *delimiters);
