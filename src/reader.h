#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * A text reader build for reading from a file or string.
 */
typedef struct Reader_T* Reader;

/**
 * A function that tells if the reader is at the end of the string.
 */
typedef bool(*ReaderIsFinishedFn)(const char* c, const void* data);

/**
 * A function that destroys a reader's extended data and (if applicable) string.
 */
typedef void(*ReaderDestroyFn)(const char* c, void* data);

/**
 * Creates a reader for the given string.
 * 
 * @param size The size of the extended data.
 * @param data The data to copy into the extended data.
 */
Reader reader_create(const char* s, ReaderIsFinishedFn isFinished, size_t size, const void* data);

/**
 * Destroys the reader.
 */
void reader_destroy(Reader reader, ReaderDestroyFn destroy);

/**
 * Reads the number.
 * 
 * @return Whether the number was parsed successfully.
 * 
 * @note Assumes the reader is pointing to the first character in the number.
 * @note Leabes the reader at the last character in the number.
 */
bool reader_read_double(Reader reader, double* n);

/**
 * Reads the string and copies it.
 * 
 * @return Whether the string was parsed successfully.
 * 
 * @note Assumes the reader is pointing to the starting quote.
 * @note Leaves the reader at the ending quote.
 */
bool reader_read_string(Reader reader, char** s);

/**
 * Skips the given number of characters.
 */
void reader_skip_n(Reader reader, size_t n);

/**
 * Increments the cursor until it's not pointing to whitespace.
 * 
 * @note The character the reader initially points to is skipped.
 */
void reader_skip_whitespace(Reader reader);

/**
 * Increments the cursor until it's pointing to the given character.
 * 
 * @note The character the reader initially points to is skipped.
 */
void reader_skip_until(Reader reader, char c);

/**
 * @return The reader's cursor.
 */
const char* reader_cursor(const Reader reader);

/**
 * @return The character at the reader's cursor.
 */
char reader_peek(const Reader reader);

/**
 * @return Whether the reader is finished reading the string.
 */
bool reader_is_finished(const Reader reader);
