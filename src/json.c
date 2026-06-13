#include "json.h"

#include "reader.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/mman.h> 
#include <sys/stat.h> 
#include <fcntl.h>  
#include <string.h>
#include <unistd.h>  
#include <stdio.h>

/**
 * The number of values an array builder's capacity grows by.
 */
#define ARRAY_BUILDER_CAPACITY_RATE 8

/**
 * A builder for a JSON array value.
 */
typedef struct JsonArrayBuilder {
    size_t c; /**< The builder's capacity. */

    size_t n; /**< the number of elements currently in the builder. */

    JsonValue values[]; /**< The array values. */
} JsonArrayBuilder;

/**
 * A JSON array value.
 */
typedef struct JsonArray {
    size_t n; /**< The number of elements in the array. */

    JsonValue values[]; /**< The array values. */
} JsonArray;

/**
 * A JSON object member.
 */
typedef struct JsonObjectMember {
    char* name; /**< The value's name. */

    JsonValue value; /**< The value. */

    struct JsonObjectMember* next; /**< The next object member. */
} JsonObjectMember;

/**
 * A JSON object.
 */
typedef struct JsonObject {
    JsonObjectMember* head; /**< The head object member. */
} JsonObject;

/**
 * A file reader data structure.
 */
typedef struct FileReaderData {
    size_t size; /**< The size of the file's content. */

    const char* start; /**< The start of the string. */
} FileReaderData;

/**
 * Creates a new empty array builder.
 * 
 * @return The array builder or a null pointer on failure.
 */
static JsonArrayBuilder* array_builder_create();

/**
 * Pushes the value to the builder, resizing it needed.
 * 
 * @param [in, out] builder The builder to push to.
 * @param [in] value The value to push.
 * 
 * @return Whether the value was pushed successfully.
 */
static bool array_builder_push(JsonArrayBuilder** builder, JsonValue* value);

/**
 * Builds the array, destroying the builder.
 * 
 * @param [in] builder The array builder to build from.
 * @param [out] array The array to build to.
 * 
 * @return Whether the array was built successfully.
 * 
 * @note The array builder is destroyed and unusable after calling this function.
 */
static bool array_builder_build(JsonArrayBuilder* builder, JsonArray** array);

/**
 * The reader "is finished" callback for a file reader.
 */
static bool file_reader_is_finished(const char* s, const void* data);

/**
 * Parses the reader's JSON content.
 * 
 * @return Whether the JSON was parsed successfully.
 * 
 * @note Assumes the reader is pointing to the beggining of the string.
 * @note Leaves the reader in a finished state.
 */
static bool json_parse(JsonValue* base, Reader reader);

/**
 * Parses the JSON value name.
 * 
 * @return Whether the name was parses successfully.
 * 
 * @note Assumes the reader is pointing to the starting quote of the name.
 * @note Leaves the reader at the colon following the name.
 */
static bool parse_name(char** name, Reader reader);

/**
 * Parses the JSON value.
 * 
 * @return Whether the value was parsed successfully.
 * 
 * @note Assumes the reader is pointing to the first character of the value.
 * @note Leabes the reader at the last character in the value.
 */
static bool parse_value(JsonValue* value, Reader reader);

/**
 * Parses the null value.
 * 
 * @return Whether the null was parsed successfully.
 * 
 * @note Leaves the reader at the last letter of the value.
 */
static bool parse_null(JsonValue* value, Reader reader);

/**
 * Parses the array value.
 * 
 * @return Whether the array was parsed successfully.
 * 
 * @note Leaves the reader at the closing brace.
 */
static bool parse_array(JsonValue* value, Reader reader);

/**
 * Parses the boolean value.
 * 
 * @return Whether the boolean was parsed successfully.
 * 
 * @note Leaves the reader at the last letter of the value.
 */
static bool parse_boolean(JsonValue* value, Reader reader);

/**
 * Parses the number value.
 * 
 * @return Whether the number was parsed successfully.
 * 
 * @note Leabes the reader at the last character in the number.
 */
static bool parse_number(JsonValue* value, Reader reader);

/**
 * Parses the object value.
 * 
 * @return Whether the object was parsed successfully.
 * 
 * @note Leaves the reader at the closing brace.
 */
static bool parse_object(JsonValue* value, Reader reader);

/**
 * Parses the string value.
 * 
 * @return Whether the string was parsed successfully.
 * 
 * @note Leaves the reader at the ending quote.
 */
static bool parse_string(JsonValue* value, Reader reader);

/**
 * Destroys the JSON array.
 */
static void destroy_array(JsonArray* array);

/**
 * Destroys the JSON object.
 */
static void destroy_object(JsonObject* object);

/**
 * Destroys the JSON string.
 */
static void destroy_string(char* string);

bool json_from_file(JsonValue* value, const char* path) {   
    const int32_t f = open(path, O_RDONLY);
    if (f == -1) {
        return false;
    }

    struct stat stat;
    fstat(f, &stat);
    const size_t size = (size_t)stat.st_size;

    const char* const s = mmap(NULL, size, PROT_READ, MAP_PRIVATE, f, 0);
    close(f);

    const FileReaderData data = {
        .size = size,
        .start = s,
    };
    Reader reader = reader_create(s, file_reader_is_finished, sizeof(data), &data);
    if (reader == NULL) {
        return false;
    }

    return parse_object(value, reader);
}

void json_destroy(JsonValue* value) {
    switch (value->type) {
        case JSON_ARRAY:
            destroy_array(value->array);
            break;
        case JSON_OBJECT:
            destroy_object(value->object);
            break;
        case JSON_STRING:
            destroy_string(value->string);
            break;
        default:
            ;
    }

    value->type = JSON_NULL;
}

JsonValue* json_get(JsonValue* const value, const char* const name) {
    JsonObjectMember* member = value->object->head;

    while (member != NULL) {
        if (strcmp(member->name, name) == 0) {
            return &member->value;
        }

        member = member->next;
    }

    return NULL;
}

size_t json_array_size(const JsonValue* const value) {
    return json_is_array(*value) ? value->array->n : 0;
}

JsonValue* json_array_index(JsonValue* const value, const size_t i) {
    return (json_is_array(*value) && value->array->n > i)
        ? value->array->values + i
        : NULL;
}

JsonArrayBuilder* array_builder_create() {
    JsonArrayBuilder* const builder = malloc(sizeof(JsonArrayBuilder));
    if (builder == NULL) {
        return NULL;
    }

    builder->c = 0;
    builder->n = 0;

    return builder;
}

bool array_builder_push(JsonArrayBuilder** const pBuilder, JsonValue* const value) {
    JsonArrayBuilder* builder = *pBuilder;

    // Resize the builder if there's no room.
    if (builder->n >= builder->c) {
        const size_t newCapacity = builder->c + ARRAY_BUILDER_CAPACITY_RATE;
        JsonArrayBuilder* const newBuilder = malloc(sizeof(JsonArrayBuilder) + (newCapacity * sizeof(JsonValue)));
        if (newBuilder == NULL) {
            return false;
        }

        newBuilder->c = newCapacity;
        newBuilder->n = builder->n;
        memcpy(newBuilder->values, builder->values, builder->n * sizeof(JsonValue));

        free(builder);
        builder = newBuilder;
        *pBuilder = newBuilder;
    }

    builder->values[builder->n] = *value;
    builder->n += 1;

    return true;
}

bool array_builder_build(JsonArrayBuilder* builder, JsonArray** pArray) {
    JsonArray* const array = malloc(sizeof(JsonArray) + builder->n * sizeof(JsonValue));
    if (array == NULL) {
        return false;
    }

    array->n = builder->n;
    memcpy(array->values, builder->values, builder->n * sizeof(JsonValue));

    free(builder);

    *pArray = array;
    return true;
}

bool file_reader_is_finished(const char* const s, const void* const _data) {
    const FileReaderData data = *(FileReaderData*)_data;

    return data.start + data.size <= s;
}

bool json_parse(JsonValue* base, Reader reader) {
    // Skip until the base object opening.
    if (reader_peek(reader) != '{') {
        reader_skip_whitespace(reader);
    }

    return parse_object(base, reader);
}

bool parse_name(char** name, Reader reader) {
    if (!reader_read_string(reader, name)) {
        return false;
    }

    reader_skip_whitespace(reader);
    if (reader_peek(reader) != ':') {
        return false;
    }

    return true;
}

bool parse_value(JsonValue* const value, Reader reader) {
    value->type = JSON_NULL;

    switch (reader_peek(reader)) {
        case 'n':
            return parse_null(value, reader);
        case '[':
            return parse_array(value, reader);
        case 't':
        case 'f':
            return parse_boolean(value, reader);
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        case '-':
            return parse_number(value, reader);
        case '{':
            return parse_object(value, reader);
        case '"':
            return parse_string(value, reader);
    }

    return false;
}

bool parse_null(JsonValue* const value, Reader reader) {
    if (strncmp(reader_cursor(reader), "null", 4) != 0) {
        return false;
    }

    reader_skip_n(reader, 3);

    value->type = JSON_NULL;
    return true;
}

bool parse_array(JsonValue* value, Reader reader) {
    JsonArrayBuilder* builder = array_builder_create();
    if (builder == NULL) {
        return false;
    }

    reader_skip_whitespace(reader);
    bool isFinished = reader_peek(reader) == ']';
    while (!isFinished && !reader_is_finished(reader)) {
        // Read value.
        JsonValue value;
        if (!parse_value(&value, reader)) {
            goto FAIL;
        }

        // Push to array.
        if (!array_builder_push(&builder, &value)) {
            goto FAIL;
        }

        // See if the array is finished.
        reader_skip_whitespace(reader);
        switch (reader_peek(reader)) {
            case ',':
                reader_skip_whitespace(reader);
                continue;
            case ']':
                isFinished = true;
                continue;;
            default:
                goto FAIL;
        }
    }

    JsonArray* array = NULL;
    if (!array_builder_build(builder, &array)) {
        goto FAIL;
    }

    value->type = JSON_ARRAY;
    value->array = array;
    return true;

FAIL:
    free(builder);
    return false;
}

bool parse_boolean(JsonValue* const value, Reader reader) {
    const char* const c = reader_cursor(reader);

    if (strncmp(c, "true", 4) == 0) {
        value->boolean = true;
        reader_skip_n(reader, 3);
    } else if (strncmp(c, "false", 5) == 0) {
        value->boolean = false;
        reader_skip_n(reader, 4);
    } else {
        return false;
    }

    value->type = JSON_BOOLEAN;
    return true;
}

bool parse_number(JsonValue* value, Reader reader) {
    if (!reader_read_double(reader, &value->number)) {
        return false;
    }

    value->type = JSON_NUMBER;
    return true;
}

bool parse_object(JsonValue* value, Reader reader) {
    // Allocate the object.
    JsonObject* object = (JsonObject*)malloc(sizeof(JsonObject));
    if (object == NULL) {
        goto FAIL;
    }
    object->head = NULL;

    reader_skip_whitespace(reader);
    bool isFinished = reader_peek(reader) == '}';
    while (!isFinished && !reader_is_finished(reader)) {
        // Create the member and push it to the list.
        JsonObjectMember* member = (JsonObjectMember*)malloc(sizeof(JsonObjectMember));
        member->name = NULL;
        member->value.type = JSON_NULL;
        member->next = object->head;
        object->head = member;

        // Read the value's name.
        if (reader_peek(reader) != '"' || !parse_name(&member->name, reader)) {
            goto FAIL;
        }

        // Read the value.
        reader_skip_whitespace(reader);
        if (!parse_value(&member->value, reader)) {
            goto FAIL;
        }

        // See if the array is finished or keeps going.
        reader_skip_whitespace(reader);
        switch (reader_peek(reader)) {
            case ',':
                reader_skip_whitespace(reader);
                continue;
            case '}':
                isFinished = true;
                continue;
            default:
                goto FAIL;
        }
    }

    value->type = JSON_OBJECT;
    value->object = object;
    return true;

FAIL:
    destroy_object(object);
    return false;
}

bool parse_string(JsonValue* value, Reader reader) {
    if (!reader_read_string(reader, &value->string)) {
        return false;
    }

    value->type = JSON_STRING;
    return true;
}

void destroy_array(JsonArray* array) {
    for (size_t i = 0; i < array->n; i++) {
        json_destroy(&array->values[i]);
    }

    free(array);
}

void destroy_object(JsonObject* object) {
    JsonObjectMember* member = object->head;
    while (member != NULL) {
        JsonObjectMember* next = member->next;

        json_destroy(&member->value);
        free(member->name);
        free(member);

        member = next;
    }

    free(object);
}

void destroy_string(char* string) {
    free(string);
}
