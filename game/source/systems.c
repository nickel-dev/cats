#include <cats.h>
#include <runtime.h>

#define CHUNK_WIDTH  16
#define CHUNK_HEIGHT 16

/*
- static component id
- component descriptor
*/

typedef struct chunk chunk_t;

static struct { vec3f_t pos, rot; } camera = {
	.pos = { 0.0f, 2.0f, 10.0f },
	.rot = { 0 }
};

vec3f_t start_rot = { 0 };
vec2f_t start_pos = { 0 };
bool hold_mouse_button = false;
float sensitivity = 200.0f;

struct chunk {
	uint8_t blocks[CHUNK_WIDTH][CHUNK_HEIGHT][CHUNK_WIDTH];
	render_mesh_t mesh;
} chunk;

typedef enum chunk_face {
	CHUNK_FACE_TOP,
	CHUNK_FACE_BOTTOM,
	CHUNK_FACE_RIGHT,
	CHUNK_FACE_LEFT,
	CHUNK_FACE_FRONT,
	CHUNK_FACE_BACK
} chunk_face_t;

static void
chunk_face_add(chunk_t *chunk, chunk_face_t face, vec3f_t pos) {
	render_vertex_t vertices[4];
	switch (face) {
	default:
	case CHUNK_FACE_TOP:
		vertices[0] = (render_vertex_t){ { pos.x + 0.5f, pos.y + 0.5f, pos.z - 0.5f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f } };
		vertices[1] = (render_vertex_t){ { pos.x - 0.5f, pos.y + 0.5f, pos.z - 0.5f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f } };
		vertices[2] = (render_vertex_t){ { pos.x - 0.5f, pos.y + 0.5f, pos.z + 0.5f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f } };
		vertices[3] = (render_vertex_t){ { pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f } };
		break;
	case CHUNK_FACE_BOTTOM:
		vertices[0] = (render_vertex_t){ { pos.x - 0.5f, pos.y - 0.5f, pos.z - 0.5f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f } };
		vertices[1] = (render_vertex_t){ { pos.x + 0.5f, pos.y - 0.5f, pos.z - 0.5f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f } };
		vertices[2] = (render_vertex_t){ { pos.x + 0.5f, pos.y - 0.5f, pos.z + 0.5f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 1.0f } };
		vertices[3] = (render_vertex_t){ { pos.x - 0.5f, pos.y - 0.5f, pos.z + 0.5f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f } };
		break;
	case CHUNK_FACE_RIGHT:
		vertices[0] = (render_vertex_t){ { pos.x + 0.5f, pos.y - 0.5f, pos.z - 0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f } };
		vertices[1] = (render_vertex_t){ { pos.x + 0.5f, pos.y + 0.5f, pos.z - 0.5f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f } };
		vertices[2] = (render_vertex_t){ { pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f } };
		vertices[3] = (render_vertex_t){ { pos.x + 0.5f, pos.y - 0.5f, pos.z + 0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f } };
		break;
	case CHUNK_FACE_LEFT:
		vertices[0] = (render_vertex_t){ { pos.x - 0.5f, pos.y + 0.5f, pos.z - 0.5f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f } };
		vertices[1] = (render_vertex_t){ { pos.x - 0.5f, pos.y - 0.5f, pos.z - 0.5f }, { -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f } };
		vertices[2] = (render_vertex_t){ { pos.x - 0.5f, pos.y - 0.5f, pos.z + 0.5f }, { -1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f } };
		vertices[3] = (render_vertex_t){ { pos.x - 0.5f, pos.y + 0.5f, pos.z + 0.5f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f } };
		break;
	case CHUNK_FACE_FRONT:
		vertices[0] = (render_vertex_t){ { pos.x - 0.5f, pos.y - 0.5f, pos.z + 0.5f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } };
		vertices[1] = (render_vertex_t){ { pos.x + 0.5f, pos.y - 0.5f, pos.z + 0.5f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f } };
		vertices[2] = (render_vertex_t){ { pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f } };
		vertices[3] = (render_vertex_t){ { pos.x - 0.5f, pos.y + 0.5f, pos.z + 0.5f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f } };
		break;
	case CHUNK_FACE_BACK:
		vertices[0] = (render_vertex_t){ { pos.x + 0.5f, pos.y - 0.5f, pos.z - 0.5f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f } };
		vertices[1] = (render_vertex_t){ { pos.x - 0.5f, pos.y - 0.5f, pos.z - 0.5f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f } };
		vertices[2] = (render_vertex_t){ { pos.x - 0.5f, pos.y + 0.5f, pos.z - 0.5f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 1.0f } };
		vertices[3] = (render_vertex_t){ { pos.x + 0.5f, pos.y + 0.5f, pos.z - 0.5f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f } };
	}
	uint32_t indices[] = {
		chunk->mesh.curr_vertex + 0,
		chunk->mesh.curr_vertex + 1,
		chunk->mesh.curr_vertex + 3,
		chunk->mesh.curr_vertex + 1,
		chunk->mesh.curr_vertex + 2,
		chunk->mesh.curr_vertex + 3
	};
	render_mesh_push_vertices(&chunk->mesh, vertices, 4);
	render_mesh_push_indices(&chunk->mesh, indices, 6);
}

static void
chunk_build() {
	uint32_t face_count = 0;
	for (int32_t x = 0; x < CHUNK_WIDTH; ++x) {
		for (int32_t z = 0; z < CHUNK_WIDTH; ++z) {
			for (int32_t y = 0; y < CHUNK_HEIGHT; ++y) {
				if (chunk.blocks[x][y][z]) {
					if (y == CHUNK_HEIGHT - 1 || !chunk.blocks[x][y + 1][z]) chunk_face_add(&chunk, CHUNK_FACE_TOP, (vec3f_t) { x, y, z });
					if (y == 0 || !chunk.blocks[x][y - 1][z]) chunk_face_add(&chunk, CHUNK_FACE_BOTTOM, (vec3f_t) { x, y, z });
					if (x == CHUNK_WIDTH - 1 || !chunk.blocks[x + 1][y][z]) chunk_face_add(&chunk, CHUNK_FACE_RIGHT, (vec3f_t) { x, y, z });
					if (x == 0 || !chunk.blocks[x - 1][y][z]) chunk_face_add(&chunk, CHUNK_FACE_LEFT, (vec3f_t) { x, y, z });
					if (z == CHUNK_WIDTH - 1 || !chunk.blocks[x][y][z + 1]) chunk_face_add(&chunk, CHUNK_FACE_FRONT, (vec3f_t) { x, y, z });
					if (z == 0 || !chunk.blocks[x][y][z - 1]) chunk_face_add(&chunk, CHUNK_FACE_BACK, (vec3f_t) { x, y, z });
				}
			}
		}
	}
	render_mesh_compile(&chunk.mesh);
}

CATS_API runtime_descriptor_t
init(void) {
	return (runtime_descriptor_t) {
		.title = "Game",
		.x = 0,
		.y = 0,
		.width = 1280,
		.height = 720,
		.window_flags = OS_WINDOW_CENTERED,
		.vsync = false
	};
}

CATS_API void
start(void) {
	render_config_push((render_config_t) {
		.depth_testing = true,
		.face_culling = true
	});

	for (uint32_t x = 0; x < CHUNK_WIDTH; ++x) {
		for (uint32_t z = 0; z < CHUNK_WIDTH; ++z) {
			uint32_t max = rand() % CHUNK_HEIGHT;
			for (uint32_t y = 0; y < CHUNK_HEIGHT; ++y) {
				if (y >= max) break;
				chunk.blocks[x][y][z] = true;
			}
		}
	}

	chunk.mesh = render_mesh_create(60000, 120000);
	chunk_build();
}

CATS_API void
update(os_event_t *event, float dt) {
	render_clear((vec3f_t) { (event->cursor.x + 1.0f) / 2, (event->cursor.y + 1.0f) / 2, 0.5f });
	
	// camera movement
	if (hold_mouse_button) {
		camera.rot = (vec3f_t){ start_rot.x - sensitivity * (event->cursor.y - start_pos.y), start_rot.y + sensitivity * (event->cursor.x - start_pos.x), start_rot.z };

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
		start_pos = event->cursor;
		start_rot = camera.rot;
	} else if (mouse_button_released(MOUSE_BUTTON_RIGHT))
		hold_mouse_button = false;

	mat4_t projection = mat4_projection_perspective(60.0f, (float) event->width / event->height, 0.1f, 1024.0f);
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

	//entity_components_each((component_t[]) { 0 }, 1, NULL);
	render_draw_mesh(&chunk.mesh, vec4f_scalar(1.0f), false);
	LOG_INFO("%f", dt);
}

CATS_API void
shutdown(void) {
	return;
}