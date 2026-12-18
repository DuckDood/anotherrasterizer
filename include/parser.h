#pragma once
#include <vector.h>

typedef struct {
	vec3 *positions;
	vec3 *normals;
	vec2 *texture_coordinates;
	
	int count;
} parse_data;

parse_data load_obj(char *data);
parse_data load_obj_from_file(const char *filename);
