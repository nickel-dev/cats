#ifndef INCLUDE_UTIL_H
#define INCLUDE_UTIL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

//
// Platform
//

#define CATS_VERSION "a2"

#ifdef _WIN32
#define OS_WINDOWS 1
#else
#error OS not recognized or implemented!
#endif

// @todo
#ifdef CATS_EXPORT
#define CATS_API __declspec(dllexport)
#else
#define CATS_API __declspec(dllimport)
#endif

//
// Logging
//

// Logs a formated message into stderr. Format: "[<type>] <function name>: <message>"
#define LOG(type, format, ...) do { \
	fprintf(stderr, "["type"] %s: "format"\n", __func__, ##__VA_ARGS__); \
	fflush(stderr); \
} while (0)

#define LOG_INFO(format, ...) LOG("INFO", format, ##__VA_ARGS__) // Logs an info into stderr
#define LOG_WARN(format, ...) LOG("WARN", format, ##__VA_ARGS__) // Logs a warning into stderr
#define LOG_ERROR(format, ...) LOG("ERROR", format, ##__VA_ARGS__) // Logs an info into stderr

//
// Hashmaps
//

typedef struct hashmap hashmap_t;

struct hashmap {
    void **data;
    uint32_t count;
    uint32_t capacity;
};

CATS_API hashmap_t hashmap_create(uint32_t capacity);
CATS_API void hashmap_delete(hashmap_t * map, bool clear);
CATS_API bool hashmap_add(hashmap_t * map, const char *key, void *data, uint64_t size);
CATS_API void *hashmap_get(hashmap_t * map, const char *key);
CATS_API void hashmap_clear(hashmap_t * map, const char *key);

//
// File I/O
//

CATS_API char *file_read(const char *path);

#endif // INCLUDE_UTIL_H
