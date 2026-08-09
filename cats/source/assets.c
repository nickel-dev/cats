#include <stdint.h>
#include "cats/util.h"
#include "cats/assets.h"

CATS_API asset_manager_t
asset_manager_create(uint32_t capacity, void *(*create_cb)(void *), void (*delete_cb)(void *)) {
    return (asset_manager_t) {
        .data = calloc(capacity, sizeof(void **)),
            .descriptor = calloc(capacity, sizeof(void **)),
            .usages = calloc(capacity, sizeof(uint32_t)),
            .count = 0,
            .capacity = capacity,
            .create_cb = create_cb,
            .delete_cb = delete_cb
    };
}

CATS_API void
asset_manager_delete(asset_manager_t *manager) {
    if (!manager->usages || !manager->data) return;
    for (uint32_t i = 0; i < manager->count; ++i)
        manager->delete_cb(manager->data[i]);
    free(manager->usages);
    free(manager->data);
    free(manager->descriptor);
    memset(manager, 0, sizeof(asset_manager_t));
}

CATS_API void
asset_manager_reserve(asset_manager_t *manager, uint32_t amount) {
    if (!manager) return;
    manager->capacity += amount;
    manager->data = realloc(manager->data, manager->capacity * sizeof(void *));
    manager->descriptor = realloc(manager->descriptor, manager->capacity * sizeof(void *));
    manager->usages = realloc(manager->usages, manager->capacity * sizeof(uint32_t));
}

CATS_API uint32_t
asset_manager_add(asset_manager_t *manager, void *descriptor) {
    if (!manager) return 0;
    if (manager->count + 1 > manager->capacity)
        asset_manager_reserve(manager, 1);
    manager->data[manager->count] = NULL;
    manager->descriptor[manager->count] = descriptor;
    manager->usages[manager->count] = 0;
    return ++manager->count - 1;
}

// @todo: bounds check
CATS_API void *
asset_manager_get(asset_manager_t *manager, uint32_t id) {
    if (!manager || !manager->data || id >= manager->count) return NULL;
    void **data = &manager->data[id];
    if (!*data)
        *data = manager->create_cb(manager->descriptor[id]);
    ++manager->usages[id];
    return *data;
}

CATS_API uint32_t
asset_manager_get_usage(asset_manager_t *manager, uint32_t id) {
    if (!manager && !manager->usages) return 0;
    return manager->usages[id];
}

CATS_API void *
asset_manager_peek(asset_manager_t *manager, uint32_t id) {
    if (!manager || !manager->data || id >= manager->count) return NULL;
    void **data = &manager->data[id];
    if (!*data)
        *data = manager->create_cb(manager->descriptor[id]);
    return *data;
}

CATS_API void
asset_manager_release(asset_manager_t *manager, uint32_t id) {
    if (!manager && !manager->usages) return;
    if (manager->usages[id] > 0)
        manager->usages[id]--;
    if (manager->usages[id] == 0 && manager->data[id]) {
        manager->delete_cb(manager->data[id]);
        manager->data[id] = NULL;
    }
}

//
// Assets
//

CATS_API render_texture_t *
asset_texture_create_cb(asset_descriptor_texture_t *desc) {
    render_texture_t *texture = malloc(sizeof(render_texture_t));
    if (texture) {
        *texture = render_texture_load(desc->path, desc->params);
        LOG_INFO("Loaded texture. Path: %s, Id: %d", desc->path, texture->handle);
    } else
        LOG_ERROR("Failed to allocate memory for texture. Path: %s", desc->path);
    return texture;
}

CATS_API void
asset_texture_delete_cb(render_texture_t *texture) {
    if (texture) {
        render_texture_delete(texture);
        LOG_INFO("Unloaded texture. Id: %d", texture->handle);
    }
}