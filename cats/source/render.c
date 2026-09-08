#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb/stb_truetype.h>
#include <glad/gl.h>
#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "cats/util.h"
#include "cats/math.h"
#include "cats/render.h"

#define _RENDER_FILTER(x) (((x) == SRI_TEXTURE_FILTER_NEAREST) ? (GL_NEAREST) : (GL_LINEAR))
// TODO: Fix GL_MIRRORED_REPEAT and GL_CLAMP_TO_EDGE
#define _RENDER_WRAP(x) (((x) == SRI_TEXTURE_WRAP_REPEAT) ? (GL_REPEAT) : (((x) == SRI_TEXTURE_WRAP_CLAMP_TO_EDGE) ? (GL_CLAMP_TO_EDGE) : (GL_MIRRORED_REPEAT)))

static render_config_t _config;

CATS_API void
render_config_push(render_config_t config) {
	(config.depth_testing ? glEnable : glDisable)(GL_DEPTH_TEST);
	(config.blending ? glEnable : glDisable)(GL_BLEND);
	(config.face_culling ? glEnable : glDisable)(GL_CULL_FACE);
	glPolygonMode(GL_FRONT_AND_BACK, (config.wireframe ? GL_LINE : GL_FILL));
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	_config = config;
}

CATS_API render_config_t
render_config_pull() {
	return _config;
}

CATS_API render_texture_t
render_texture_create(uint8_t *data, int32_t width, int32_t height, int32_t channels, render_texture_params_t params) {
	render_texture_t t = { 0, width, height, channels };
	glGenTextures(1, &t.handle);
	if (!t.handle) {
		LOG_ERROR("Failed to generate texture handle. Error: %s", glGetString(glGetError()));
		return t;
	}

	glBindTexture(GL_TEXTURE_2D, t.handle);

	uint32_t mode = GL_RED;
	switch (channels) {
	case 3:
		mode = GL_RGB;
		break;
	case 4:
		mode = GL_RGBA;
		break;
	default:
		break;
	}

	glTexImage2D(GL_TEXTURE_2D, 0, mode, width, height, 0, mode, GL_UNSIGNED_BYTE, data);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, _RENDER_FILTER(params.min_filter));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, _RENDER_FILTER(params.mag_filter));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, _RENDER_WRAP(params.wrap_s));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, _RENDER_WRAP(params.wrap_t));
	if (params.generate_mipmaps)
		glGenerateMipmap(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, 0);
	return t;
}

CATS_API render_texture_t
render_texture_load(const char *path, render_texture_params_t params) {
	render_texture_t t = { 0 };
	int32_t width, height, channels;
	stbi_set_flip_vertically_on_load(true);
	uint8_t *data = stbi_load(path, &width, &height, &channels, 0);
	if (!data) {
		LOG_ERROR("Failed to load texture. Path: %s", path);
	} else {
		t = render_texture_create(data, width, height, channels, params);
		stbi_image_free(data);
	}
	return t;
}

CATS_API void
render_texture_delete(render_texture_t *texture) {
	glDeleteTextures(1, &texture->handle);
	texture->handle = 0;
}

CATS_API void
render_texture_bind(render_texture_t texture) {
	assert(texture.handle);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture.handle);
}

// Fonts
CATS_API render_font_t
render_font_create(uint8_t *data, vec2i_t bitmap_scale, float font_size, render_texture_params_t params) {
	render_font_t font = { 0 };
	font.bitmap_scale = bitmap_scale;
	font.font_size = font_size;

	stbtt_fontinfo font_into;
	if (!stbtt_InitFont(&font_into, data, 0)) {
		LOG_ERROR("Failed to create font info.");
		return font;
	}

	// create bitmap atlas
	stbtt_pack_context pc;
	uint8_t *bitmap = calloc((size_t)bitmap_scale.x * bitmap_scale.y, sizeof(uint8_t));
	stbtt_ScaleForPixelHeight(&font_into, font_size);
	stbtt_PackBegin(&pc, bitmap, bitmap_scale.x, bitmap_scale.y, 0, 1, NULL);
	stbtt_PackFontRange(&pc, data, 0, font_size, 32, 96, (stbtt_packedchar *)font.chars);
	stbtt_PackEnd(&pc);

	// create texture
	font.texture = render_texture_create(bitmap, bitmap_scale.x, bitmap_scale.y, 1, params);
	font.valid = true;
	return font;
}

CATS_API render_font_t
render_font_load(const char *path, vec2i_t bitmap_scale, float font_size, render_texture_params_t params) {
	render_font_t font = { 0 };
	char *data = file_read(path);
	if (!data)
		return font;
	font = render_font_create(data, bitmap_scale, font_size, params);
	if (!font.valid)
		LOG_ERROR("Failed to create font. [path: %s]", path);
	free(data);
	return font;
}

CATS_API void
render_font_delete(render_font_t *font) {
	render_texture_delete(&font->texture);
	memset(font, 0, sizeof(render_font_t));
}

// Buffers
static inline GLenum
_render_buffer_target_get(render_buffer_type_t type) {
	switch (type) {
	case RENDER_BUFFER_VERTEX:  return GL_ARRAY_BUFFER;
	case RENDER_BUFFER_INDEX:   return GL_ELEMENT_ARRAY_BUFFER;
	case RENDER_BUFFER_UNIFORM: return GL_UNIFORM_BUFFER;
	case RENDER_BUFFER_STORAGE: return GL_SHADER_STORAGE_BUFFER;
	case RENDER_BUFFER_STAGING: return GL_PIXEL_UNPACK_BUFFER;
	default: return GL_ARRAY_BUFFER;
	}
}

static inline GLenum
_render_buffer_usage_get(render_buffer_type_t type) {
	switch (type) {
	case RENDER_BUFFER_VERTEX:
	case RENDER_BUFFER_INDEX:
		return GL_STATIC_DRAW;
	case RENDER_BUFFER_UNIFORM:
	case RENDER_BUFFER_STORAGE:
		return GL_DYNAMIC_DRAW;
	case RENDER_BUFFER_STAGING:
		return GL_STREAM_DRAW;
	default:
		return GL_STATIC_DRAW;
	}
}

// @refactor: non global
CATS_API render_buffer_t
render_buffer_create(render_buffer_type_t type, uint32_t size, void *data) {
	render_buffer_t buffer = { 0, type, size, NULL };
	GLenum target = _render_buffer_target_get(type);
	glGenBuffers(1, &buffer.handle);
	if (!buffer.handle) {
		LOG_ERROR("Failed to create render_buffer handle. Error: %s", glGetString(glGetError()));
		return buffer;
	}
	glBindBuffer(target, buffer.handle);
	glBufferData(target, size, data, _render_buffer_usage_get(type));
	glBindBuffer(target, 0);
	return buffer;
}

CATS_API void
render_buffer_delete(render_buffer_t *buffer) {
	if (!buffer || buffer->handle == 0) return;
	// Unmap if currently mapped
	if (buffer->mapped_ptr) {
		GLenum target = _render_buffer_target_get(buffer->type);
		glBindBuffer(target, buffer->handle);
		glUnmapBuffer(target);
		buffer->mapped_ptr = NULL;
		glBindBuffer(target, 0);
	}
	glDeleteBuffers(1, &buffer->handle);
	buffer->handle = 0;
	buffer->size = 0;
}

CATS_API void
render_buffer_update(render_buffer_t *buffer, uint32_t offset, uint32_t size, void *data) {
	if (!buffer || buffer->handle == 0 || !data) return;
	if (offset + size > buffer->size) return; // Safety check
	GLenum target = _render_buffer_target_get(buffer->type);
	glBindBuffer(target, buffer->handle);
	glBufferSubData(target, offset, size, data);
	glBindBuffer(target, 0);
}

CATS_API void
render_buffer_map(render_buffer_t *buffer) {
	if (!buffer || buffer->handle == 0) return;
	if (buffer->mapped_ptr) return;

	GLenum target = _render_buffer_target_get(buffer->type);
	glBindBuffer(target, buffer->handle);

	// @refactor: Use GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT for full updates, use GL_MAP_READ_BIT for reading back data
	GLbitfield access = GL_MAP_WRITE_BIT;
	if (buffer->type == RENDER_BUFFER_STAGING)
		access |= GL_MAP_READ_BIT;

	buffer->mapped_ptr = glMapBufferRange(target, 0, buffer->size, access);
	glBindBuffer(target, 0);
}

CATS_API void
render_buffer_unmap(render_buffer_t *buffer) {
	if (!buffer || buffer->handle == 0 || !buffer->mapped_ptr) return;
	GLenum target = _render_buffer_target_get(buffer->type);
	glBindBuffer(target, buffer->handle);
	glUnmapBuffer(target);
	glBindBuffer(target, 0);
	buffer->mapped_ptr = NULL;
}

// Framebuffers
CATS_API render_framebuffer_t
render_framebuffer_create(int32_t width, int32_t height, render_framebuffer_type_t type, render_texture_params_t params) {
	render_framebuffer_t framebuffer = { false, 0, width, height, type, (render_texture_t) { 0 } };
	glGenFramebuffers(1, &framebuffer.handle);
	if (!framebuffer.handle) {
		LOG_ERROR("Failed to create framebuffer handle. Error: %s", glGetString(glGetError()));
		return framebuffer;
	}
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.handle);

	render_texture_t texture = { 0 };
	texture.width = width;
	texture.height = height;

	glGenTextures(1, &texture.handle);
	if (!texture.handle) {
		LOG_ERROR("Failed to create texture handle for framebuffer. Error: %s", glGetString(glGetError()));
		return framebuffer;
	}
	glBindTexture(GL_TEXTURE_2D, texture.handle);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, _RENDER_FILTER(params.min_filter));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, _RENDER_FILTER(params.mag_filter));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, _RENDER_WRAP(params.wrap_s));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, _RENDER_WRAP(params.wrap_t));
	if (params.generate_mipmaps)
		glGenerateMipmap(GL_TEXTURE_2D);

	GLuint internal_format = GL_RGBA;
	GLuint format = GL_RGBA;
	GLuint attachment_type = GL_COLOR_ATTACHMENT0;
	if (type == RENDER_FRAMEBUFFER_DEPTH) {
		internal_format = GL_DEPTH_COMPONENT;
		format = GL_DEPTH_COMPONENT;
		attachment_type = GL_DEPTH_ATTACHMENT;
	} else if (type == RENDER_FRAMEBUFFER_STENCIL) {
		internal_format = GL_STENCIL_INDEX;
		format = GL_STENCIL_INDEX;
		attachment_type = GL_STENCIL_ATTACHMENT;
	}

	glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0, format, GL_UNSIGNED_BYTE, NULL);
	glFramebufferTexture2D(GL_FRAMEBUFFER, attachment_type, GL_TEXTURE_2D, texture.handle, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		render_framebuffer_delete(&framebuffer);
		LOG_ERROR("Failed to create framebuffer. Error: %s", glGetString(glGetError()));
		return framebuffer;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	framebuffer.texture = texture;
	framebuffer.valid = true;
	return framebuffer;
}

CATS_API bool
render_framebuffer_delete(render_framebuffer_t *framebuffer) {
	if (framebuffer && framebuffer->handle) {
		glDeleteFramebuffers(1, &framebuffer->handle);
		if (framebuffer->texture.handle)
			glDeleteTextures(1, &framebuffer->texture.handle);
		else
			LOG_WARN("Framebuffer texture is uninitialized.");
		memset(framebuffer, 0, sizeof(render_framebuffer_t));
		return true;
	} else
		LOG_WARN("Failed, framebuffer is NULL or uninitialized.");
	return false;
}

CATS_API bool
render_framebuffer_bind(render_framebuffer_t *framebuffer) {
	if (!framebuffer || !framebuffer->valid) {
		LOG_ERROR("Failed to bind framebuffer, the framebuffer provided is NULL or uninitialized.");
		return false;
	}
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer->handle);
	glViewport(0, 0, framebuffer->width, framebuffer->height);
	return true;
}

CATS_API void
render_framebuffer_unbind(int32_t window_width, int32_t window_height) {
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, window_width, window_height);
}

// Vertex layouts
CATS_API render_vertex_layout_t
render_vertex_layout_create(render_buffer_t vertex_buffer, render_vertex_attribute_t *attributes, uint32_t count) {
	render_vertex_layout_t layout = { 0 };
	if (!attributes)
		return layout;
	layout.attributes = malloc(sizeof(render_vertex_attribute_t) * count);
	if (!layout.attributes) {
		LOG_ERROR("Failed to allocate memory for vertex_layout attributes. Size: %llu", sizeof(render_vertex_attribute_t) * count);
		return layout;
	}
	memcpy(layout.attributes, attributes, sizeof(render_vertex_attribute_t) * count);
	layout.count = count;
	glGenVertexArrays(1, &layout.handle);
	if (!layout.handle) {
		LOG_ERROR("Failed to create render_vertex_layout handle. Error: %s", glGetString(glGetError()));
		return layout;
	}
	glBindVertexArray(layout.handle);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer.handle);
	for (uint32_t i = 0; i < count; i++) {
		uint32_t gl_type, gl_count;
		switch (attributes[i].type) {
		default:
		case RENDER_VERTEX_FLOAT:  gl_type = GL_FLOAT; gl_count = 1; break;
		case RENDER_VERTEX_FLOAT2: gl_type = GL_FLOAT; gl_count = 2; break;
		case RENDER_VERTEX_FLOAT3: gl_type = GL_FLOAT; gl_count = 3; break;
		case RENDER_VERTEX_FLOAT4: gl_type = GL_FLOAT; gl_count = 4; break;
		case RENDER_VERTEX_INT:	gl_type = GL_INT; gl_count = 1; break;
		case RENDER_VERTEX_INT2:   gl_type = GL_INT; gl_count = 2; break;
		case RENDER_VERTEX_INT3:   gl_type = GL_INT; gl_count = 3; break;
		case RENDER_VERTEX_INT4:   gl_type = GL_INT; gl_count = 4; break;
		case RENDER_VERTEX_UINT:   gl_type = GL_UNSIGNED_INT; gl_count = 1; break;
		case RENDER_VERTEX_UINT2:  gl_type = GL_UNSIGNED_INT; gl_count = 2; break;
		case RENDER_VERTEX_UINT3:  gl_type = GL_UNSIGNED_INT; gl_count = 3; break;
		case RENDER_VERTEX_UINT4:  gl_type = GL_UNSIGNED_INT; gl_count = 4; break;
		}
		glEnableVertexAttribArray(i);
		glVertexAttribPointer(i, gl_count, gl_type, GL_FALSE, attributes[i].size, (void *)attributes[i].offset);
	}
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	return layout;
}

CATS_API void
render_vertex_layout_delete(render_vertex_layout_t *layout) {
	if (layout->handle)
		glDeleteVertexArrays(1, &layout->handle);
	if (layout->attributes)
		free(layout->attributes);
	memset(layout, 0, sizeof(render_vertex_layout_t));
}

CATS_API void
render_vertex_layout_bind(render_vertex_layout_t layout) {
	if (layout.handle)
		glBindVertexArray(layout.handle);
}

CATS_API void
render_vertex_layout_unbind() {
	glBindVertexArray(0);
}

// Meshes
// @todo: make this procedure safe :(
CATS_API render_mesh_t
render_mesh_create(uint32_t vertex_count, uint32_t index_count) {
	render_mesh_t m = { 0 };
	m.vertex_count = vertex_count;
	m.index_count = index_count;
	m.vertices = malloc(vertex_count * sizeof(render_vertex_t));
	if (!m.vertices)
		LOG_ERROR("Failed to allocate mesh vertex array. Size: %llu", vertex_count * sizeof(render_vertex_t));
	m.indices = malloc(index_count * sizeof(uint32_t));
	if (!m.indices)
		LOG_ERROR("Failed to allocate mesh index array. Size: %llu", index_count * sizeof(uint32_t));
	m.valid = true;
	return m;
}

static render_mesh_t
_process_node(const struct aiScene *scene) {
	render_mesh_t mesh = { 0 };
	struct aiMesh *ai_mesh = scene->mMeshes[0];
	if (!ai_mesh) {
		LOG_ERROR("Failed to find mesh.");
		return mesh;
	}

	uint32_t index_count = 0;
	for (uint32_t i = 0; i < ai_mesh->mNumFaces; ++i) {
		index_count += ai_mesh->mFaces[i].mNumIndices;
	}

	mesh = render_mesh_create(ai_mesh->mNumVertices, index_count);
	mesh.valid = false;

	// Vertices
	for (uint32_t i = 0; i < ai_mesh->mNumVertices; i++) {
		render_vertex_t vertex = { 0 };

		vertex.pos = (vec3f_t){
			ai_mesh->mVertices[i].x,
			ai_mesh->mVertices[i].y,
			ai_mesh->mVertices[i].z
		};

		vertex.normal = (vec3f_t){
			ai_mesh->mNormals[i].x,
			ai_mesh->mNormals[i].y,
			ai_mesh->mNormals[i].z
		};

		if (ai_mesh->mTextureCoords[0]) {
			vertex.uv = (vec2f_t){
				ai_mesh->mTextureCoords[0][i].x,
				ai_mesh->mTextureCoords[0][i].y
			};
		}

		render_mesh_push_vertex(&mesh, vertex);
	}

	// Indices
	for (uint32_t i = 0; i < ai_mesh->mNumFaces; ++i) {
		struct aiFace face = ai_mesh->mFaces[i];
		for (uint32_t j = 0; j < face.mNumIndices; ++j) {
			render_mesh_push_index(&mesh, (uint32_t) face.mIndices[j]);
		}
	}

	return mesh;
}

CATS_API render_mesh_t
render_mesh_load(const char *path) {
	render_mesh_t mesh = { 0 };
	const struct aiScene *scene = aiImportFile(path, aiProcess_Triangulate | aiProcess_FlipUVs |
		aiProcess_OptimizeMeshes | aiProcess_GenNormals |
		aiProcess_OptimizeGraph | aiProcess_JoinIdenticalVertices);
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
		LOG_ERROR("Failed to load mesh. Path: %s", path);
		return mesh;
	}
	mesh = _process_node(scene);
	if (!render_mesh_compile(&mesh))
		LOG_ERROR("Failed to compile loaded mesh. Path: %s", path);
	else
		mesh.valid = true;
	aiReleaseImport(scene);
	return mesh;
}

CATS_API void
render_mesh_delete(render_mesh_t *mesh) {
	if (!mesh) return;
	if (mesh->vertex_buffer.handle)
		render_buffer_delete(&mesh->vertex_buffer);
	if (mesh->index_buffer.handle)
		render_buffer_delete(&mesh->index_buffer);
	if (mesh->vertex_layout.handle)
		render_vertex_layout_delete(&mesh->vertex_layout);
	memset(mesh, 0, sizeof(render_mesh_t));
}

CATS_API void
render_mesh_push_vertex(render_mesh_t *mesh, render_vertex_t vertex) {
	if (mesh->curr_vertex < mesh->vertex_count) {
		mesh->vertices[mesh->curr_vertex] = vertex;
		++mesh->curr_vertex;
	} else
		LOG_WARN("Mesh does not have enough vertices allocated.");
}

CATS_API void
render_mesh_push_index(render_mesh_t *mesh, uint32_t index) {
	if (mesh->curr_index < mesh->index_count) {
		mesh->indices[mesh->curr_index] = index;
		++mesh->curr_index;
	} else
		LOG_WARN("Mesh does not have enough indices allocated.");
}

CATS_API void
render_mesh_push_vertices(render_mesh_t *mesh, render_vertex_t *vertices, uint32_t count) {
	if (mesh->curr_vertex + count - 1 < mesh->vertex_count) {
		memcpy(mesh->vertices + mesh->curr_vertex, vertices, sizeof(render_vertex_t) * count);
		mesh->curr_vertex += count;
	} else
		LOG_WARN("Mesh does not have enough vertices allocated.");
}

CATS_API void
render_mesh_push_indices(render_mesh_t *mesh, uint32_t *indices, uint32_t count) {
	if (mesh->curr_index + count - 1 < mesh->index_count) {
		memcpy(mesh->indices + mesh->curr_index, indices, sizeof(uint32_t) * count);
		mesh->curr_index += count;
	} else
		LOG_WARN("Mesh does not have enough indices allocated.");
}


CATS_API bool
render_mesh_compile(render_mesh_t *mesh) {
	if (!mesh->vertex_buffer.handle) {
		mesh->vertex_buffer = render_buffer_create(RENDER_BUFFER_VERTEX, mesh->vertex_count * sizeof(render_vertex_t), mesh->vertices);
		if (!mesh->vertex_buffer.handle) {
			LOG_ERROR("Failed to create vertex buffer.");
			return false;
		}
	} else
		render_buffer_update(&mesh->vertex_buffer, 0, mesh->curr_vertex * sizeof(render_vertex_t), mesh->vertices);

	if (!mesh->index_buffer.handle) {
		mesh->index_buffer = render_buffer_create(RENDER_BUFFER_INDEX, mesh->index_count * sizeof(uint32_t), mesh->indices);
		if (!mesh->index_buffer.handle) {
			LOG_ERROR("Failed to create index buffer.");
			return false;
		}
	} else
		render_buffer_update(&mesh->index_buffer, 0, mesh->curr_index * sizeof(uint32_t), mesh->indices);

	if (!mesh->vertex_layout.handle) {
		mesh->vertex_layout = render_vertex_layout_create(mesh->vertex_buffer, (render_vertex_attribute_t[]) {
			{ sizeof(render_vertex_t), RENDER_VERTEX_FLOAT3, offsetof(render_vertex_t, pos) },
			{ sizeof(render_vertex_t), RENDER_VERTEX_FLOAT3, offsetof(render_vertex_t, normal) },
			{ sizeof(render_vertex_t), RENDER_VERTEX_FLOAT2, offsetof(render_vertex_t, uv) }
		}, 3);
		if (!mesh->vertex_layout.handle) {
			LOG_ERROR("Failed to create vertex layout.");
			return false;
		}
	}

	return true;
}

// Shaders
CATS_API uint32_t
_render_shader_type_get(render_shader_type_t type) {
	switch (type) {
	default:
	case RENDER_SHADER_VERTEX:
		return GL_VERTEX_SHADER;
	case RENDER_SHADER_FRAGMENT:
		return GL_FRAGMENT_SHADER;
	case RENDER_SHADER_GEOMETRY:
		return GL_GEOMETRY_SHADER;
	case RENDER_SHADER_COMPUTE:
		return GL_COMPUTE_SHADER;
	case RENDER_SHADER_TESS_CONTROL:
		return GL_TESS_CONTROL_SHADER;
	case RENDER_SHADER_TESS_EVALUATION:
		return GL_TESS_EVALUATION_SHADER;
	}
}

CATS_API render_shader_t
render_shader_create(const char *source, render_shader_type_t type) {
	int success = 0;
	char log[512];
	render_shader_t shader = glCreateShader(_render_shader_type_get(type));
	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	glGetShaderInfoLog(shader, 512, NULL, log);
	if (!success)
		LOG_ERROR("Failed to compile shader. Type: %u, Error log:\n%s", type, log);
	return shader;
}

// @refactor: move code to file I/O API
CATS_API render_shader_t
render_shader_load(const char *path, render_shader_type_t type) {
	render_shader_t shader = 0;
	char *source = file_read(path);
	if (!source) {
		LOG_ERROR("Failed to read shader file. Path: %s", path);
		return shader;
	}
	shader = render_shader_create(source, type);
	if (!shader)
		LOG_ERROR("Failed to load shader. Type: %u, Path: %s", type, path);
	free(source);
	return shader;
}

CATS_API void
render_shader_delete(render_shader_t *shader) {
	if (shader && *shader) {
		glDeleteShader(*shader);
		*shader = 0;
	}
}

CATS_API render_program_t
render_program_create(render_shader_t *shaders, uint32_t count) {
	int success = 0;
	char log[512];
	render_program_t program = glCreateProgram();
	if (!program) {
		LOG_ERROR("Failed to create render_program handle. Error: %s", glGetString(glGetError()));
		return program;
	}
	for (uint32_t i = 0; i < count; ++i)
		glAttachShader(program, shaders[i]);
	glLinkProgram(program);
	for (uint32_t i = 0; i < count; ++i)
		glDetachShader(program, shaders[i]);
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	glGetProgramInfoLog(program, 512, NULL, log);
	if (!success)
		LOG_ERROR("Failed to link shader program. Error log:\n%s", log);
	return program;
}

CATS_API void
render_program_delete(render_program_t *program) {
	if (program && *program) {
		glDeleteProgram(*program);
		*program = 0;
	}
}

CATS_API void
render_program_bind(render_program_t program) {
	if (program)
		glUseProgram(program);
}

CATS_API void
render_program_unbind() {
	glUseProgram(0);
}

CATS_API void
render_uniform_int(render_program_t program, const char *name, int32_t value) {
	int32_t loc = glGetUniformLocation(program, name);
	if (loc >= 0) glUniform1i(loc, value);
}

CATS_API void
render_uniform_float(render_program_t program, const char *name, float value) {
	int32_t loc = glGetUniformLocation(program, name);
	if (loc >= 0) glUniform1f(loc, value);
}

CATS_API void
render_uniform_vec2(render_program_t program, const char *name, vec2f_t value) {
	int32_t loc = glGetUniformLocation(program, name);
	if (loc >= 0) glUniform2fv(loc, 1, (float *)&value);
}

CATS_API void
render_uniform_vec3(render_program_t program, const char *name, vec3f_t value) {
	int32_t loc = glGetUniformLocation(program, name);
	if (loc >= 0) glUniform3fv(loc, 1, (float *)&value);
}

CATS_API void
render_uniform_vec4(render_program_t program, const char *name, vec4f_t value) {
	int32_t loc = glGetUniformLocation(program, name);
	if (loc >= 0) glUniform4fv(loc, 1, (float *)&value);
}

CATS_API void
render_uniform_mat4(render_program_t program, const char *name, mat4_t value) {
	int32_t loc = glGetUniformLocation(program, name);
	if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, &value.elements[0][0]);
}

// Drawing
CATS_API void
render_line_width(float line_width) {
	glLineWidth(line_width);
}

CATS_API void
render_clear(vec3f_t color) {
	glClearColor(color.x, color.y, color.z, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

#define X(n) case RENDER_MODE_##n: return (GLenum)GL_##n
static inline GLenum
_render_mode_to_gl(render_mode_t mode) {
	switch (mode) {
	default:
	case RENDER_MODE_NONE:
		return GL_TRIANGLES;
		X(POINTS);
		X(LINES);
		X(LINE_STRIP);
		X(LINE_LOOP);
		X(TRIANGLES);
		X(TRIANGLE_STRIP);
		X(TRIANGLE_FAN);
	}
}
#undef X

CATS_API void
render_draw(render_buffer_t vertex_buffer, render_buffer_t index_buffer, uint32_t index_count, render_vertex_layout_t layout, render_mode_t mode, uint32_t instance_count) {
	if (vertex_buffer.handle == 0 || vertex_buffer.type != RENDER_BUFFER_VERTEX) return;
	if (index_buffer.handle == 0 || index_buffer.type != RENDER_BUFFER_INDEX) return;
	if (index_count == 0) return;
	render_vertex_layout_bind(layout);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer.handle);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer.handle);
	if (instance_count)
		glDrawElementsInstanced(_render_mode_to_gl(mode), index_count, GL_UNSIGNED_INT, 0, instance_count);
	else
		glDrawElements(_render_mode_to_gl(mode), index_count, GL_UNSIGNED_INT, 0);
	render_vertex_layout_unbind();
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

CATS_API void
render_draw_vertices(render_buffer_t vertex_buffer, uint32_t vertex_count, render_vertex_layout_t layout, render_mode_t mode, uint32_t instance_count) {
	if (vertex_buffer.handle == 0 || vertex_buffer.type != RENDER_BUFFER_VERTEX) return;
	render_vertex_layout_bind(layout);
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer.handle);
	if (instance_count)
		glDrawArraysInstanced(_render_mode_to_gl(mode), 0, vertex_count, instance_count);
	else
		glDrawArrays(_render_mode_to_gl(mode), 0, vertex_count);
	render_vertex_layout_unbind();
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

//
// Draw API
//

static mat4_t _mat_projection, _mat_view, _mat_xform;
static render_buffer_t _vertex_buffer;
static render_buffer_t _index_buffer;
static render_vertex_layout_t _vertex_layout;
static render_program_t _program_primitive, _program_text, _program_mesh;

static bool
_render_draw_shaders_load() {
	// primitive
	render_shader_t _shader_primitive_vert = render_shader_create(
		"#version 330 core\n"
		"layout(location = 0) in vec3 _pos;\n"
		"uniform mat4 projection;\n"
		"uniform mat4 view;\n"
		"void main() {\n"
		"\tgl_Position = projection * view * vec4(_pos, 1.0);\n"
		"}",
		RENDER_SHADER_VERTEX
	);
	if (!_shader_primitive_vert) {
		LOG_ERROR("Failed to create primitive vertex shader.");
		return false;
	}

	render_shader_t _shader_primitive_frag = render_shader_create(
		"#version 330 core\n"
		"uniform vec4 color;\n"
		"void main() {\n"
		"\tgl_FragColor = color * vec4(1.0);\n"
		"}",
		RENDER_SHADER_FRAGMENT
	);
	if (!_shader_primitive_frag) {
		LOG_ERROR("Failed to create primitive fragment shader.");
		return false;
	}

	_program_primitive = render_program_create((render_shader_t[]) { _shader_primitive_vert, _shader_primitive_frag }, 2);
	if (!_program_primitive) {
		LOG_ERROR("Failed to create primitive program.");
		return false;
	}

	LOG_INFO("Created primitive shader program.");

	render_shader_delete(&_shader_primitive_vert);
	render_shader_delete(&_shader_primitive_frag);

	// text
	render_shader_t _shader_text_vert = render_shader_create(
		"#version 330 core\n"
		"layout(location = 0) in vec3 _pos;\n"
		"layout(location = 2) in vec2 _uv;\n"
		"uniform mat4 projection;\n"
		"out vec2 uv;\n"
		"void main() {\n"
		"\tuv = _uv;\n"
		"\tgl_Position = projection * vec4(_pos, 1.0);\n"
		"}",
		RENDER_SHADER_VERTEX
	);
	if (!_shader_text_vert) {
		LOG_ERROR("Failed to create text vertex shader.");
		return false;
	}

	render_shader_t _shader_text_frag = render_shader_create(
		"#version 330 core\n"
		"uniform sampler2D tex;\n"
		"uniform vec4 color;\n"
		"in vec2 uv;\n"
		"void main() {\n"
		"\tgl_FragColor = color * texture(tex, uv).r;\n"
		"}",
		RENDER_SHADER_FRAGMENT
	);
	if (!_shader_text_frag) {
		LOG_ERROR("Failed to create text fragment shader.");
		return false;
	}

	_program_text = render_program_create((render_shader_t[]) { _shader_text_vert, _shader_text_frag }, 2);
	if (!_program_text) {
		LOG_ERROR("Failed to create text program.");
		return false;
	}

	LOG_INFO("Created text shader program.");

	render_shader_delete(&_shader_text_vert);
	render_shader_delete(&_shader_text_frag);

	// mesh
	render_shader_t _shader_mesh_vert = render_shader_create(
		"#version 330 core\n"
		"layout(location = 0) in vec3 _pos;\n"
		"layout(location = 1) in vec3 _normal;\n"
		"layout(location = 2) in vec2 _uv;\n"
		"uniform mat4 projection;\n"
		"uniform mat4 view;\n"
		"uniform mat4 xform;\n"
		"out vec3 normal;\n"
		"out vec3 frag_pos;\n"
		"void main() {\n"
		"\tnormal = normalize(_normal);\n"
		"\tfrag_pos = vec3(xform * vec4(_pos, 1.0));\t"
		"\tgl_Position = projection * xform * view * vec4(_pos, 1.0);\n"
		"}",
		RENDER_SHADER_VERTEX
	);
	if (!_shader_mesh_vert) {
		LOG_ERROR("Failed to create mesh vertex shader.");
		return false;
	}

	render_shader_t _shader_mesh_frag = render_shader_create(
		"#version 330 core\n"
		"uniform vec4 color;\n"
		"in vec3 normal;\n"
		"in vec3 frag_pos;\n"
		"void main() {\n"
		"\tvec3 light_dir = normalize(frag_pos);\n"
		"\tfloat ambient_strength = 0.1;\n"
		"\tfloat diff = max(dot(normal, light_dir), 0.0);\n"
		"\tvec4 diffuse = vec4(0.8) * (diff + ambient_strength);\n"
		"\tgl_FragColor = color * diffuse;\n"
		"}",
		RENDER_SHADER_FRAGMENT
	);
	if (!_shader_mesh_frag) {
		LOG_ERROR("Failed to create mesh fragment shader.");
		return false;
	}

	_program_mesh = render_program_create((render_shader_t[]) { _shader_mesh_vert, _shader_mesh_frag }, 2);
	if (!_program_mesh) {
		LOG_ERROR("Failed to create mesh program.");
		return false;
	}

	LOG_INFO("Created text shader program.");

	render_shader_delete(&_shader_mesh_vert);
	render_shader_delete(&_shader_mesh_frag);
	return true;
}

CATS_API bool
render_draw_init() {
	if (!_render_draw_shaders_load()) {
		LOG_ERROR("Failed to load shaders.");
		return false;
	}
	LOG_INFO("Successfully loaded shaders.");

	// Buffers
	_vertex_buffer = render_buffer_create(RENDER_BUFFER_VERTEX, sizeof(render_vertex_t) * 4, (render_vertex_t[]) {
		{ { -0.5f, 0.5f, 0.0f }, { 0 }, { 0.0f, 1.0f } },
		{ { -0.5f, -0.5f, 0.0f }, { 0 }, { 0.0f, 0.0f } },
		{ {  0.5f, -0.5f, 0.0f }, { 0 }, { 1.0f, 0.0f } },
		{ {  0.5f,  0.5f, 0.0f }, { 0 }, { 1.0f, 1.0f } }
	});
	if (!_vertex_buffer.handle) {
		LOG_ERROR("Failed to create vertex buffer.");
		return false;
	}

	_vertex_layout = render_vertex_layout_create(_vertex_buffer, (render_vertex_attribute_t[]) {
		{ sizeof(render_vertex_t), RENDER_VERTEX_FLOAT3, offsetof(render_vertex_t, pos) },
		{ sizeof(render_vertex_t), RENDER_VERTEX_FLOAT3, offsetof(render_vertex_t, normal) },
		{ sizeof(render_vertex_t), RENDER_VERTEX_FLOAT2, offsetof(render_vertex_t, uv) }
	}, 3);
	if (!_vertex_layout.handle) {
		LOG_ERROR("Failed to create vertex layout.");
		return false;
	}

	_index_buffer = render_buffer_create(RENDER_BUFFER_INDEX, sizeof(uint32_t) * 6, (uint32_t[]) { 0, 1, 3, 1, 2, 3 });
	if (!_index_buffer.handle) {
		LOG_ERROR("Failed to create index buffer.");
		return false;
	}

	// Matrices
	_mat_projection = _mat_view = _mat_xform = mat4_identity();

	LOG_INFO("Created render buffers.");
	return true;
}

CATS_API void
render_draw_shutdown() {
	render_program_delete(&_program_primitive);
	render_buffer_delete(&_vertex_buffer);
	render_buffer_delete(&_index_buffer);
	render_vertex_layout_delete(&_vertex_layout);
}

CATS_API void
render_draw_projection_matrix_set(mat4_t projection) {
	_mat_projection = projection;
	render_program_bind(_program_primitive);
	render_uniform_mat4(_program_primitive, "projection", _mat_projection);
	render_program_bind(_program_text);
	render_uniform_mat4(_program_text, "projection", _mat_projection);
	render_program_bind(_program_mesh);
	render_uniform_mat4(_program_mesh, "projection", _mat_projection);
}

CATS_API void
render_draw_view_matrix_set(mat4_t view) {
	_mat_view = view;
	render_program_bind(_program_primitive);
	render_uniform_mat4(_program_primitive, "view", _mat_view);
	render_program_bind(_program_mesh);
	render_uniform_mat4(_program_mesh, "view", _mat_view);
}

CATS_API void
render_draw_xform_matrix_set(mat4_t xform) {
	_mat_xform = xform;
	render_program_bind(_program_primitive);
	render_uniform_mat4(_program_primitive, "xform", _mat_xform);
	render_program_bind(_program_mesh);
	render_uniform_mat4(_program_mesh, "xform", _mat_xform);
}

CATS_API void
render_draw_text(render_font_t *font, const char *string, vec2f_t pos, float scale, vec4f_t color, render_draw_anchor_t hor_anchor, render_draw_anchor_t ver_anchor) {
	if (!font || !string || !*string) return;
	render_program_bind(_program_text);
	render_texture_bind(font->texture);
	render_uniform_vec4(_program_text, "color", color);

	render_config_t old_config = render_config_pull();
	render_config_push((render_config_t) {
		.blending = true,
			.depth_testing = false,
			.face_culling = false,
			.wireframe = old_config.wireframe
	});

	// Calculate total width (including advances between characters)
	float total_width = 0.0f;
	for (char *c = (char *) string; *c; ++c) {
		render_font_glyph_t *glyph = font->chars + *c - 32;
		total_width += glyph->xadvance * scale;
	}

	switch (hor_anchor) {
	case RENDER_DRAW_ANCHOR_LEFT:
	default:
		break;
	case RENDER_DRAW_ANCHOR_CENTER:
		pos.x -= total_width * 0.5f;
		break;
	case RENDER_DRAW_ANCHOR_RIGHT:
		pos.x -= total_width;
		break;
	}

	// Calculate vertical extent (top/bottom relative to baseline) if needed
	if (ver_anchor != RENDER_DRAW_ANCHOR_BASELINE) {
		float min_y = 0.0f, max_y = 0.0f;
		int first = 1;

		for (char *c = (char *) string; *c; ++c) {
			render_font_glyph_t *glyph = font->chars + *c - 32;
			if (*c == ' ') continue;

			float gh = (glyph->y1 - glyph->y0) * scale;
			if (gh <= 0.0f) continue;

			float bottom = -(glyph->yoff + glyph->y1 - glyph->y0 - font->font_size) * scale;
			float top = bottom + gh;

			if (first) {
				min_y = bottom;
				max_y = top;
				first = 0;
			} else {
				if (top > max_y) max_y = top;
				if (bottom < min_y) min_y = bottom;
			}
		}

		switch (ver_anchor) {
		case RENDER_DRAW_ANCHOR_TOP:
			pos.y -= max_y;
			break;

		case RENDER_DRAW_ANCHOR_MIDDLE:
			pos.y -= (max_y + min_y) * 0.5f;
			break;

		case RENDER_DRAW_ANCHOR_BOTTOM:
			pos.y -= min_y;
			break;

		default:
			break;
		}
	}

	// Render each character
	for (char *c = (char *) string; *c; ++c) {
		render_font_glyph_t *glyph = font->chars + *c - 32;
		if (*c == ' ') {  // Handle space characters efficiently
			pos.x += glyph->xadvance * scale;
			continue;
		}

		// Calculate position (note: ypos calculation maintains bottom alignment)
		float xpos = pos.x + glyph->xoff * scale;
		float ypos = pos.y - (glyph->yoff + glyph->y1 - glyph->y0 - font->font_size) * scale;

		// Calculate dimensions
		float w = (glyph->x1 - glyph->x0) * scale;
		float h = (glyph->y1 - glyph->y0) * scale;

		// Skip rendering for zero-sized characters
		if (w <= 0.0f || h <= 0.0f) {
			pos.x += glyph->xadvance * scale;
			continue;
		}

		// Calculate UV coordinates
		float u0 = glyph->x0 / (float) font->bitmap_scale.x;
		float v0 = glyph->y0 / (float) font->bitmap_scale.y;
		float u1 = glyph->x1 / (float) font->bitmap_scale.x;
		float v1 = glyph->y1 / (float) font->bitmap_scale.y;

		render_buffer_update(&_vertex_buffer, 0, sizeof(render_vertex_t) * 4, (render_vertex_t[]) {
			(render_vertex_t) { { xpos, ypos + h, 0.0f }, { 0 }, { u0, v0 } },
			(render_vertex_t) { { xpos, ypos, 0.0f }, { 0 }, { u0, v1 } },
			(render_vertex_t) { { xpos + w, ypos, 0.0f }, { 0 }, { u1, v1 } },
			(render_vertex_t) { { xpos + w, ypos + h, 0.0f }, { 0 }, { u1, v0 } }
		});
		render_draw(_vertex_buffer, _index_buffer, 6, _vertex_layout, RENDER_MODE_TRIANGLES, 0);

		// Advance to next character position
		pos.x += glyph->xadvance * scale;
	}
	render_config_push(old_config);
}

CATS_API void
render_draw_line(range3_t line, vec4f_t color, float width) {
	render_line_width(width);
	render_program_bind(_program_primitive);
	render_uniform_vec4(_program_primitive, "color", color);
	render_buffer_update(&_vertex_buffer, 0, 2 * sizeof(render_vertex_t), (render_vertex_t[]) {
		{ { line.min.x, line.min.y, line.min.z }, { 0 }, { 0 } },
		{ { line.max.x, line.max.y, line.max.z }, { 0 }, { 0 } }
	});
	render_draw_vertices(_vertex_buffer, 2, _vertex_layout, RENDER_MODE_LINES, 0);
}

CATS_API void
render_draw_rect(range2_t rect, vec4f_t color, bool textured) {
	if (textured)
		LOG_WARN("Textured planes are not implemented.");
	render_program_bind(_program_primitive);
	render_uniform_vec4(_program_primitive, "color", color);
	render_buffer_update(&_vertex_buffer, 0, 4 * sizeof(render_vertex_t), (render_vertex_t[]) {
		{ { rect.min.x, rect.max.y, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0 } },
		{ { rect.min.x, rect.min.y, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0 } },
		{ { rect.max.x, rect.min.y, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0 } },
		{ { rect.max.x, rect.max.y, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0 } }
	});
	render_draw(_vertex_buffer, _index_buffer, 6, _vertex_layout, RENDER_MODE_TRIANGLES, 0);
}

static inline void
_render_draw_plane_internal(range3_t plane) {
	render_buffer_update(&_vertex_buffer, 0, 4 * sizeof(render_vertex_t), (render_vertex_t[]) {
		{ { plane.min.x, plane.min.y, plane.max.z }, { 0.0f, 1.0f, 0.0f }, { 0 } },
		{ { plane.min.x, plane.min.y, plane.min.z }, { 0.0f, 1.0f, 0.0f }, { 0 } },
		{ { plane.max.x, plane.min.y, plane.min.z }, { 0.0f, 1.0f, 0.0f }, { 0 } },
		{ { plane.max.x, plane.min.y, plane.max.z }, { 0.0f, 1.0f, 0.0f }, { 0 } }
	});
	render_draw(_vertex_buffer, _index_buffer, 6, _vertex_layout, RENDER_MODE_TRIANGLES, 0);
}

CATS_API void
render_draw_plane(range3_t plane, vec4f_t color, bool textured) {
	if (textured)
		LOG_WARN("Textured planes are not implemented.");
	render_program_bind(_program_primitive);
	render_uniform_vec4(_program_primitive, "color", color);
	_render_draw_plane_internal(plane);
}

CATS_API void
render_draw_mesh(render_mesh_t *mesh, vec4f_t color, bool textured) {
	if (!mesh || !mesh->valid) return;
	if (textured)
		LOG_WARN("Textured meshes are not implemented.");
	render_program_bind(_program_mesh);
	render_uniform_vec4(_program_mesh, "color", color);
	render_draw(mesh->vertex_buffer, mesh->index_buffer, mesh->index_count, mesh->vertex_layout, RENDER_MODE_TRIANGLES, 0);
}