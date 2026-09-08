#include <stdbool.h>
#include <stdint.h>
#include "cats/util.h"
#include "cats/ecs.h"

static component_pool_t *_pools;
static uint32_t _pool_count;

static uint32_t _entity_count;
static entity_t *_entity_deleted;
static uint32_t _entity_deleted_count;

CATS_API component_t
component_add(uint32_t size) {
	uint32_t id = ++_pool_count - 1;
	_pools = realloc(_pools, _pool_count * sizeof(component_pool_t));
	if (!_pools) {
		LOG_ERROR("Failed to reserve memory for component pool. Size: %lu", _pool_count * sizeof(component_pool_t));
		return UINT32_MAX;
	}
	_pools[id] = (component_pool_t) { NULL, malloc(ENTITY_MAX * sizeof(uint32_t)), NULL, 0, 0, size };
	memset(_pools[id].sparse, UINT32_MAX, ENTITY_MAX * sizeof(uint32_t));
	return id;
}

CATS_API component_pool_t *
component_pool(component_t component) {
	if (component < _pool_count)
		return _pools + component;
	LOG_WARN("Component id out of bounds. Id: %u", component);
	return NULL;
}

static bool
_component_pool_reserve(component_t c, uint32_t needed) {
	component_pool_t *pool = _pools + c;
	if (pool->capacity >= needed)
		return false;
	uint32_t old = pool->capacity;
	pool->capacity = needed;
	pool->components = realloc(pool->components, pool->capacity * pool->size);
	if (!pool->components) {
		LOG_ERROR("Failed to reserve memory for components. Component: %u, Size: %lu", c, pool->capacity * pool->size);
		return false;
	}
	pool->dense = realloc(pool->dense, pool->capacity * sizeof(uint32_t));
	if (!pool->dense) {
		LOG_ERROR("Failed to reserve memory for dense set. Component: %u, Size: %lu", c, pool->capacity * sizeof(uint32_t));
		return false;
	}
	memset(pool->components + old * pool->size, 0, (pool->capacity - old) * pool->size);
	return true;
}

CATS_API entity_t
entity_create() {
	entity_t id = ++_entity_count - 1;
	if (_entity_deleted_count && _entity_deleted) {
		if (_entity_deleted_count > 0) {
			id = _entity_deleted[--_entity_deleted_count];
			_entity_deleted = realloc(_entity_deleted, _entity_deleted_count * sizeof(entity_t));
			if (!_entity_deleted) {
				LOG_ERROR("Failed to reallocate memory of deleted entity id's. Size: %lu", _entity_deleted_count * sizeof(entity_t));
				return ENTITY_MAX;
			}
			for (uint32_t i = 0; i < _pool_count; ++i)
				_pools[i].sparse[id] = UINT32_MAX;
			return id;
		} else
			_entity_deleted = NULL;
	}
	if (id > ENTITY_MAX) {
		LOG_ERROR("Entity count exceeded the limit.");
		return _entity_count = ENTITY_MAX;
	}
	return id;
}

CATS_API bool
entity_delete(entity_t id) {
	++_entity_deleted_count;
	_entity_deleted = realloc(_entity_deleted, _entity_deleted_count * sizeof(entity_t));
	if (!_entity_deleted) {
		LOG_ERROR("Failed to reallocate memory of deleted entity id's. Size: %lu", _entity_deleted_count * sizeof(entity_t));
		return false;
	}
	_entity_deleted[_entity_deleted_count - 1] = id;
	for (uint32_t i = 0; i < _pool_count; ++i) {
		if (_pools[i].sparse[id] != UINT32_MAX) {
			entity_component_remove(id, i);
		}
	}
	return true;
}

CATS_API bool
entity_component_add(entity_t id, component_t component) {
	component_pool_t *pool = _pools + component;
	if (pool->count + 1 > pool->capacity) {
		if (!_component_pool_reserve(component, 1)) { // @refactor: non linear growth
			LOG_ERROR("Failed to add component. Entity: %u, Component: %u", id, component);
			return false;
		}
	}
	uint32_t dense = ++pool->count - 1;
	pool->sparse[id] = dense;
	pool->dense[dense] = id;
	return true;
}

CATS_API bool
entity_component_remove(entity_t id, component_t component) {
	component_pool_t *pool = _pools + component;
	uint32_t dense_index = pool->sparse[id];
	if (dense_index == UINT32_MAX) {
		LOG_WARN("Failed to remove component from entity. Entity: %u, Component: %u\n", id, component);
		return false;
	}
	uint32_t last_index = pool->count - 1;
	entity_t last_entity = pool->dense[last_index];
	if (dense_index != last_index) {
		memcpy(pool->components + dense_index * pool->size, pool->components + last_index * pool->size, pool->size);
		pool->dense[dense_index] = last_entity;
		pool->sparse[last_entity] = dense_index;
	}
	pool->sparse[id] = UINT32_MAX;
	pool->count--;
	return true;
}

CATS_API void *
entity_component_get(entity_t id, component_t component) {
	uint32_t dense = _pools[component].sparse[id];
	if (dense == UINT32_MAX)
		return NULL;
	return _pools[component].components + dense * _pools[component].size;
}

CATS_API void
entity_components_each(component_t *components, uint32_t count, void (*cb)(entity_t)) {
	if (!components) return;
	uint32_t small_id = 0;
	component_pool_t *small = _pools + components[0];
	if (!small) {
		LOG_WARN("Component pools are NULL.");
		return;
	}
	for (uint32_t i = 1; i < count; ++i) {
		if (_pools[components[i]].count < small->count) {
			small = _pools + components[i];
			small_id = i;
		}
	}
	bool next_entity = false;
	for (uint32_t i = 0; i < small->count; ++i) {
		entity_t e = small->dense[i];
		for (uint32_t c = 0; c < count && !next_entity; ++c) {
			if (c == small_id) continue;
			if (_pools[components[c]].sparse[e] == UINT32_MAX)
				next_entity = true;
		}
		if (!next_entity)
			cb(e);
		next_entity = false;
	}
}
