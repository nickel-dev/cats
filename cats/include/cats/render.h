#ifndef INCLUDE_RENDER_H
#define INCLUDE_RENDER_H

#include <stdbool.h>
#include <stdint.h>
#include "util.h"
#include "math.h"

typedef enum render_texture_filter {
    SRI_TEXTURE_FILTER_NEAREST,
    SRI_TEXTURE_FILTER_LINEAR
} render_texture_filter_t;

typedef enum render_texture_wrap {
    SRI_TEXTURE_WRAP_REPEAT,
    SRI_TEXTURE_WRAP_CLAMP_TO_EDGE,
    SRI_TEXTURE_WRAP_MIRRORED_REPEAT
} render_texture_wrap_t;

typedef enum render_buffer_type {
    RENDER_BUFFER_VERTEX = 1 << 0,
    RENDER_BUFFER_INDEX = 1 << 1,
    RENDER_BUFFER_UNIFORM = 1 << 2, // @unused: GL_UNIFORM_BUFFER
    RENDER_BUFFER_STORAGE = 1 << 3, // @unused: GL_SHADER_STORAGE_BUFFER
    RENDER_BUFFER_STAGING = 1 << 4  // @unused: GL_PIXEL_UNPACK_BUFFER
} render_buffer_type_t;

typedef enum render_framebuffer_type {
    RENDER_FRAMEBUFFER_COLOR,
    RENDER_FRAMEBUFFER_STENCIL,
    RENDER_FRAMEBUFFER_DEPTH
} render_framebuffer_type_t;

typedef enum {
    RENDER_MODE_NONE, // Defaults to triangle
    RENDER_MODE_POINTS,
    RENDER_MODE_LINES,
    RENDER_MODE_LINE_STRIP,
    RENDER_MODE_LINE_LOOP,
    RENDER_MODE_TRIANGLES,
    RENDER_MODE_TRIANGLE_STRIP,
    RENDER_MODE_TRIANGLE_FAN
} render_mode_t;

typedef enum render_vertex_attribute_type {
    RENDER_VERTEX_FLOAT,
    RENDER_VERTEX_FLOAT2,
    RENDER_VERTEX_FLOAT3,
    RENDER_VERTEX_FLOAT4,
    RENDER_VERTEX_INT,
    RENDER_VERTEX_INT2,
    RENDER_VERTEX_INT3,
    RENDER_VERTEX_INT4,
    RENDER_VERTEX_UINT,
    RENDER_VERTEX_UINT2,
    RENDER_VERTEX_UINT3,
    RENDER_VERTEX_UINT4,
} render_vertex_attribute_type_t;

typedef enum render_shader_type {
    RENDER_SHADER_VERTEX,
    RENDER_SHADER_FRAGMENT,
    RENDER_SHADER_GEOMETRY,
    RENDER_SHADER_COMPUTE,
    RENDER_SHADER_TESS_CONTROL,
    RENDER_SHADER_TESS_EVALUATION
} render_shader_type_t;

typedef struct render_config render_config_t;
typedef struct render_vertex render_vertex_t;
typedef struct render_texture render_texture_t;
typedef struct render_texture_params render_texture_params_t;
typedef struct render_font_glyph render_font_glyph_t;
typedef struct render_font render_font_t;
typedef struct render_buffer render_buffer_t;
typedef struct render_framebuffer render_framebuffer_t;
typedef struct render_vertex_attribute render_vertex_attribute_t;
typedef struct render_vertex_layout render_vertex_layout_t;
typedef struct render_mesh render_mesh_t;

struct render_config {
    bool depth_testing, blending, face_culling, wireframe;
};

struct render_vertex {
    vec3f_t pos;
    vec3f_t normal;
    vec2f_t uv;
};

struct render_texture {
    uint32_t handle;
    int32_t width, height, channels;
};

struct render_texture_params {
    render_texture_filter_t min_filter;
    render_texture_filter_t mag_filter;
    render_texture_wrap_t wrap_s;
    render_texture_wrap_t wrap_t;
    bool generate_mipmaps;
};

// stb_truetype.h: stbtt_packedchar
struct render_font_glyph {
    uint16_t x0, y0, x1, y1; // coordinates of bbox in bitmap
    float xoff, yoff, xadvance;
    float xoff2, yoff2;
};

struct render_font {
    bool valid;
    render_texture_t texture;
    render_font_glyph_t chars[128];
    vec2i_t bitmap_scale;
    float font_size;
};

struct render_buffer {
    uint32_t handle;
    render_buffer_type_t type;
    size_t size;
    void* mapped_ptr;
};

struct render_framebuffer {
    bool valid;
    uint32_t handle;
    int32_t width, height;
    render_framebuffer_type_t type;
    render_texture_t texture;
};

struct render_vertex_attribute {
    uint32_t size;
    render_vertex_attribute_type_t type;
    uint64_t offset;
};

struct render_vertex_layout {
    uint32_t handle;
    uint32_t size;
    render_vertex_attribute_t *attributes;
    uint32_t count;
};

struct render_mesh {
    bool valid;
    render_buffer_t vertex_buffer, index_buffer;
    render_vertex_layout_t vertex_layout;
    uint32_t vertex_count, curr_vertex;
    render_vertex_t *vertices;
    uint32_t index_count, curr_index;
    uint32_t *indices;
};

typedef uint32_t render_shader_t;
typedef uint32_t render_program_t;

CATS_API void render_config_push(render_config_t config); // Pushes a render_config
CATS_API render_config_t render_config_pull(); // Pulls the current render_config

CATS_API render_texture_t render_texture_create(uint8_t *data, int32_t width, int32_t height, int32_t channels, render_texture_params_t params); // Creates a render_texture from an array of bytes, given a size and channel count
CATS_API render_texture_t render_texture_load(const char *path, render_texture_params_t params); // Loads a render_texture from disk
CATS_API void render_texture_delete(render_texture_t *texture); // Deletes a render_texture
CATS_API void render_texture_bind(render_texture_t texture); // Binds a render_texture to the current texture slot

CATS_API render_font_t render_font_create(uint8_t *data, vec2i_t bitmap_scale, float font_size, render_texture_params_t params); // Creates a bitmap font from an array of bytes
CATS_API render_font_t render_font_load(const char *path, vec2i_t bitmap_scale, float font_size, render_texture_params_t params); // Loads a bitmap font from disk
CATS_API void render_font_delete(render_font_t *font); // Deletes a render_font

CATS_API render_buffer_t render_buffer_create(render_buffer_type_t type, uint32_t size, void *data); // Creates a render_buffer, of a render_buffer_type, using the data specified
CATS_API void render_buffer_delete(render_buffer_t *buffer); // Deletes a render_buffer
CATS_API void render_buffer_update(render_buffer_t *buffer, uint32_t offset, uint32_t size, void *data); // Updates the data inside of a render_buffer at a specified offset
CATS_API void render_buffer_map(render_buffer_t *buffer); // Maps a render buffer
CATS_API void render_buffer_unmap(render_buffer_t *buffer); // Unmaps a render buffer

CATS_API render_framebuffer_t render_framebuffer_create(int32_t width, int32_t height, render_framebuffer_type_t type, render_texture_params_t params); // Creates a render_framebuffer of type render_buffer_type, with a specified texture scale.
CATS_API bool render_framebuffer_delete(render_framebuffer_t *framebuffer); // Deletes a render_framebuffer.
CATS_API bool render_framebuffer_bind(render_framebuffer_t *framebuffer); // Binds a render_framebuffer.
CATS_API void render_framebuffer_unbind(int32_t window_width, int32_t window_height); // Unbinds a render_framebuffer and sets the viewport to the specified window scale.

CATS_API render_vertex_layout_t render_vertex_layout_create(render_buffer_t vertex_buffer, render_vertex_attribute_t *attributes, uint32_t count); // Creates a render_vertext_layout using an array of render_vertex_attribute's
CATS_API void render_vertex_layout_delete(render_vertex_layout_t *layout); // Deletes a render_vertex_layout
CATS_API void render_vertex_layout_bind(render_vertex_layout_t layout); // Binds a render_vertex_layout
CATS_API void render_vertex_layout_unbind(); // Unbinds a render_vertex_layout

CATS_API render_mesh_t render_mesh_create(uint32_t vertex_count, uint32_t index_count);
CATS_API render_mesh_t render_mesh_load(const char *path);
CATS_API void render_mesh_delete(render_mesh_t *mesh);
CATS_API void render_mesh_push_vertex(render_mesh_t *mesh, render_vertex_t vertex);
CATS_API void render_mesh_push_index(render_mesh_t *mesh, uint32_t index);
CATS_API void render_mesh_push_vertices(render_mesh_t *mesh, render_vertex_t *vertices, uint32_t count);
CATS_API void render_mesh_push_indices(render_mesh_t *mesh, uint32_t *indices, uint32_t count);
CATS_API bool render_mesh_compile(render_mesh_t *mesh);

CATS_API render_shader_t render_shader_create(const char *source, render_shader_type_t type); // Creates a render_shader using the given GLSL source of a specified type
CATS_API render_shader_t render_shader_load(const char *path, render_shader_type_t type); // Loads a GLSL render_shader from disk with the specified type
CATS_API void render_shader_delete(render_shader_t *shader); // Deletes a render_shader

CATS_API render_program_t render_program_create(render_shader_t *shaders, uint32_t count); // Creates a render_program using an array of render_shader's
CATS_API void render_program_delete(render_program_t *program); // Deletes a render_program
CATS_API void render_program_bind(render_program_t program); // Binds a render_program
CATS_API void render_program_unbind(); // Unbinds a render_program

CATS_API void render_uniform_int(render_program_t program, const char *name, int32_t value);
CATS_API void render_uniform_float(render_program_t program, const char *name, float value);
CATS_API void render_uniform_vec2(render_program_t program, const char *name, vec2f_t value);
CATS_API void render_uniform_vec3(render_program_t program, const char *name, vec3f_t value);
CATS_API void render_uniform_vec4(render_program_t program, const char *name, vec4f_t value);
CATS_API void render_uniform_mat4(render_program_t program, const char *name, mat4_t value);

CATS_API void render_line_width(float line_width);
CATS_API void render_clear(vec3f_t color); // Clears the current rendering buffer and fills it with a specified color
CATS_API void render_draw(render_buffer_t vertex_buffer, render_buffer_t index_buffer, uint32_t index_count, render_vertex_layout_t layout, render_mode_t mode, uint32_t instance_count); // Draws a mesh using the vertex and index buffer, aswell as the vertex layout using a render_mode. The rendered mesh can be instanced using the instance_count parameter. If instance_count is 0, it will not be instanced.
CATS_API void render_draw_vertices(render_buffer_t vertex_buffer, uint32_t vertex_count, render_vertex_layout_t layout, render_mode_t mode, uint32_t instance_count); // Draw a mesh using only the vertex buffer.

// Draw API
typedef enum render_draw_anchor {
    RENDER_DRAW_ANCHOR_LEFT,
    RENDER_DRAW_ANCHOR_CENTER,
    RENDER_DRAW_ANCHOR_RIGHT,
    RENDER_DRAW_ANCHOR_TOP,
    RENDER_DRAW_ANCHOR_MIDDLE,
    RENDER_DRAW_ANCHOR_BOTTOM,
    RENDER_DRAW_ANCHOR_BASELINE
} render_draw_anchor_t;

CATS_API bool render_draw_init();
CATS_API void render_draw_shutdown();
CATS_API void render_draw_projection_matrix_set(mat4_t projection);
CATS_API void render_draw_view_matrix_set(mat4_t view);
CATS_API void render_draw_xform_matrix_set(mat4_t xform);

CATS_API void render_draw_text(render_font_t *font, const char *string, vec2f_t pos, float scale, vec4f_t color, render_draw_anchor_t hor_anchor, render_draw_anchor_t ver_anchor);

CATS_API void render_draw_line(range3_t line, vec4f_t color, float width);
CATS_API void render_draw_rect(range2_t rect, vec4f_t color, bool textured);
CATS_API void render_draw_plane(range3_t plane, vec4f_t color, bool textured);
CATS_API void render_draw_mesh(render_mesh_t *mesh, vec4f_t color, bool textured);

#endif // INCLUDE_RENDER_H
