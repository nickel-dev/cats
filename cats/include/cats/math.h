#ifndef INCLUDE_MATH_H
#define INCLUDE_MATH_H

#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include "util.h"

#define PI 3.14159665
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define WRAP(x, a, b)  ((x) = (((x) < (a)) ? (b) : (((x) > (b)) ? (a) : (x))))
#define CLAMP(x, a, b) ((x) = (((x) < (a)) ? (a) : (((x) > (b)) ? (b) : (x))))
#define DEG_TO_RAD(x) ((x) * 0.0174532925194444)
#define RAD_TO_DEG(x) ((x) * 57.29577951471995)

// Vectors
typedef struct vec2f vec2f_t;
typedef struct vec3f vec3f_t;
typedef struct vec4f vec4f_t;

struct vec2f { float x, y; };
struct vec3f { float x, y, z; };
struct vec4f { float x, y, z, w; };

CATS_API vec2f_t vec2f_scalar(float scalar);
CATS_API vec3f_t vec3f_scalar(float scalar);
CATS_API vec4f_t vec4f_scalar(float scalar);

CATS_API vec2f_t add2f(vec2f_t a, vec2f_t b);
CATS_API vec2f_t sub2f(vec2f_t a, vec2f_t b);
CATS_API vec2f_t mul2f(vec2f_t a, vec2f_t b);
CATS_API vec2f_t div2f(vec2f_t a, vec2f_t b);

CATS_API vec3f_t add3f(vec3f_t a, vec3f_t b);
CATS_API vec3f_t sub3f(vec3f_t a, vec3f_t b);
CATS_API vec3f_t mul3f(vec3f_t a, vec3f_t b);
CATS_API vec3f_t div3f(vec3f_t a, vec3f_t b);

CATS_API vec4f_t add4f(vec4f_t a, vec4f_t b);
CATS_API vec4f_t sub4f(vec4f_t a, vec4f_t b);
CATS_API vec4f_t mul4f(vec4f_t a, vec4f_t b);
CATS_API vec4f_t div4f(vec4f_t a, vec4f_t b);

typedef struct vec2i vec2i_t;
typedef struct vec3i vec3i_t;
typedef struct vec4i vec4i_t;

struct vec2i { int32_t x, y; };
struct vec4i { int32_t x, y, z, w; };
struct vec3i { int32_t x, y, z; };

CATS_API vec2i_t vec2i_scalar(int32_t scalar);
CATS_API vec3i_t vec3i_scalar(int32_t scalar);
CATS_API vec4i_t vec4i_scalar(int32_t scalar);

CATS_API vec2i_t add2i(vec2i_t a, vec2i_t b);
CATS_API vec2i_t sub2i(vec2i_t a, vec2i_t b);
CATS_API vec2i_t mul2i(vec2i_t a, vec2i_t b);
CATS_API vec2i_t div2i(vec2i_t a, vec2i_t b);

CATS_API vec3i_t add3i(vec3i_t a, vec3i_t b);
CATS_API vec3i_t sub3i(vec3i_t a, vec3i_t b);
CATS_API vec3i_t mul3i(vec3i_t a, vec3i_t b);
CATS_API vec3i_t div3i(vec3i_t a, vec3i_t b);

CATS_API vec4i_t add4i(vec4i_t a, vec4i_t b);
CATS_API vec4i_t sub4i(vec4i_t a, vec4i_t b);
CATS_API vec4i_t mul4i(vec4i_t a, vec4i_t b);
CATS_API vec4i_t div4i(vec4i_t a, vec4i_t b);

CATS_API float length2(vec2f_t vec);
CATS_API float length3(vec3f_t vec);
CATS_API float length4(vec4f_t vec);

CATS_API float distance2(vec2f_t a, vec2f_t b);
CATS_API float distance3(vec3f_t a, vec3f_t b);
CATS_API float distance4(vec4f_t a, vec4f_t b);

CATS_API vec2f_t lerp2(vec2f_t a, vec2f_t b, float t);
CATS_API vec3f_t lerp3(vec3f_t a, vec3f_t b, float t);
CATS_API vec4f_t lerp4(vec4f_t a, vec4f_t b, float t);

CATS_API vec2f_t normalize2(vec2f_t vec);
CATS_API vec3f_t normalize3(vec3f_t vec);
CATS_API vec4f_t normalize4(vec4f_t vec);

CATS_API float cross2(vec2f_t a, vec2f_t b);
CATS_API vec3f_t cross3(vec3f_t a, vec3f_t b);

CATS_API float dot2(vec2f_t a, vec2f_t b);
CATS_API float dot3(vec3f_t a, vec3f_t b);
CATS_API float dot4(vec4f_t a, vec4f_t b);

CATS_API vec2f_t mix2(vec2f_t a, vec2f_t b, float f);
CATS_API vec3f_t mix3(vec3f_t a, vec3f_t b, float f);
CATS_API vec4f_t mix4(vec4f_t a, vec4f_t b, float f);

// Matrix
typedef union mat4 mat4_t;

union mat4 {
	float elements[4][4];
	vec4f_t columns[4];
};

CATS_API mat4_t mat4_identity();
CATS_API mat4_t mat4_mul(mat4_t a, mat4_t b);
CATS_API mat4_t mat4_projection_ortho(float left, float right, float top, float bottom, float znear, float zfar);
CATS_API mat4_t mat4_projection_perspective(float fov, float aspect, float znear, float zfar);
CATS_API mat4_t mat4_lookat(vec3f_t eye, vec3f_t target, vec3f_t up);
CATS_API mat4_t mat4_translate(mat4_t mat, vec3f_t translation);
CATS_API mat4_t mat4_rotate(mat4_t mat, vec3f_t axis, float rad);

// Primitives
typedef struct range2 range2_t;
typedef struct range3 range3_t;
typedef struct range4 range4_t;
typedef struct circle circle_t;
typedef struct sphere sphere_t;

struct range2 { vec2f_t min, max; };
struct range3 { vec3f_t min, max; };
struct range4 { vec4f_t min, max; };

struct circle {
	vec2f_t pos;
	float radius;
};

struct sphere {
	vec3f_t pos;
	float radius;
};

// Collisions
CATS_API bool collision_range2_range2(range2_t a, range2_t b);
CATS_API bool collision_range2_circle(range2_t a, circle_t b);
CATS_API bool collision_circle_circle(circle_t a, circle_t b);
CATS_API bool collision_point_range2(vec2f_t a, range2_t b);
CATS_API bool collision_point_circle(vec2f_t a, circle_t b);

#endif // INCLUDE_MATH_H