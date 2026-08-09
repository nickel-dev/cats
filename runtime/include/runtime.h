#ifndef INCLUDE_RUNTIME_H
#define INCLUDE_RUNTIME_H

typedef struct runtime_descriptor runtime_descriptor_t;

struct runtime_descriptor {
	char *title;
	int32_t x, y, width, height;
	os_window_flags_t window_flags;
	bool vsync;
};

#endif // INCLUDE_RUNTIME_H