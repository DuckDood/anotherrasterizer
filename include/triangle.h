#pragma once
#include <stdbool.h>
#include <vector.h>

typedef struct {
	bool inside;
	vec3 weights;
} tri_detection_data;

float tri_area(vec2 a, vec2 b, vec2 c);
tri_detection_data inside_tri(vec2 a, vec2 b, vec2 c, vec2 p);
