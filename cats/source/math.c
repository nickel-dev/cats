#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include "cats/util.h"
#include "cats/math.h"

CATS_API vec2f_t vec2f_scalar(float scalar) { return (vec2f_t) { scalar, scalar }; }
CATS_API vec3f_t vec3f_scalar(float scalar) { return (vec3f_t) { scalar, scalar, scalar }; }
CATS_API vec4f_t vec4f_scalar(float scalar) { return (vec4f_t) { scalar, scalar, scalar, scalar }; }

CATS_API vec2f_t add2f(vec2f_t a, vec2f_t b) { return (vec2f_t) { a.x + b.x, a.y + b.y }; }
CATS_API vec2f_t sub2f(vec2f_t a, vec2f_t b) { return (vec2f_t) { a.x - b.x, a.y - b.y }; }
CATS_API vec2f_t mul2f(vec2f_t a, vec2f_t b) { return (vec2f_t) { a.x *b.x, a.y *b.y }; }
CATS_API vec2f_t div2f(vec2f_t a, vec2f_t b) { return (vec2f_t) { a.x / b.x, a.y / b.y }; }

CATS_API vec3f_t add3f(vec3f_t a, vec3f_t b) { return (vec3f_t) { a.x + b.x, a.y + b.y, a.z + b.z }; }
CATS_API vec3f_t sub3f(vec3f_t a, vec3f_t b) { return (vec3f_t) { a.x - b.x, a.y - b.y, a.z - b.z }; }
CATS_API vec3f_t mul3f(vec3f_t a, vec3f_t b) { return (vec3f_t) { a.x *b.x, a.y *b.y, a.z *b.z }; }
CATS_API vec3f_t div3f(vec3f_t a, vec3f_t b) { return (vec3f_t) { a.x / b.x, a.y / b.y, a.z / b.z }; }

CATS_API vec4f_t add4f(vec4f_t a, vec4f_t b) { return (vec4f_t) { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }
CATS_API vec4f_t sub4f(vec4f_t a, vec4f_t b) { return (vec4f_t) { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w }; }
CATS_API vec4f_t mul4f(vec4f_t a, vec4f_t b) { return (vec4f_t) { a.x *b.x, a.y *b.y, a.z *b.z, a.w *b.w }; }
CATS_API vec4f_t div4f(vec4f_t a, vec4f_t b) { return (vec4f_t) { a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w }; }

CATS_API vec2i_t vec2i_scalar(int32_t scalar) { return (vec2i_t) { scalar, scalar }; }
CATS_API vec3i_t vec3i_scalar(int32_t scalar) { return (vec3i_t) { scalar, scalar, scalar }; }
CATS_API vec4i_t vec4i_scalar(int32_t scalar) { return (vec4i_t) { scalar, scalar, scalar, scalar }; }

CATS_API vec2i_t add2i(vec2i_t a, vec2i_t b) { return (vec2i_t) { a.x + b.x, a.y + b.y }; }
CATS_API vec2i_t sub2i(vec2i_t a, vec2i_t b) { return (vec2i_t) { a.x - b.x, a.y - b.y }; }
CATS_API vec2i_t mul2i(vec2i_t a, vec2i_t b) { return (vec2i_t) { a.x *b.x, a.y *b.y }; }
CATS_API vec2i_t div2i(vec2i_t a, vec2i_t b) { return (vec2i_t) { a.x / b.x, a.y / b.y }; }

CATS_API vec3i_t add3i(vec3i_t a, vec3i_t b) { return (vec3i_t) { a.x + b.x, a.y + b.y, a.z + b.z }; }
CATS_API vec3i_t sub3i(vec3i_t a, vec3i_t b) { return (vec3i_t) { a.x - b.x, a.y - b.y, a.z - b.z }; }
CATS_API vec3i_t mul3i(vec3i_t a, vec3i_t b) { return (vec3i_t) { a.x *b.x, a.y *b.y, a.z *b.z }; }
CATS_API vec3i_t div3i(vec3i_t a, vec3i_t b) { return (vec3i_t) { a.x / b.x, a.y / b.y, a.z / b.z }; }

CATS_API vec4i_t add4i(vec4i_t a, vec4i_t b) { return (vec4i_t) { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }
CATS_API vec4i_t sub4i(vec4i_t a, vec4i_t b) { return (vec4i_t) { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w }; }
CATS_API vec4i_t mul4i(vec4i_t a, vec4i_t b) { return (vec4i_t) { a.x *b.x, a.y *b.y, a.z *b.z, a.w *b.w }; }
CATS_API vec4i_t div4i(vec4i_t a, vec4i_t b) { return (vec4i_t) { a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w }; }

CATS_API float length2(vec2f_t vec) { return sqrtf(vec.x * vec.x + vec.y * vec.y); }
CATS_API float length3(vec3f_t vec) { return sqrtf(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z); }
CATS_API float length4(vec4f_t vec) { return sqrtf(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z + vec.w * vec.w); }

CATS_API float
distance2(vec2f_t a, vec2f_t b) {
	return sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
}

CATS_API float
distance3(vec3f_t a, vec3f_t b) {
	return sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z));
}

CATS_API float
distance4(vec4f_t a, vec4f_t b) {
	return sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z) + (b.w - a.w) * (b.w - a.w));
}

CATS_API vec2f_t
lerp2(vec2f_t a, vec2f_t b, float t) {
	vec2f_t result;
	result.x = a.x + t * (b.x - a.x);
	result.y = a.y + t * (b.y - a.y);
	return result;
}

CATS_API vec3f_t
lerp3(vec3f_t a, vec3f_t b, float t) {
	vec3f_t result;
	result.x = a.x + t * (b.x - a.x);
	result.y = a.y + t * (b.y - a.y);
	result.z = a.z + t * (b.z - a.z);
	return result;
}

CATS_API vec4f_t
lerp4(vec4f_t a, vec4f_t b, float t) {
	vec4f_t result;
	result.x = a.x + t * (b.x - a.x);
	result.y = a.y + t * (b.y - a.y);
	result.z = a.z + t * (b.z - a.z);
	result.w = a.w + t * (b.w - a.w);
	return result;
}

CATS_API vec2f_t
normalize2(vec2f_t vec) {
	float l = length2(vec);
	return (vec2f_t) { vec.x / l, vec.y / l };
}

CATS_API vec3f_t
normalize3(vec3f_t vec) {
	float l = length3(vec);
	return (vec3f_t) { vec.x / l, vec.y / l, vec.z / l };
}

CATS_API vec4f_t
normalize4(vec4f_t vec) {
	float l = length4(vec);
	return (vec4f_t) { vec.x / l, vec.y / l, vec.z / l, vec.w / l };
}

float cross2(vec2f_t a, vec2f_t b) {
	return a.x * b.y - a.y * b.x;
}

vec3f_t cross3(vec3f_t a, vec3f_t b) {
	vec3f_t result;
	result.x = a.y * b.z - a.z * b.y;
	result.y = a.z * b.x - a.x * b.z;
	result.z = a.x * b.y - a.y * b.x;
	return result;
}

// dot product
CATS_API float
dot2(vec2f_t a, vec2f_t b) {
	return a.x * b.x + a.y * b.y;
}

CATS_API float
dot3(vec3f_t a, vec3f_t b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

CATS_API float
dot4(vec4f_t a, vec4f_t b) {
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

CATS_API vec2f_t
mix2(vec2f_t a, vec2f_t b, float f) {
	f = fmaxf(0.0f, fminf(1.0f, f));
	return (vec2f_t) {
		a.x * (1.0f - f) + b.x * f,
		a.y * (1.0f - f) + b.y * f
	};
}

CATS_API vec3f_t
mix3(vec3f_t a, vec3f_t b, float f) {
	f = fmaxf(0.0f, fminf(1.0f, f));
	return (vec3f_t) {
		a.x * (1.0f - f) + b.x * f,
		a.y * (1.0f - f) + b.y * f,
		a.z * (1.0f - f) + b.z * f
	};
}

CATS_API vec4f_t
mix4(vec4f_t a, vec4f_t b, float f) {
	f = fmaxf(0.0f, fminf(1.0f, f));
	return (vec4f_t) {
		a.x * (1.0f - f) + b.x * f,
		a.y * (1.0f - f) + b.y * f,
		a.z * (1.0f - f) + b.z * f,
		a.w * (1.0f - f) + b.w * f
	};
}

// Matrix
CATS_API mat4_t
mat4_mul(mat4_t a, mat4_t b) {
	mat4_t m;
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			m.elements[i][j] =
				a.elements[i][0] * b.elements[0][j] +
				a.elements[i][1] * b.elements[1][j] +
				a.elements[i][2] * b.elements[2][j] +
				a.elements[i][3] * b.elements[3][j];
		}
	}
	return m;
}

CATS_API mat4_t
mat4_identity() {
	return (mat4_t) {
		.elements = {
			{ 1.0f, 0.0f, 0.0f, 0.0f },
			{ 0.0f, 1.0f, 0.0f, 0.0f },
			{ 0.0f, 0.0f, 1.0f, 0.0f },
			{ 0.0f, 0.0f, 0.0f, 1.0f }
		}
	};
}

CATS_API mat4_t
mat4_projection_ortho(float left, float right, float top, float bottom, float znear, float zfar) {
	mat4_t m = { 0 };
	m.elements[0][0] = 2.0f / (right - left);
	m.elements[1][1] = 2.0f / (top - bottom);
	m.elements[2][2] = -2.0f / (zfar - znear);  // Negative for OpenGL
	m.elements[3][3] = 1.0f;
	m.elements[3][0] = -(right + left) / (right - left);
	m.elements[3][1] = -(top + bottom) / (top - bottom);
	m.elements[3][2] = -(zfar + znear) / (zfar - znear);
	return m;
}

CATS_API mat4_t
mat4_projection_perspective(float fov, float aspect, float znear, float zfar) {
	mat4_t m = { 0 };
	float f = 1.0f / tanf(DEG_TO_RAD(fov) / 2);
	m.elements[0][0] = f / aspect;
	m.elements[1][1] = f;
	m.elements[2][2] = ((zfar + znear) / (znear - zfar));
	m.elements[2][3] = -1.0f;
	m.elements[3][2] = (2.0f * zfar * znear) / (znear - zfar);
	return m;
}

CATS_API mat4_t
mat4_lookat(vec3f_t eye, vec3f_t target, vec3f_t up) {
	mat4_t m = { 0 };
	vec3f_t f = normalize3((vec3f_t) { target.x - eye.x, target.y - eye.y, target.z - eye.z });
	vec3f_t s = normalize3(cross3(f, up));

	up = cross3(s, f);

	m.elements[0][0] = s.x;
	m.elements[1][0] = s.y;
	m.elements[2][0] = s.z;

	m.elements[0][1] = up.x;
	m.elements[1][1] = up.y;
	m.elements[2][1] = up.z;

	m.elements[0][2] = -f.x;
	m.elements[1][2] = -f.y;
	m.elements[2][2] = -f.z;

	m.elements[3][3] = 1.0f;

	return mat4_translate(m, (vec3f_t) { -eye.x, -eye.y, -eye.z });
}

CATS_API mat4_t
mat4_translate(mat4_t mat, vec3f_t translation) {
	mat.columns[3].x += translation.x;
	mat.columns[3].y += translation.y;
	mat.columns[3].z += translation.z;
	return mat;
}

CATS_API mat4_t
mat4_rotate(mat4_t mat, vec3f_t axis, float rad) {
	mat4_t m = mat4_identity();
	float c = cosf(rad);
	float s = sinf(rad);
	float t = 1.0f - c;
	m.elements[0][0] = c + axis.x * axis.x * t;
	m.elements[0][1] = axis.x * axis.y * t + axis.z * s;
	m.elements[0][2] = axis.x * axis.z * t - axis.y * s;
	m.elements[1][0] = axis.y * axis.x * t - axis.z * s;
	m.elements[1][1] = c + axis.y * axis.y * t;
	m.elements[1][2] = axis.y * axis.z * t + axis.x * s;
	m.elements[2][0] = axis.z * axis.x * t + axis.y * s;
	m.elements[2][1] = axis.z * axis.y * t - axis.x * s;
	m.elements[2][2] = c + axis.z * axis.z * t;
	m.elements[3][3] = 1.0f;
	return mat4_mul(mat, m);
}

// Collisions
CATS_API bool
collision_range2_range2(range2_t a, range2_t b) {
	return a.max.x > b.min.x && a.min.x < b.max.x &&a.max.y > b.min.y && a.min.y < b.max.y;
}

CATS_API bool
collision_range2_circle(range2_t a, circle_t b) {
	float closest_x = fmaxf(a.min.x, fminf(b.pos.x, a.max.x));
	float closest_y = fmaxf(a.min.y, fminf(b.pos.y, a.max.y));
	vec2f_t closest = { closest_x, closest_y };
	return distance2(closest, b.pos) < b.radius;
}

CATS_API bool
collision_circle_circle(circle_t a, circle_t b) {
	return distance2(a.pos, b.pos) < a.radius + b.radius;
}

CATS_API bool
collision_point_range2(vec2f_t a, range2_t b) {
	return a.x > b.min.x && a.x < b.max.x &&a.y > b.min.y && a.y < b.max.y;
}

CATS_API bool
collision_point_circle(vec2f_t a, circle_t b) {
	return distance2(a, b.pos) < b.radius;
}