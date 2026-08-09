#include <cats.h>
#include <runtime.h>

static entity_t _example;

typedef struct scene scene_t;
struct scene {
	entity_t *entities;
	uint32_t count;
};

CATS_API runtime_descriptor_t
init(void) {
	return (runtime_descriptor_t) {
		.title = "Game",
		.x = 0,
		.y = 0,
		.width = 1280,
		.height = 720,
		.window_flags = OS_WINDOW_CENTERED,
		.vsync = true
	};
}

CATS_API void
start(void) {
	_example = entity_create();
	component_add(sizeof(comp_xform_t));
	entity_component_add(_example, 0);
}

CATS_API void
update(os_event_t *runtime_event, float runtime_delta_time) {
	(void) runtime_event;
	(void) runtime_delta_time;

	render_clear((vec3f_t) { (runtime_event->cursor.x + 1.0f) / 2, (runtime_event->cursor.y + 1.0f) / 2, 0.5f });
	
	//entity_components_each((component_t[]) { 0 }, 1, NULL);
}

CATS_API void
shutdown(void) {
	return;
}