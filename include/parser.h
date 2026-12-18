#pragma once
#include <vector.h>

vec3 * load_obj(char *data, int *count);
vec3 * load_obj_from_file(const char *filename, int *count);
