#include "reader.h"

#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>

/**
 * The implementation structure for `Reader`.
 */
typedef struct Reader_T {
    const char* s; /**< The string cursor. */

    ReaderIsFinishedFn isFinished; /**< The callback to tell whether the reader reached the end of the string. */

    uint8_t data[]; /**< The reader object. */
} Reader_T; 

Reader reader_create(const char* const s, const ReaderIsFinishedFn isFinished, const size_t size, const void* const data) {
    Reader_T* const reader = malloc(sizeof(Reader_T) + size);
    if (reader == NULL) {
        return NULL;
    }

    reader->s = s;
    reader->isFinished = isFinished;
    memcpy(reader->data, data, size);

    return reader;
}

void reader_destroy(Reader reader, const ReaderDestroyFn destroy) {
    destroy(reader->s, reader->data);
    free(reader);
}

bool reader_read_double(Reader reader, double* n) {
    char* end = NULL;
    *n = strtod(reader->s, &end);

    if (reader->s == end) {
        return false;
    }

    reader->s = end - 1;

    return true;
}

bool reader_read_string(Reader reader, char** const s) {
    const char* const start = reader->s + 1;
    reader_skip_until(reader, '"');
    const size_t size = (reader->s - start) * sizeof(char);

    char* string = malloc(size + 1);
    if (string == NULL) {
        return false;
    }

    memcpy(string, start, size);
    string[size] = '\0';
    *s = string;

    return true;
}

void reader_skip_n(Reader reader, const size_t n) {
    reader->s += n;
}

void reader_skip_whitespace(Reader reader) {
    do {
        reader->s += 1;
    } while (isspace(reader_peek(reader)) && !reader_is_finished(reader));
}

void reader_skip_until(Reader reader, const char c) {
    do {
        reader->s += 1;
    } while (reader_peek(reader) != c && !reader_is_finished(reader));
}

const char* reader_cursor(const Reader reader) {
    return reader->s;
}

char reader_peek(const Reader reader) {
    return *reader->s;
}

bool reader_is_finished(const Reader reader) {
    return reader->isFinished(reader->s, reader->data);
}
