#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <malloc.h>
#include "cats/util.h"

//
// Hashmaps
//

#define FNV_OFFSET 14695981039346656037UL
#define FNV_PRIME 1099511628211UL

static uint64_t
_hash_key(const char *key) {
    uint64_t hash = FNV_OFFSET;
    for (const char *p = key; *p; p++) {
        hash ^= (uint64_t)(uint8_t)(*p);
        hash *= FNV_PRIME;
    }
    return hash;
}

CATS_API hashmap_t
hashmap_create(uint32_t capacity) {
    hashmap_t map = { 0 };
    if (capacity) {
        map.data = malloc(capacity * sizeof(void *));
        if (!map.data) {
            LOG_ERROR("Failed to allocate initial memory for hashmap data. Size: %lu", capacity * sizeof(void *));
            return map;
        }
        map.capacity = capacity;
    }
    return map;
}

CATS_API void
hashmap_delete(hashmap_t *map, bool clear) {
    if (map->data) {
        for (uint32_t i = 0; clear && i < map->count; ++i) {
            if (map->data[i])
                free(map->data[i]);
        }
        free(map->data);
    }
    memset(map, 0, sizeof(hashmap_t));
}

CATS_API bool
hashmap_add(hashmap_t *map, const char *key, void *data, uint64_t size) {
    if (map->count + 1 >= map->capacity) {
        LOG_ERROR("Hashmap is already full. Key: %s", key);
        return false;
    }
    uint32_t index = _hash_key(key) & (uint64_t)(map->capacity - 1);
    map->data[index] = malloc(size);
    if (!map->data) {
        LOG_ERROR("Failed to allocate memory for hashmap data. Size: %lu, Key: %s", size, key);
        return false;
    }
    memcpy(map->data[index], data, size);
    map->count++;
    return true;
}

CATS_API void *
hashmap_get(hashmap_t *map, const char *key) {
    uint32_t index = _hash_key(key) & (uint64_t)(map->capacity - 1);
    return map->data[index];
}

CATS_API void
hashmap_clear(hashmap_t *map, const char *key) {
    uint32_t index = _hash_key(key) & (uint64_t)(map->capacity - 1);
    if (map->data[index]) {
        free(map->data[index]);
        map->data[index] = NULL;
        map->count--;
    }
}

//
// File I/O
//

CATS_API char *
file_read(const char *path) {
    FILE *file = NULL;
    errno_t error = fopen_s(&file, path, "rb");
    if (!file || error) {
        LOG_ERROR("Failed to open file. Path: %s, Error: %d", path, error);
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    size_t size = ftell(file);
    fseek(file, 0, SEEK_SET);
    uint8_t *data = malloc(size);
    if (!data) {
        LOG_ERROR("Failed to allocate memory for file reading. Path: %s, Size: %lu", path, size);
        return NULL;
    }
    fread(data, 1, size, file);
    fclose(file);
    return data;
}