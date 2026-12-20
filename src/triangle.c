#include <triangle.h>

vec2 perpendicular(vec2 v) {
	return VEC2(v[1], -v[0]);
}

float tri_area(vec2 a, vec2 b, vec2 c) {
	return DOT2(perpendicular(b-a), c-a) * 0.5;
}

tri_detection_data inside_tri(vec2 a, vec2 b, vec2 c, vec2 p) {
	float area_abp = tri_area(a, b, p);
	float area_bcp = tri_area(b, c, p);
	float area_cap = tri_area(c, a, p);

	float total_area_inv = 1/(area_abp + area_bcp + area_cap);

	tri_detection_data info;

	X(info.weights) = area_bcp * total_area_inv;
	Y(info.weights) = area_cap * total_area_inv;
	Z(info.weights) = area_abp * total_area_inv;

	info.inside = (area_abp >= 0) == (area_bcp >= 0) && (area_abp >= 0) ==  (area_cap >= 0);
	return info;
}
