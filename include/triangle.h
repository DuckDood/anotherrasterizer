#pragma once
#include <stdbool.h>
#include <vector.h>
#include <stdint.h>

typedef struct {
	bool inside;
	vec3 weights;
} tri_detection_data;

float tri_area(vec2 a, vec2 b, vec2 c);
tri_detection_data inside_tri(vec2 a, vec2 b, vec2 c, vec2 p);

typedef struct {
	vec4 position;
	vec3 normal;
	vec2 uv;
} vertex;

void rasterize_triangle(vertex a, vertex b, vertex c, mat4 normal_matrix, vec2 screen_dimensions, float *depth_buffer, int depth_pitch, uint32_t *pixel_buffer, int pixel_pitch, int material);

void draw_triangle(vertex a, vertex b, vertex c, mat4 perspective_view_model_matrix, mat4 normal_matrix, vec2 screen_dimensions, float *depth_buffer, int depth_pitch, uint32_t *pixel_buffer, int pixel_pitch, int material);
