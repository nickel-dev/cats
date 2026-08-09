#ifndef INCLUDE_ECS_H
#define INCLUDE_ECS_H

#include <stdint.h>
#include "util.h"
#include "math.h"

#define ENTITY_MAX 16384

typedef uint32_t component_t;
typedef struct component_pool component_pool_t;
typedef uint32_t entity_t;

struct component_pool {
	uint8_t *components;
	uint32_t *sparse;
	entity_t *dense;
	uint32_t count;
	uint32_t capacity;
	uint32_t size;
};

CATS_API component_t component_add(uint32_t size); // Adds a new component and returns the id to it.
CATS_API component_pool_t *component_pool(component_t component); // Returns the component pool of <component>.

CATS_API entity_t entity_create(); // Creates a new entity
CATS_API bool entity_delete(entity_t id); // Deletes and entity and makes its id reusable.

CATS_API bool entity_component_add(entity_t id, component_t component); // Adds a component to an entity.
CATS_API bool entity_component_remove(entity_t id, component_t component); // Removes a component from an entity.
CATS_API void *entity_component_get(entity_t id, component_t component); // Returns a pointer to the data of a component.

CATS_API void entity_components_each(component_t *components, uint32_t count, void(*cb)(entity_t)); // Executes a callback for each entity with the components in the <components> array.

//
// Base components
//

typedef struct comp_name comp_name_t;
typedef struct comp_xform comp_xform_t;

struct comp_name {
	char *name;
};

struct comp_xform {
	vec3f_t pos, scale, rot;
};

#endif // INCLUDE_ECS_H
