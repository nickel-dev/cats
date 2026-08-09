#ifndef INCLUDE_OS_H
#define INCLUDE_OS_H

#include <stdbool.h>
#include <stdint.h>
#include "util.h"
#include "math.h"

//
// Platform
//
typedef void *dynamic_library_t;

CATS_API dynamic_library_t *dynamic_library_load(const char *path);
CATS_API bool dynamic_library_unload(dynamic_library_t dl);
CATS_API void *dynamic_library_proc(dynamic_library_t dl, const char *name);

CATS_API float os_time(); // Returns current time in seconds

//
// Window
//

typedef enum os_window_flags {
	OS_WINDOW_NONE = 0,
	OS_WINDOW_CENTERED = 1 << 0,
	OS_WINDOW_FULLSCREEN = 1 << 1,
	OS_WINDOW_RESIZABLE = 1 << 2,
	OS_WINDOW_MINIMIZED = 1 << 3,
	OS_WINDOW_MAXIMIZED = 1 << 4
} os_window_flags_t;

typedef struct os_window os_window_t; // Internal window struct

typedef struct os_event {
	bool should_quit;
	int32_t width, height, x, y;
	vec2f_t cursor;
} os_event_t;

CATS_API os_window_t *os_window_create(const char *title, int32_t width, int32_t height, int32_t x, int32_t y, os_window_flags_t flags); // Creates os_window
CATS_API void os_window_delete(os_window_t *window); // Closes and frees os_window
CATS_API void os_window_swap_buffers(os_window_t *window); // Swaps os_window buffers
CATS_API void os_window_vsync(os_window_t *window, bool enabled); // Sets vertical sync
CATS_API void os_window_title(os_window_t *window, const char *title); // Sets the os_window title
CATS_API os_window_flags_t os_window_flags_get(os_window_t* window); // Get os_window flags

/*
@todo:
- os_window_flags_set: Set os_window flags at runtime (switch from fullscreen to windowed, etc.).
- os_window_flags_get: Get current os_window flags.
@note: Could also be done through the os_event.
- os_window_pos_set: Set window position.
- os_window_scale_set: Set window position.
*/

CATS_API os_event_t os_event_pull(os_window_t *window); // Processes os events and returns the os_event
CATS_API const os_event_t *os_event_peek(); // Returns a pointer to the internal os_event

//
// Input
//

typedef enum key_code {
	KEY_NULL = 0x00,
	KEY_BACKSPACE = 0x08,
	KEY_TAB = 0x09,
	KEY_RETURN = 0x0D,
	KEY_SHIFT = 0x10,
	KEY_CONTROL = 0x11,
	KEY_ALT = 0x12,
	KEY_ESCAPE = 0x1B,
	KEY_SPACE = 0x20,
	KEY_LEFT = 0x25,
	KEY_UP = 0x26,
	KEY_RIGHT = 0x27,
	KEY_DOWN = 0x28,
	KEY_COLON = 0xBA,
	KEY_PLUS = 0xBB,
	KEY_COMMA = 0xBC,
	KEY_MINUS = 0xBD,
	KEY_PERIOD = 0xBE,
	KEY_SLASH = 0xBF,
	KEY_F1 = 0x70,
	KEY_F2 = 0x71,
	KEY_F3 = 0x72,
	KEY_F4 = 0x73,
	KEY_F5 = 0x74,
	KEY_F6 = 0x75,
	KEY_F7 = 0x76,
	KEY_F8 = 0x77,
	KEY_F9 = 0x78,
	KEY_F10 = 0x79,
	KEY_F11 = 0x7A,
	KEY_F12 = 0x7B,
	KEY_0 = '0',
	KEY_1 = '1',
	KEY_2 = '2',
	KEY_3 = '3',
	KEY_4 = '4',
	KEY_5 = '5',
	KEY_6 = '6',
	KEY_7 = '7',
	KEY_8 = '8',
	KEY_9 = '9',
	KEY_A = 'A',
	KEY_B = 'B',
	KEY_C = 'C',
	KEY_D = 'D',
	KEY_E = 'E',
	KEY_F = 'F',
	KEY_G = 'G',
	KEY_H = 'H',
	KEY_I = 'I',
	KEY_J = 'J',
	KEY_K = 'K',
	KEY_L = 'L',
	KEY_M = 'M',
	KEY_N = 'N',
	KEY_O = 'O',
	KEY_P = 'P',
	KEY_Q = 'Q',
	KEY_R = 'R',
	KEY_S = 'S',
	KEY_T = 'T',
	KEY_U = 'U',
	KEY_V = 'V',
	KEY_W = 'W',
	KEY_X = 'X',
	KEY_Y = 'Y',
	KEY_Z = 'Z',
	KEY_COUNT = 0xFF
} key_code_t;

typedef enum mouse_button {
	MOUSE_BUTTON_LEFT,
	MOUSE_BUTTON_MIDDLE,
	MOUSE_BUTTON_RIGHT,
	MOUSE_BUTTON_COUNT
} mouse_button_t;

CATS_API bool key_down(key_code_t key); // Returns if <key> is currently down
CATS_API bool key_up(key_code_t key); // Returns if <key> is currently not down
CATS_API bool key_pressed(key_code_t key); // Returns if <key> has been pressed this frame
CATS_API bool key_released(key_code_t key); // Returns if <key> has been released this frame

CATS_API bool mouse_button_down(mouse_button_t button); // Returns if <button> is currently down
CATS_API bool mouse_button_up(mouse_button_t button); // Returns if <button> is currently not down
CATS_API bool mouse_button_pressed(mouse_button_t button); // Returns if <button> has been pressed this frame
CATS_API bool mouse_button_released(mouse_button_t button); // Returns if <button> has been released this frame

#endif // INCLUDE_OS_H