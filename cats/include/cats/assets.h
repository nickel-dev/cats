#ifndef INCLUDE_ASSETS_H
#define INCLUDE_ASSETS_H

#include <stdint.h>
#include "util.h"
#include "render.h"

typedef struct asset_manager asset_manager_t;

struct asset_manager {
	void **data;
	void **descriptor;
	uint32_t *usages;
	uint32_t count, capacity;
	void *(*create_cb)(void *);
	void (*delete_cb)(void *);
};

CATS_API asset_manager_t asset_manager_create(uint32_t capacity, void *(*create_cb)(void *), void (*delete_cb)(void *)); // Creates an asset manager.
CATS_API void asset_manager_delete(asset_manager_t *manager); // Deletes an asset manager.
CATS_API void asset_manager_reserve(asset_manager_t *manager, uint32_t amount); // Reserves space in an asset manager.
CATS_API uint32_t asset_manager_add(asset_manager_t *manager, void *descriptor); // Adds an asset to an asset manager.
CATS_API void *asset_manager_get(asset_manager_t *manager, uint32_t id); // Returns a pointer to an asset and increments the usage counter.
CATS_API uint32_t asset_manager_get_usage(asset_manager_t *manager, uint32_t id); // Returns the usage counter for an asset.
CATS_API void *asset_manager_peek(asset_manager_t *manager, uint32_t id); // Returns a pointer to an asset wihtout incrementing the usage count.
CATS_API void asset_manager_release(asset_manager_t *manager, uint32_t id); // Releases an asset usage, by decreasing the usage counter. If the usage counter hits 0, the asset is deleted until used again.

//
// Assets
//

typedef struct asset_descriptor_list asset_descriptor_list_t;
typedef struct asset_descriptor_texture asset_descriptor_texture_t;

struct asset_descriptor_list {
	uint32_t count;
	void *descriptors;
};

struct asset_descriptor_texture {
	const char *path;
	render_texture_params_t params;
};

CATS_API render_texture_t *asset_texture_create_cb(asset_descriptor_texture_t *desc);
CATS_API void asset_texture_delete_cb(render_texture_t *texture);

#endif // INCLUDE_ASSETS_H
