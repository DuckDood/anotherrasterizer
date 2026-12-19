#pragma once
#include <math.h>
typedef float vec2 __attribute__ ((vector_size(sizeof(float) * 2)));
typedef float vec3 __attribute__ ((vector_size(sizeof(float) * 4)));
typedef float vec4 __attribute__ ((vector_size(sizeof(float) * 4)));

typedef struct {
	vec4 columns[4];
} mat4;

#define VEC2(x,y) (vec2){x, y}
#define VEC3(x,y,z) (vec3){x, y, z}
#define VEC4(x,y,z,w) (vec4){x, y, z, w}

#define VEC3_V2(x,z) (vec3){(x)[0], (x)[1], z}

#define VEC4_V3(x,w) (vec4){(x)[0], (x)[1], (x)[2], w}

#define MIN2(a, b) VEC2(fmin((a)[0], (b)[0]), fmin((a)[1], (b)[1]))
#define MAX2(a, b) VEC2(fmax((a)[0], (b)[0]), fmax((a)[1], (b)[1]))


#define DOT2(a,b) ((a)[0] * (b)[0] + (a)[1] * (b)[1])
#define DOT3(a,b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#define DOT4(a,b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2] + (a)[3] * (b)[3])

#define CROSS3(a,b) VEC3((a)[1] * (b)[2] - (a)[2] * (b)[1], (a)[2] * (b)[0] - (a)[0]*(b)[2], (a)[0] * (b)[1] - (a)[1]*(b)[0]);

#define MAG2(a) (sqrt(DOT2(a,a)))
#define MAG3(a) (sqrt(DOT3(a,a)))
#define MAG4(a) (sqrt(DOT4(a,a)))

#define X(a) ((a)[0])
#define XY(a) VEC2((a)[0], (a)[1])
#define XYZ(a) VEC3((a)[0], (a)[1], (a)[2])

#define Y(a) ((a)[1])
#define Z(a) ((a)[2])

#define W(a) ((a)[3])



mat4 m4_m4_mul(mat4 x, mat4 y); 

vec4 m4_v4_mul(mat4 m, vec4 v);

mat4 transpose(mat4 mat);

mat4 construct_mat4_cm(float array[16]);

mat4 construct_mat4_rm(float array[16]);

mat4 gen_rotation_matrix(float yaw, float pitch, float roll);

mat4 gen_scale_matrix(vec3 scale);

mat4 gen_translation_matrix(vec3 pos);

mat4 gen_transformation_matrix(vec3 position, vec3 rotation, vec3 scale);

mat4 gen_inverse_transformation_matrix(vec3 position, vec3 rotation, vec3 scale);

mat4 gen_perspective_matrix(float fov, float aspect_ratio, float near_clip_dist, float far_clip_dist);
