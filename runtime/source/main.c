#include <cats.h>
#include "runtime.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720

enum {
	RUNTIME_ERROR_SUCCESS,
	RUNTIME_ERROR_GAME_PROCS,
	RUNTIME_ERROR_WINDOW_CREATION,
	RUNTIME_ERROR_DRAW_ENGINE,
	RUNTIME_ERROR_SOUND_ENGINE
};

static float _delta_time, _last_time, _current_time, _time_scale = 1.0f; // @todo: _time_scale

static runtime_descriptor_t(*_game_init)(void);
static void (*_game_start)(void);
static void (*_game_update)(os_event_t *, float);
static void (*_game_shutdown)(void);

#define _GAME_LOAD_PROC(dl, name) { \
	_game_##name = dynamic_library_proc(dl, #name); \
	if (!_game_init) { \
		LOG_ERROR("Failed to load procedure from game library. Procedure: "#name); \
		return false; \
	} \
	LOG_INFO("Successfully loaded procedure from game library. Procedure: "#name); \
}

static bool
_game_procs_load() {
	dynamic_library_t dl = dynamic_library_load("game.dll");
	if (!dl) {
		LOG_ERROR("Failed to load game library.");
		return false;
	}
	LOG_INFO("Successfully loaded game library.");
	_GAME_LOAD_PROC(dl, init);
	_GAME_LOAD_PROC(dl, start);
	_GAME_LOAD_PROC(dl, update);
	_GAME_LOAD_PROC(dl, shutdown);
	return true;
}

int
main(int argc, char **argv) {
	(void) argc;
	(void) argv;

	LOG_INFO("Launching cats_%s runtime.", CATS_VERSION);

	if (!_game_procs_load()) {
		LOG_ERROR("Failed to load game procedures.");
		return RUNTIME_ERROR_GAME_PROCS;
	}
	LOG_INFO("Successfully loaded game procedures.");

	// Execute game init
	runtime_descriptor_t desc = _game_init();
	LOG_INFO("Initialized the game.");

	os_window_t* window = os_window_create(desc.title, desc.width, desc.height, desc.x, desc.y, desc.window_flags);
	if (!window) {
		LOG_ERROR("Failed to create window.");
		return RUNTIME_ERROR_WINDOW_CREATION;
	}
	LOG_INFO("Created window. Width: %d, Height: %d", WINDOW_WIDTH, WINDOW_HEIGHT);

	os_window_vsync(window, desc.vsync);
	LOG_INFO("Set vsync %s.", desc.vsync ? "on" : "off");

	mat4_t projection = mat4_projection_perspective(60.0f, (float)WINDOW_WIDTH / WINDOW_HEIGHT, 0.1f, 1024.0f);
	if (!render_draw_init(WINDOW_WIDTH, WINDOW_HEIGHT, projection)) {
		LOG_INFO("Failed to initialize draw engine.");
		return RUNTIME_ERROR_DRAW_ENGINE;
	}
	LOG_INFO("Initialized draw engine.");

	if (!sound_engine_init()) {
		LOG_INFO("Failed to initialize sound engine.");
		return RUNTIME_ERROR_SOUND_ENGINE;
	}
	LOG_INFO("Initialized sound engine.");

	_game_start();
	LOG_INFO("Started the game.");

	os_event_t event = { 0 };
	while (!event.should_quit) {
		event = os_event_pull(window);

		// Calculating delta time
		_current_time = os_time();
		_delta_time = (_current_time - _last_time) * _time_scale;
		_last_time = _current_time;
		if (_delta_time < 0.005f)
			_delta_time = 0.005f;

		// Updating the game.
		_game_update(&event, _delta_time);

		os_window_swap_buffers(window);
	}

	_game_shutdown();
	LOG_INFO("Shut down the game.");

	render_draw_shutdown();
	LOG_INFO("Shut down the draw module.");
	os_window_delete(window);
	LOG_INFO("Deleted window.");

	return RUNTIME_ERROR_SUCCESS;
}