#define WIN32_LEAN_AND_MEAN
#define VC_EXTRALEAN
#define NOMINMAX
#ifdef UNICODE
#undef UNICODE
#endif
#include <Windows.h>
#include <Xinput.h>

#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#define CIMGUI_USE_OPENGL3
#define CIMGUI_USE_WIN32
#include <cimgui/cimgui.h>
#include <cimgui/cimgui_impl.h>

#include <stdbool.h>
#include <stdint.h>
#include "cats/util.h"
#include "cats/math.h"
#include "cats/os.h"

static os_event_t _event;
static bool _curr_keyboard[KEY_COUNT], _last_keyboard[KEY_COUNT];
static bool _curr_mouse_buttons[MOUSE_BUTTON_COUNT], _last_mouse_buttons[MOUSE_BUTTON_COUNT];

extern __declspec(dllimport) LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

//
// WGL extensions
//

#define WGL_CONTEXT_MAJOR_VERSION_ARB   0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB   0x2092
#define WGL_CONTEXT_FLAGS_ARB           0x2094
#define WGL_CONTEXT_COREPROFILE_BIT_ARB 0x00000001
#define WGL_CONTEXT_PROFILE_MASK_ARB    0x9126

typedef HGLRC(WINAPI* PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC hDC, HGLRC hShareContext, const int *attribList);
typedef BOOL(WINAPI* PFNWGLSWAPINTERVALEXTPROC)(int interval);
static PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB;
static PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT;

static inline bool
_os_wgl_extensions_load() {
	wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
	if (!wglCreateContextAttribsARB) {
		LOG_ERROR("Failed to load WGL extensions wglCreateContextAttribsARB. Error code: %lu", GetLastError());
		return false;
	}
	wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
	if (!wglSwapIntervalEXT) {
		LOG_ERROR("Failed to load WGL extensions wglSwapIntervalEXT. Error code: %lu", GetLastError());
		return false;
	}
	return true;
}

//
// Platform
//

CATS_API dynamic_library_t *
dynamic_library_load(const char *path) {
	HINSTANCE handle = NULL;
	handle = LoadLibraryA(TEXT(path));
	if (!handle)
		LOG_ERROR("Failed to load library from disk. Path: %s, Error code: %lu", path, GetLastError());
	return (dynamic_library_t *)handle;
}

CATS_API bool
dynamic_library_unload(dynamic_library_t dl) {
	if (!FreeLibrary((HMODULE)dl)) {
		LOG_ERROR("Failed to unload dynamic_library. Error code: %lu", GetLastError());
		return true;
	}
	return false;
}

CATS_API void *
dynamic_library_proc(dynamic_library_t dl, const char *name) {
	FARPROC proc = NULL;
	proc = GetProcAddress((HMODULE)dl, (LPCSTR)name);
	if (!proc)
		LOG_ERROR("Failed to get process adress. Name: %s, Error code: %lu", name, GetLastError());
	return proc;
}

CATS_API float
os_time() {
	LARGE_INTEGER frequency;
	LARGE_INTEGER currentTimeValue;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&currentTimeValue);
	return (float)currentTimeValue.QuadPart / frequency.QuadPart;
}

//
// Window
//

struct os_window {
	WNDCLASSEXA wc;
	HWND handle;
	HDC device;
	HGLRC context;
	os_window_flags_t flags;
};

static LRESULT CALLBACK
_os_window_proc_cb(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	uint32_t vk_code = (uint32_t)wParam;

	if (ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
		return true;

	switch (uMsg) {
	case WM_DESTROY:
	case WM_CLOSE:
		_event.should_quit = true;
		PostQuitMessage(0);
		break;

	case WM_ERASEBKGND: {
		HDC hdc = (HDC)wParam;
		RECT rect;
		GetClientRect(hWnd, &rect);
		HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
		FillRect(hdc, &rect, hBrush);
		DeleteObject(hBrush);
		return TRUE;
	} break;

	case WM_PAINT: {
		PAINTSTRUCT ps = { 0 };
		BeginPaint(hWnd, &ps);
		EndPaint(hWnd, &ps);
	} break;

	case WM_SIZE:
		_event.width = LOWORD(lParam);
		_event.height = HIWORD(lParam);
		if (glViewport)
			glViewport(0, 0, _event.width, _event.height);
		break;

	case WM_MOVE:
		_event.x = LOWORD(lParam);
		_event.y = HIWORD(lParam);
		break;

	case WM_SYSKEYDOWN:
	case WM_KEYDOWN:
		_curr_keyboard[vk_code] = true;
		if (vk_code == VK_MENU) // Stop the program from halting when ALT key is pressed
			return FALSE;
		break;

	case WM_SYSKEYUP:
	case WM_KEYUP:
		_curr_keyboard[vk_code] = false;
		break;

	case WM_MOUSEMOVE: {
		int32_t x = LOWORD(lParam);
		int32_t y = HIWORD(lParam);
		if (x <= 0) { _event.cursor.x = 0.0f; }
		else { _event.cursor.x = (float)x / _event.width * 2; }
		if (y <= 0) { _event.cursor.y = 0.0f; }
		else { _event.cursor.y = (float)y / _event.height * -2; }
		_event.cursor.x -= 1.0f;
		_event.cursor.y += 1.0f;
	} break;

		// mouse buttons
	case WM_LBUTTONDOWN:
		_curr_mouse_buttons[MOUSE_BUTTON_LEFT] = true;
		break;

	case WM_LBUTTONUP:
		_curr_mouse_buttons[MOUSE_BUTTON_LEFT] = false;
		break;

	case WM_MBUTTONDOWN:
		_curr_mouse_buttons[MOUSE_BUTTON_MIDDLE] = true;
		break;

	case WM_MBUTTONUP:
		_curr_mouse_buttons[MOUSE_BUTTON_MIDDLE] = false;
		break;

	case WM_RBUTTONDOWN:
		_curr_mouse_buttons[MOUSE_BUTTON_RIGHT] = true;
		break;

	case WM_RBUTTONUP:
		_curr_mouse_buttons[MOUSE_BUTTON_RIGHT] = false;
		break;

	default:
		break;
	}

	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

static inline DWORD
_os_window_style_get(int32_t *x, int32_t *y, int32_t *width, int32_t *height, os_window_flags_t flags) {
	int32_t screen_width = GetSystemMetrics(SM_CXSCREEN);
	int32_t screen_height = GetSystemMetrics(SM_CYSCREEN);

	if (flags & OS_WINDOW_FULLSCREEN) {
		*x = 0;
		*y = 0;
		*width = screen_width;
		*height = screen_height;
		return WS_POPUP;
	}

	DWORD style = WS_OVERLAPPEDWINDOW;

	if (!(flags & OS_WINDOW_RESIZABLE))
		style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);

	if (flags & OS_WINDOW_MAXIMIZED)
		style |= WS_MAXIMIZE;

	if (flags & OS_WINDOW_MINIMIZED)
		style |= WS_MINIMIZE;

	if (flags & OS_WINDOW_CENTERED) {
		*x = (screen_width - *width) / 2;
		*y = (screen_height - *height) / 2;
	}

	return style;
}

static inline bool
_os_window_opengl_init(os_window_t *window) {
	PIXELFORMATDESCRIPTOR pfd = {
		.nSize = sizeof(PIXELFORMATDESCRIPTOR),
		.nVersion = 1,
		.dwFlags = PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW | PFD_DOUBLEBUFFER,
		.iPixelType = PFD_TYPE_RGBA,
		.cColorBits = 24,
		.cDepthBits = 32,
		.cStencilBits = 8
	};

	int32_t pixel_format = ChoosePixelFormat(window->device, &pfd);
	if (!SetPixelFormat(window->device, pixel_format, &pfd)) {
		LOG_ERROR("Failed to set pixel format. Error code: %lu", GetLastError());
		return false;
	}

	// Create a temporary HLGRC to init OpenGL
	HGLRC temprc = wglCreateContext(window->device);
	if (!temprc) {
		LOG_ERROR("Failed to create temporary OpenGL context. Error code: %lu", GetLastError());
		return false;
	}

	wglMakeCurrent(window->device, temprc);
	if (!_os_wgl_extensions_load()) {
		LOG_ERROR("Failed to load WGL extensions.");
		return false;
	}

	const int32_t attrib_list[] = {
		WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
		WGL_CONTEXT_MINOR_VERSION_ARB, 3,
		WGL_CONTEXT_FLAGS_ARB, 0,
		WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COREPROFILE_BIT_ARB,
		0
	};

	window->context = wglCreateContextAttribsARB(window->device, 0, attrib_list);
	if (!window->context) {
		LOG_ERROR("Failed to create os_window OpenGL context. Error code: %lu", GetLastError());
		return false;
	}

	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(temprc);
	wglMakeCurrent(window->device, window->context);

	if (!gladLoaderLoadGL()) {
		LOG_ERROR("Failed to load OpenGL extensions.");
		return false;
	}

	// Set window viewport
	RECT client_rect = { 0 };
	GetClientRect(window->handle, &client_rect);
	range2_t viewport = { { 0 }, { (float)client_rect.right, (float)client_rect.bottom } };
	glViewport((GLint)viewport.min.x, (GLint)viewport.min.y, (GLsizei)viewport.max.x, (GLsizei)viewport.max.y);
	return true;
}

CATS_API os_window_t *
os_window_create(const char *title, int32_t width, int32_t height, int32_t x, int32_t y, os_window_flags_t flags) {
	os_window_t *window = (os_window_t*)calloc(1, sizeof(os_window_t));
	if (!window) {
		LOG_ERROR("Failed to allocate memory for os_window.");
		return NULL;
	}

	// window class
	window->wc = (WNDCLASSEXA) {
		.cbSize = sizeof(window->wc),
		.style = CS_HREDRAW | CS_VREDRAW,
		.lpfnWndProc = (WNDPROC)_os_window_proc_cb,
		.cbClsExtra = 0,
		.cbWndExtra = 0,
		.hInstance = NULL,
		.hIcon = LoadIcon(NULL, IDI_APPLICATION),
		.hIconSm = window->wc.hIcon,
		.hCursor = LoadCursor(NULL, IDC_ARROW),
		.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1),
		.lpszMenuName = NULL,
		.lpszClassName = (LPCSTR)title
	};

	if (!RegisterClassExA(&window->wc)) {
		LOG_ERROR("Failed to register window class.");
		return NULL;
	}

	DWORD style = _os_window_style_get(&x, &y, &width, &height, flags);
	window->handle = CreateWindowExA(0, window->wc.lpszClassName, window->wc.lpszClassName, style, x, y, width, height, 0, 0, 0, NULL);
	if (!window->handle) {
		LOG_ERROR("Failed to create window handle. Error code: %lu", GetLastError());
		return NULL;
	}

	window->device = GetDC(window->handle);
	if (!window->device) {
		LOG_ERROR("Failed to get window device context handle. Error code: %lu", GetLastError());
		return NULL;
	}

	if (!_os_window_opengl_init(window)) {
		LOG_ERROR("Failed to initialize OpenGL.");
		return NULL;
	}

	LOG_INFO("Initialized OpenGL.\n| Version:\t%s\n| Vendor:\t%s\n| Renderer:\t%s\n| GLSL Version:\t%s", glGetString(GL_VERSION), glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_SHADING_LANGUAGE_VERSION));

	if (!igCreateContext(NULL)) {
		LOG_ERROR("Failed to create ImGui context.");
		return NULL;
	}

	if (!ImGui_ImplWin32_InitForOpenGL(window->handle)) {
		LOG_ERROR("Failed to initialize ImGui Win32 for OpenGL.");
		return NULL;
	}

	ImGui_ImplOpenGL3_Init("#version 330 core");

	LOG_INFO("Initialized ImGui.");

	ShowWindow(window->handle, SW_SHOW);
	SetForegroundWindow(window->handle);
	return window;
}

// @todo: Do we care if this fails?
void os_window_delete(os_window_t *window) {
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplWin32_Shutdown();
	igDestroyContext(NULL);
	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(window->context);
	CloseWindow(window->handle);
	ReleaseDC(window->handle, window->device);
	DestroyWindow(window->handle);
	UnregisterClassA(window->wc.lpszClassName, window->wc.hInstance);
	free(window);
}

void os_window_swap_buffers(os_window_t *window) {
	if (window) {
		ImDrawData *data = igGetDrawData();
		if (data)
			ImGui_ImplOpenGL3_RenderDrawData(data);
		glFinish();
		SwapBuffers(window->device);
	}
}

CATS_API void
os_window_vsync(os_window_t *window, bool enabled) {
	if (window)
		wglSwapIntervalEXT(enabled);
}

CATS_API void
os_window_title(os_window_t *window, const char *title) {
	if (window)
		SetWindowText(window->handle, (LPCSTR)title);
}

CATS_API os_window_flags_t
os_window_flags_get(os_window_t* window) {
	return window->flags;
}

// Event
CATS_API os_event_t
os_event_pull(os_window_t *window) {
	(void)window; // Unused
	memcpy(_last_keyboard, _curr_keyboard, KEY_COUNT);
	memcpy(_last_mouse_buttons, _curr_mouse_buttons, MOUSE_BUTTON_COUNT);
	MSG msg = { 0 };
	while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
		//if (msg.message == WM_QUIT)
		//	_event.should_quit = true;
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	ImGui_ImplWin32_NewFrame();
	ImGui_ImplOpenGL3_NewFrame();
	return _event;
}

CATS_API const os_event_t *
os_event_peek() {
	return &_event;
}

//
// Input
//

// Keyboard
bool key_down(key_code_t key) { return _curr_keyboard[key]; }
bool key_up(key_code_t key) { return !_curr_keyboard[key]; }
bool key_pressed(key_code_t key) { return _curr_keyboard[key] && !_last_keyboard[key]; }
bool key_released(key_code_t key) { return !_curr_keyboard[key] && _last_keyboard[key]; }

// Mouse
bool mouse_button_down(mouse_button_t button) { return _curr_mouse_buttons[button]; }
bool mouse_button_up(mouse_button_t button) { return !_curr_mouse_buttons[button]; }
bool mouse_button_pressed(mouse_button_t button) { return _curr_mouse_buttons[button] && !_last_mouse_buttons[button]; }
bool mouse_button_released(mouse_button_t button) { return !_curr_mouse_buttons[button] && _last_mouse_buttons[button]; }