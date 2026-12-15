#ifndef __H_MATH__
#define __H_MATH__

#include <math.h>
#include <stdint.h>
#include <stdbool.h>

#define PI 3.1415926535

typedef struct {
    double_t x, y;
} vec2_d;

typedef struct {
    double_t x, y, z;
} vec3_d;

typedef struct {
    float_t x, y;
} vec2_f;

typedef struct {
    float_t x, y, z;
} vec3_f;

typedef struct {
    float_t x, y, z, w;
} vec4_f;

typedef struct {
    int16_t x, y;
} vec2_i;

typedef struct {
    int16_t x, y, z;
} vec3_i;

typedef struct {
    float_t m[2][2];
} mat2x2_f;

typedef struct {
    float_t m[3][3];
} mat3x3_f;

typedef struct {
    float_t m[4][4];
} mat4x4_f;

typedef struct {
    vec3_f normal;
    float_t distance;
} plane_t;

typedef struct {
    vec3_f origin;
    vec3_f direction;
} ray_t;

float_t convert_to_radians(float_t degrees);
float_t calculate_dot_product(vec3_f a, vec3_f b);
vec3_f calculate_cross_product(vec3_f a, vec3_f b);
vec3_f to_cartesian_coords(vec4_f vec);
vec3_f calculate_normal(vec3_f a, vec3_f b, vec3_f c);

vec3_f normalize(vec3_f vec);
vec3_f add_vectors(vec3_f a, vec3_f b);
vec3_f sub_vectors(vec3_f a, vec3_f b);
vec3_f mul_vector(vec3_f a, float_t b);
vec3_f div_vector(vec3_f a, float_t b);
float_t dist_point_plane(vec3_f p, vec3_f plane_p, vec3_f plane_n);
vec3_f vector_intersect_plane(vec3_f plane_p, vec3_f plane_n, vec3_f line_start, vec3_f line_end, float_t* t);
vec2_f project_point(vec3_f p);

mat4x4_f perspective(float_t fov_rad, float_t aspect, float_t z_near, float_t z_far);
mat4x4_f look_at(vec3_f pos, vec3_f target, vec3_f up);
mat4x4_f matrix_quick_invert(mat4x4_f mat);

mat4x4_f matrix_rotation_x(float_t angle_rad);
mat4x4_f matrix_rotation_y(float_t angle_rad);
mat4x4_f matrix_rotation_z(float_t angle_rad);
mat4x4_f matrix_translation(float_t x, float_t y, float_t z);
mat4x4_f matrix_inverse(mat4x4_f mat);

mat3x3_f matrix3_rotation_x(float_t angle_rad);
mat3x3_f matrix3_rotation_y(float_t angle_rad);
mat3x3_f matrix3_rotation_z(float_t angle_rad);
vec3_f multiply_vec3_mat3(vec3_f vec, mat3x3_f mat);

mat4x4_f multiply_mat4_mat4(mat4x4_f mat1, mat4x4_f mat2);
vec4_f multiply_vec4_mat4(vec4_f vec, mat4x4_f mat);

ray_t cast_ray(uint16_t x, uint16_t y, uint16_t buffer_width, uint16_t buffer_height, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj);
bool ray_plane_intersection(ray_t ray, plane_t plane, vec3_f* intersection, float_t* t);

#endif