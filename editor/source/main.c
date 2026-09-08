#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#define CIMGUI_USE_OPENGL3
#define CIMGUI_USE_WIN32
#include <cimgui/cimgui.h>
#include <cimgui/cimgui_impl.h>
#include <cats.h>
#include <stddef.h>
#include <float.h>

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720

static void colorscheme_valve();
static void colorscheme_other();

typedef enum editor_component_element_type {
	EDITOR_COMPONENT_ELEMENT_FLOAT,
	EDITOR_COMPONENT_ELEMENT_VEC2,
	EDITOR_COMPONENT_ELEMENT_VEC3,
	EDITOR_COMPONENT_ELEMENT_VEC4,
} editor_component_element_type_t;

typedef struct editor_component_element editor_component_element_t;
typedef struct editor_component editor_component_t;

struct editor_component_element {
	char *name;
	uint64_t offset;
	editor_component_element_type_t type;
};

struct editor_component {
	editor_component_element_t *elements;
	uint32_t count;
};

static editor_component_t xform_desc = {
	(editor_component_element_t[]) {
		{ "pos", 0, EDITOR_COMPONENT_ELEMENT_VEC3 },
		{ "scale", sizeof(vec3f_t), EDITOR_COMPONENT_ELEMENT_VEC3 },
		{ "rot", sizeof(vec3f_t) * 2, EDITOR_COMPONENT_ELEMENT_VEC3 }
	}, 3
};

static editor_component_t editor_render_desc = { 0 };

static struct { vec3f_t pos, rot; } camera = {
	.pos = { 0.0f, 2.0f, 10.0f },
	.rot = { 0 }
};

static struct {
	bool open;
	render_config_t render_config;
	bool vsync;
} _debug = {
	.open = false,
	.render_config = {
		.depth_testing = true,
		.face_culling = true
	},
	.vsync = true
};

int
main(int argc, char** argv) {
	(void)argc;
	(void)argv;

	os_window_t* window = os_window_create("Editor", WINDOW_WIDTH, WINDOW_HEIGHT, 0, 0, OS_WINDOW_CENTERED | OS_WINDOW_RESIZABLE);
	if (!window) {
		LOG_ERROR("Failed to create window.");
		return 1;
	}
	LOG_INFO("Created window. Width: %d, Height: %d", WINDOW_WIDTH, WINDOW_HEIGHT);

	os_window_vsync(window, true);

	if (!render_draw_init()) {
		LOG_INFO("Exiting the application.");
		return 2;
	}
	LOG_INFO("Initialized draw module.");

	if (!sound_engine_init()) {
		LOG_ERROR("Failed to initialize sound engine.");
		return 2;
	}
	LOG_INFO("Initialized sound engine.");

	render_font_t font = render_font_load("C:\\Windows\\Fonts\\Arial.ttf", (vec2i_t) { 2000, 2000 }, 25.0f, (render_texture_params_t) { 0 });
	if (!font.valid) {
		LOG_ERROR("Failed to load font.");
		return 3;
	}
	LOG_INFO("Loaded font.");

	vec3f_t start_rot = { 0 };
	vec2f_t start_pos = { 0 };
	bool hold_mouse_button = false;
	float sensitivity = 60.0f;

	static float lt, dt;

	render_mesh_t mesh = render_mesh_load("C:\\Users\\Daniel\\Desktop\\untitled.dae");
	if (!mesh.valid) {
		LOG_ERROR("Failed to load mesh.");
		return 4;
	}

	render_vertex_layout_t vl = render_vertex_layout_create(mesh.vertex_buffer, (render_vertex_attribute_t[]) {
		{ .type = RENDER_VERTEX_FLOAT3, .size = sizeof(vec3f_t), .offset = offsetof(render_vertex_t, pos) },
		{ .type = RENDER_VERTEX_FLOAT2, .size = sizeof(vec2f_t), .offset = offsetof(render_vertex_t, uv) },
	}, 2);

	float values[4] = { 0 };

	colorscheme_other();

	char *items[20] = { "Sun Light", "Camera" };
	int curr_item = 0;

	for (uint32_t i = 0; i < 18; ++i) {
		items[i + 2] = "Entity";
	}

	os_event_t event = { 0 };
	while (!event.should_quit) {
		// delta time
		{
			float ct = os_time();
			dt = (ct - lt);
			lt = ct;
		}

		event = os_event_pull(window);

		render_clear((vec3f_t) { 0.1f, 0.1f, 0.1f });

		render_config_push(_debug.render_config);

		if (key_pressed(KEY_ESCAPE))
			event.should_quit = true;

		if (hold_mouse_button) {
			camera.rot = (vec3f_t){ start_rot.x - sensitivity * (event.cursor.y - start_pos.y), start_rot.y + sensitivity * (event.cursor.x - start_pos.x), start_rot.z };

			vec3f_t dir = {
				cosf(DEG_TO_RAD(camera.rot.y + 90.0f)) * cosf(DEG_TO_RAD(camera.rot.x)),
				sinf(DEG_TO_RAD(camera.rot.x)),
				sinf(DEG_TO_RAD(camera.rot.y + 90.0f)) * cosf(DEG_TO_RAD(camera.rot.x))
			};

			vec3f_t front = normalize3(dir);
			vec3f_t right = normalize3(cross3(front, (vec3f_t) { 0.0f, 1.0f, 0.0f }));

			camera.pos = sub3f(camera.pos, mul3f(vec3f_scalar(dt * 10.0f * (key_down(KEY_W) - key_down(KEY_S))), front));
			camera.pos = sub3f(camera.pos, mul3f(vec3f_scalar(dt * 10.0f * (key_down(KEY_D) - key_down(KEY_A))), right));
			camera.pos.y += (key_down(KEY_SPACE) - key_down(KEY_SHIFT)) * 5.0f * dt;
		}

		if (mouse_button_pressed(MOUSE_BUTTON_RIGHT)) {
			hold_mouse_button = true;
			start_pos = event.cursor;
			start_rot = camera.rot;
		} else if (mouse_button_released(MOUSE_BUTTON_RIGHT))
			hold_mouse_button = false;

		mat4_t projection = mat4_projection_perspective(60.0f, (float) event.width / event.height, 0.1f, 1024.0f);
		render_draw_projection_matrix_set(projection);
		mat4_t camera_matrix = mat4_translate(mat4_identity(), (vec3f_t) { -camera.pos.x, -camera.pos.y, -camera.pos.z });
		camera_matrix = mat4_rotate(camera_matrix, (vec3f_t) { 0, 0, 1 }, DEG_TO_RAD(camera.rot.z));
		camera_matrix = mat4_rotate(camera_matrix, (vec3f_t) { 0, 1, 0 }, DEG_TO_RAD(camera.rot.y));
		camera_matrix = mat4_rotate(camera_matrix, (vec3f_t) { 1, 0, 0 }, DEG_TO_RAD(camera.rot.x));
		render_draw_view_matrix_set(camera_matrix);
		render_draw_xform_matrix_set(mat4_identity());

		int32_t grid_scale = 20;
		for (int32_t i = 0; i < grid_scale + 1; ++i) {
			render_draw_line((range3_t) {
				{ i - grid_scale / 2, 0.0f, grid_scale / -2 },
				{ i - grid_scale / 2, 0.0f, grid_scale / 2 },
			}, vec4f_scalar(1.0f), 1);
			render_draw_line((range3_t) {
				{ grid_scale / -2, 0.0f, i - grid_scale / 2 },
				{ grid_scale / 2, 0.0f, i - grid_scale / 2 },
			}, vec4f_scalar(1.0f), 1);
		}

		render_draw_mesh(&mesh, vec4f_scalar(1.0f), false);

		render_draw_line((range3_t) { { 0 }, { 0.5f, 0.0f, 0.0f } }, (vec4f_t) { 1.0f, 0.0f, 0.0f, 1.0f }, 2);
		render_draw_line((range3_t) { { 0 }, { 0.0f, 0.5f, 0.0f } }, (vec4f_t) { 0.0f, 1.0f, 0.0f, 1.0f }, 2);
		render_draw_line((range3_t) { { 0 }, { 0.0f, 0.0f, 0.5f } }, (vec4f_t) { 0.0f, 0.0f, 1.0f, 1.0f }, 2);

		render_draw_projection_matrix_set(mat4_projection_ortho(-event.width / 2, event.width / 2, event.height / 2, -event.height / 2, -1, 1));
		render_draw_view_matrix_set(mat4_identity());

		igNewFrame();

		igSetNextWindowPos((ImVec2_c) { 0 }, 0, (ImVec2_c) { 0 });
		igSetNextWindowSize((ImVec2_c) { 300, event.height / 2 }, 0);
		igBegin("Entities", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);
		igPushItemWidth(-FLT_MIN);
		igListBox_Str_arr("##Entities_Globals", &curr_item, items, 20, 20);
		igEnd();

		igSetNextWindowPos((ImVec2_c) { 0, event.height / 2 }, 0, (ImVec2_c) { 0 });
		igSetNextWindowSize((ImVec2_c) { 300, event.height / 2 }, 0);
		igBegin("Inspector", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);

		char name[20] = { 0 };
		igInputText("Editor name", name, 20, 0, NULL, NULL);
		igSeparator();
		if (igTreeNode_Str("xform")) {
			for (uint32_t i = 0; i < xform_desc.count; ++i) {
				switch (xform_desc.elements[i].type) {
				case EDITOR_COMPONENT_ELEMENT_FLOAT:
					igInputFloat(xform_desc.elements[i].name, &values, 0.1f, 0.5f, "%.1f", 0);
					break;
				case EDITOR_COMPONENT_ELEMENT_VEC2:
					igInputFloat2(xform_desc.elements[i].name, &values, "%.1f", 0);
					break;
				case EDITOR_COMPONENT_ELEMENT_VEC3:
					igInputFloat3(xform_desc.elements[i].name, &values, "%.1f", 0);
					break;
				case EDITOR_COMPONENT_ELEMENT_VEC4:
					igInputFloat4(xform_desc.elements[i].name, &values, "%.1f", 0);
					break;
				default:
					break;
				}
			}
			igButton("Remove Component", (ImVec2_c) { 0 });
			igTreePop();
		}
		igSeparator();
		if (igTreeNode_Str("editor_render")) {
			for (uint32_t i = 0; i < editor_render_desc.count; ++i) {
				switch (editor_render_desc.elements[i].type) {
				case EDITOR_COMPONENT_ELEMENT_FLOAT:
					igInputFloat(editor_render_desc.elements[i].name, &values, 0.1f, 0.5f, "%.1f", 0);
					break;
				case EDITOR_COMPONENT_ELEMENT_VEC2:
					igInputFloat2(editor_render_desc.elements[i].name, &values, "%.1f", 0);
					break;
				case EDITOR_COMPONENT_ELEMENT_VEC3:
					igInputFloat3(editor_render_desc.elements[i].name, &values, "%.1f", 0);
					break;
				case EDITOR_COMPONENT_ELEMENT_VEC4:
					igInputFloat4(editor_render_desc.elements[i].name, &values, "%.1f", 0);
					break;
				default:
					break;
				}
			}
			igButton("Remove Component", (ImVec2_c) { 0 });
			igTreePop();
		}
		igSeparator();

		igButton("Add Component", (ImVec2_c) { 0 });
		igSameLine(0.0f, 10.0f);
		igEnd();

		igBegin("Console", NULL, ImGuiWindowFlags_None);
		igText("@todo");
		igEnd();

		if (key_pressed(KEY_TAB))
			_debug.open = !_debug.open;

		if (_debug.open) {
			igBegin("Debug", &_debug.open, 0);
			igText("delta_time: %f, fps: %d", dt, (int32_t)roundf(1.0f / dt));
			if (igCheckbox("vsync", &_debug.vsync))
				os_window_vsync(window, _debug.vsync);
			if (igTreeNode_Str("render_config")) {
				igCheckbox("depth_testing", &_debug.render_config.depth_testing);
				igCheckbox("blending", &_debug.render_config.blending);
				igCheckbox("face_culling", &_debug.render_config.face_culling);
				igCheckbox("wireframe", &_debug.render_config.wireframe);
				igTreePop();
			}
			igEnd();
		}
		
		igRender();

		os_window_swap_buffers(window);
	}

	render_draw_shutdown();
	LOG_INFO("Shut down the draw module.");
	os_window_delete(window);
	LOG_INFO("Deleted window.");

	return 0;
}

static void
colorscheme_valve() {
	ImVec4_c *colors = igGetStyle()->Colors;
	colors[ImGuiCol_Text] = (ImVec4) { 1.00f, 1.00f, 1.00f, 1.00f };
	colors[ImGuiCol_TextDisabled] = (ImVec4) { 0.50f, 0.50f, 0.50f, 1.00f };
	colors[ImGuiCol_WindowBg] = (ImVec4) { 0.29f, 0.34f, 0.26f, 1.00f };
	colors[ImGuiCol_ChildBg] = (ImVec4) { 0.29f, 0.34f, 0.26f, 1.00f };
	colors[ImGuiCol_PopupBg] = (ImVec4) { 0.24f, 0.27f, 0.20f, 1.00f };
	colors[ImGuiCol_Border] = (ImVec4) { 0.54f, 0.57f, 0.51f, 0.50f };
	colors[ImGuiCol_BorderShadow] = (ImVec4) { 0.14f, 0.16f, 0.11f, 0.52f };
	colors[ImGuiCol_FrameBg] = (ImVec4) { 0.24f, 0.27f, 0.20f, 1.00f };
	colors[ImGuiCol_FrameBgHovered] = (ImVec4) { 0.27f, 0.30f, 0.23f, 1.00f };
	colors[ImGuiCol_FrameBgActive] = (ImVec4) { 0.30f, 0.34f, 0.26f, 1.00f };
	colors[ImGuiCol_TitleBg] = (ImVec4) { 0.24f, 0.27f, 0.20f, 1.00f };
	colors[ImGuiCol_TitleBgActive] = (ImVec4) { 0.29f, 0.34f, 0.26f, 1.00f };
	colors[ImGuiCol_TitleBgCollapsed] = (ImVec4) { 0.00f, 0.00f, 0.00f, 0.51f };
	colors[ImGuiCol_MenuBarBg] = (ImVec4) { 0.24f, 0.27f, 0.20f, 1.00f };
	colors[ImGuiCol_ScrollbarBg] = (ImVec4) { 0.35f, 0.42f, 0.31f, 1.00f };
	colors[ImGuiCol_ScrollbarGrab] = (ImVec4) { 0.28f, 0.32f, 0.24f, 1.00f };
	colors[ImGuiCol_ScrollbarGrabHovered] = (ImVec4) { 0.25f, 0.30f, 0.22f, 1.00f };
	colors[ImGuiCol_ScrollbarGrabActive] = (ImVec4) { 0.23f, 0.27f, 0.21f, 1.00f };
	colors[ImGuiCol_CheckMark] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_SliderGrab] = (ImVec4) { 0.35f, 0.42f, 0.31f, 1.00f };
	colors[ImGuiCol_SliderGrabActive] = (ImVec4) { 0.54f, 0.57f, 0.51f, 0.50f };
	colors[ImGuiCol_Button] = (ImVec4) { 0.29f, 0.34f, 0.26f, 0.40f };
	colors[ImGuiCol_ButtonHovered] = (ImVec4) { 0.35f, 0.42f, 0.31f, 1.00f };
	colors[ImGuiCol_ButtonActive] = (ImVec4) { 0.54f, 0.57f, 0.51f, 0.50f };
	colors[ImGuiCol_Header] = (ImVec4) { 0.35f, 0.42f, 0.31f, 1.00f };
	colors[ImGuiCol_HeaderHovered] = (ImVec4) { 0.35f, 0.42f, 0.31f, 0.6f };
	colors[ImGuiCol_HeaderActive] = (ImVec4) { 0.54f, 0.57f, 0.51f, 0.50f };
	colors[ImGuiCol_Separator] = (ImVec4) { 0.14f, 0.16f, 0.11f, 1.00f };
	colors[ImGuiCol_SeparatorHovered] = (ImVec4) { 0.54f, 0.57f, 0.51f, 1.00f };
	colors[ImGuiCol_SeparatorActive] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_ResizeGrip] = (ImVec4) { 0.19f, 0.23f, 0.18f, 0.00f }; // grip invis
	colors[ImGuiCol_ResizeGripHovered] = (ImVec4) { 0.54f, 0.57f, 0.51f, 1.00f };
	colors[ImGuiCol_ResizeGripActive] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_Tab] = (ImVec4) { 0.35f, 0.42f, 0.31f, 1.00f };
	colors[ImGuiCol_TabHovered] = (ImVec4) { 0.54f, 0.57f, 0.51f, 0.78f };
	//colors[ImGuiCol_TabActive] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	//colors[ImGuiCol_TabUnfocused] = (ImVec4) { 0.24f, 0.27f, 0.20f, 1.00f };
	//colors[ImGuiCol_TabUnfocusedActive] = (ImVec4) { 0.35f, 0.42f, 0.31f, 1.00f };
	colors[ImGuiCol_DockingPreview] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_DockingEmptyBg] = (ImVec4) { 0.20f, 0.20f, 0.20f, 1.00f };
	colors[ImGuiCol_PlotLines] = (ImVec4) { 0.61f, 0.61f, 0.61f, 1.00f };
	colors[ImGuiCol_PlotLinesHovered] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_PlotHistogram] = (ImVec4) { 1.00f, 0.78f, 0.28f, 1.00f };
	colors[ImGuiCol_PlotHistogramHovered] = (ImVec4) { 1.00f, 0.60f, 0.00f, 1.00f };
	colors[ImGuiCol_TextSelectedBg] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_DragDropTarget] = (ImVec4) { 0.73f, 0.67f, 0.24f, 1.00f };
	//colors[ImGuiCol_NavHighlight] = (ImVec4) { 0.59f, 0.54f, 0.18f, 1.00f };
	colors[ImGuiCol_NavWindowingHighlight] = (ImVec4) { 1.00f, 1.00f, 1.00f, 0.70f };
	colors[ImGuiCol_NavWindowingDimBg] = (ImVec4) { 0.80f, 0.80f, 0.80f, 0.20f };
	colors[ImGuiCol_ModalWindowDimBg] = (ImVec4) { 0.80f, 0.80f, 0.80f, 0.35f };

	ImGuiStyle *style = igGetStyle();
	style->FrameBorderSize = 1.0f;
	style->WindowRounding = 0.0f;
	style->ChildRounding = 0.0f;
	style->FrameRounding = 0.0f;
	style->PopupRounding = 0.0f;
	style->ScrollbarRounding = 0.0f;
	style->GrabRounding = 0.0f;
	style->TabRounding = 0.0f;
}

static void
colorscheme_other() {
	ImGuiStyle *style = igGetStyle();
	ImVec4_c *colors = style->Colors;

	style->WindowBorderSize = 1.0f;
	style->ChildBorderSize = 1.0f;
	style->PopupBorderSize = 1.0f;
	style->FrameBorderSize = 1.0f;

	style->WindowRounding = 0.0f;
	style->ChildRounding = 0.0f;
	style->FrameRounding = 0.0f;
	style->PopupRounding = 0.0f;
	style->GrabRounding = 0.0f;

	colors[ImGuiCol_Text] = (ImVec4_c) {0.69f, 0.69f, 0.69f, 1.00f };
	colors[ImGuiCol_TextDisabled] = (ImVec4_c) {0.35f, 0.35f, 0.35f, 1.00f };
	colors[ImGuiCol_WindowBg] = (ImVec4_c) {0.18f, 0.18f, 0.18f, 1.00f };
	colors[ImGuiCol_ChildBg] = (ImVec4_c) {0.00f, 0.00f, 0.00f, 0.00f };
	colors[ImGuiCol_PopupBg] = (ImVec4_c) {0.18f, 0.18f, 0.18f, 1.00f };
	colors[ImGuiCol_Border] = (ImVec4_c) {0.22f, 0.22f, 0.22f, 1.00f };
	colors[ImGuiCol_BorderShadow] = (ImVec4_c) {0.00f, 0.00f, 0.00f, 0.00f };
	colors[ImGuiCol_FrameBg] = (ImVec4_c) {0.15f, 0.15f, 0.15f, 1.00f };
	colors[ImGuiCol_FrameBgHovered] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 1.00f };
	colors[ImGuiCol_FrameBgActive] = (ImVec4_c) {0.39f, 0.39f, 0.39f, 1.00f };
	colors[ImGuiCol_TitleBg] = (ImVec4_c) {0.15f, 0.15f, 0.15f, 1.00f };
	colors[ImGuiCol_TitleBgActive] = (ImVec4_c) {0.18f, 0.18f, 0.18f, 1.00f };
	colors[ImGuiCol_TitleBgCollapsed] = (ImVec4_c) {0.15f, 0.15f, 0.15f, 1.00f };
	colors[ImGuiCol_MenuBarBg] = (ImVec4_c) {0.14f, 0.14f, 0.14f, 1.00f };
	colors[ImGuiCol_ScrollbarBg] = (ImVec4_c) {0.18f, 0.18f, 0.18f, 1.00f };
	colors[ImGuiCol_ScrollbarGrab] = (ImVec4_c) {0.31f, 0.31f, 0.31f, 1.00f };
	colors[ImGuiCol_ScrollbarGrabHovered] = (ImVec4_c) {0.41f, 0.41f, 0.41f, 1.00f };
	colors[ImGuiCol_ScrollbarGrabActive] = (ImVec4_c) {0.51f, 0.51f, 0.51f, 1.00f };
	colors[ImGuiCol_CheckMark] = (ImVec4_c) {0.69f, 0.69f, 0.69f, 1.00f };
	colors[ImGuiCol_CheckboxSelectedBg] = (ImVec4_c) {0.15f, 0.15f, 0.15f, 0.50f };
	colors[ImGuiCol_SliderGrab] = (ImVec4_c) {0.40f, 0.40f, 0.40f, 1.00f };
	colors[ImGuiCol_SliderGrabActive] = (ImVec4_c) {0.59f, 0.59f, 0.59f, 1.00f };
	colors[ImGuiCol_Button] = (ImVec4_c) {0.22f, 0.22f, 0.22f, 1.00f };
	colors[ImGuiCol_ButtonHovered] = (ImVec4_c) {0.15f, 0.15f, 0.15f, 1.00f };
	colors[ImGuiCol_ButtonActive] = (ImVec4_c) {0.12f, 0.12f, 0.12f, 1.00f };
	colors[ImGuiCol_Header] = (ImVec4_c) {0.18f, 0.18f, 0.18f, 0.00f };
	colors[ImGuiCol_HeaderHovered] = (ImVec4_c) {0.22f, 0.22f, 0.22f, 0.78f };
	colors[ImGuiCol_HeaderActive] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 0.78f };
	colors[ImGuiCol_Separator] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 0.50f };
	colors[ImGuiCol_SeparatorHovered] = (ImVec4_c) {0.49f, 0.49f, 0.49f, 0.78f };
	colors[ImGuiCol_SeparatorActive] = (ImVec4_c) {0.69f, 0.69f, 0.69f, 1.00f };
	colors[ImGuiCol_ResizeGrip] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 1.00f };
	colors[ImGuiCol_ResizeGripHovered] = (ImVec4_c) {0.49f, 0.49f, 0.49f, 1.00f };
	colors[ImGuiCol_ResizeGripActive] = (ImVec4_c) {0.69f, 0.69f, 0.69f, 1.00f };
	colors[ImGuiCol_InputTextCursor] = (ImVec4_c) {0.78f, 0.78f, 0.78f, 1.00f };
	colors[ImGuiCol_TabHovered] = (ImVec4_c) {0.49f, 0.49f, 0.49f, 0.80f };
	colors[ImGuiCol_Tab] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 1.00f };
	colors[ImGuiCol_TabSelected] = (ImVec4_c) {0.39f, 0.39f, 0.39f, 1.00f };
	colors[ImGuiCol_TabSelectedOverline] = (ImVec4_c) {0.15f, 0.15f, 0.15f, 1.00f };
	colors[ImGuiCol_TabDimmed] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 0.78f };
	colors[ImGuiCol_TabDimmedSelected] = (ImVec4_c) {0.39f, 0.39f, 0.39f, 0.78f };
	colors[ImGuiCol_TabDimmedSelectedOverline] = (ImVec4_c) {0.50f, 0.50f, 0.50f, 0.00f };
	colors[ImGuiCol_DockingPreview] = (ImVec4_c) {0.69f, 0.69f, 0.69f, 0.78f };
	colors[ImGuiCol_DockingEmptyBg] = (ImVec4_c) {0.22f, 0.22f, 0.22f, 1.00f };
	colors[ImGuiCol_PlotLines] = (ImVec4_c) {0.61f, 0.61f, 0.61f, 1.00f };
	colors[ImGuiCol_PlotLinesHovered] = (ImVec4_c) {1.00f, 0.43f, 0.35f, 1.00f };
	colors[ImGuiCol_PlotHistogram] = (ImVec4_c) {0.90f, 0.70f, 0.00f, 1.00f };
	colors[ImGuiCol_PlotHistogramHovered] = (ImVec4_c) {1.00f, 0.60f, 0.00f, 1.00f };
	colors[ImGuiCol_TableHeaderBg] = (ImVec4_c) {0.19f, 0.19f, 0.20f, 1.00f };
	colors[ImGuiCol_TableBorderStrong] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 1.00f };
	colors[ImGuiCol_TableBorderLight] = (ImVec4_c) {0.29f, 0.29f, 0.29f, 0.50f };
	colors[ImGuiCol_TableRowBg] = (ImVec4_c) {0.00f, 0.00f, 0.00f, 0.00f };
	colors[ImGuiCol_TableRowBgAlt] = (ImVec4_c) {1.00f, 1.00f, 1.00f, 0.06f };
	colors[ImGuiCol_TextLink] = (ImVec4_c) {0.29f, 0.50f, 1.00f, 1.00f };
	colors[ImGuiCol_TextSelectedBg] = (ImVec4_c) {0.26f, 0.59f, 0.98f, 0.35f };
	colors[ImGuiCol_TreeLines] = (ImVec4_c) {0.43f, 0.43f, 0.50f, 0.50f };
	colors[ImGuiCol_DragDropTarget] = (ImVec4_c) {1.00f, 1.00f, 0.00f, 0.90f };
	colors[ImGuiCol_DragDropTargetBg] = (ImVec4_c) {0.00f, 0.00f, 0.00f, 0.00f };
	colors[ImGuiCol_UnsavedMarker] = (ImVec4_c) {0.69f, 0.69f, 0.69f, 1.00f };
	colors[ImGuiCol_NavCursor] = (ImVec4_c) {0.98f, 0.98f, 0.98f, 1.00f };
	colors[ImGuiCol_NavWindowingHighlight] = (ImVec4_c) {1.00f, 1.00f, 1.00f, 0.70f };
	colors[ImGuiCol_NavWindowingDimBg] = (ImVec4_c) {0.80f, 0.80f, 0.80f, 0.20f };
	colors[ImGuiCol_ModalWindowDimBg] = (ImVec4_c) {0.80f, 0.80f, 0.80f, 0.35f };
}