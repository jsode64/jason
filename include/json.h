#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/**
 * @return Whether the JSON value is null.
 */
#define json_is_null(value) ((value).type == JSON_NULL)

/**
 * @return Whether the JSON value is an array.
 */
#define json_is_array(value) ((value).type == JSON_ARRAY)

/**
 * @return Whether the JSON value is a boolean.
 */
#define json_is_boolean(value) ((value).type == JSON_BOOLEAN)

/**
 * @return Whether the JSON value is a number.
 */
#define json_is_number(value) ((value).type == JSON_NUMBER)

/**
 * @return Whether the JSON value is an object.
 */
#define json_is_object(value) ((value).type == JSON_OBJECT)

/**
 * @return Whether the JSON value is a string.
 */
#define json_is_string(value) ((value).type == JSON_STRING)

/**
 * A JSON value type.
 */
typedef enum JsonType {
    JSON_NULL = 0, /**< A null value. */

    JSON_ARRAY, /**< An array of values. */

    JSON_BOOLEAN, /**< A boolean value. */

    JSON_NUMBER, /**< A number. */

    JSON_OBJECT, /**< An object. */

    JSON_STRING, /**< A string. */
} JsonType;

/**
 * A JSON value.
 */
typedef struct JsonValue {
    JsonType type; /**< The type of value. */

    union {
        struct JsonArray* array; /**< A pointer to the array data. */

        bool boolean; /**< The boolean value. */

        double number; /**< The number value. */

        struct JsonObject* object; /**< A pointer to the object data. */

        char* string; /**< The string value. */
    };
} JsonValue;

/**
 * Parses the file and initializes the base value.
 * 
 * @return Whether the file was parsed successfully.
 */
bool json_from_file(JsonValue* value, const char* path);

/**
 * Parses the JSON string and initializes the base object.
 * 
 * @return Whether the file was parsed successfully.
 */
bool json_from_string(JsonValue* value, const char* s);

/**
 * Destroys the JSON value.
 * 
 * @note The JSON value will be set to a null value.
 */
void json_destroy(JsonValue* value);

/**
 * @return The object's value with the given name, or `NULL` if it doesn't have one.
 */
JsonValue* json_get(JsonValue* value, const char* name);

/**
 * @return The size of the array or 0 if the value isn't an array.
 */
size_t json_array_size(const JsonValue* value);

/**
 * @return The array's value at the given index or `NULL` if the index is out of range or the value isn't an array.
 */
JsonValue* json_array_index(JsonValue* value, size_t i);
