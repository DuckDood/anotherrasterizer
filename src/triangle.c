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

static uint32_t pack_color32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	return (uint32_t)0 | (uint32_t)r << 24 | (uint32_t)g << 16 | (uint32_t)b << 8 | (uint32_t)a;
}


void rasterize_triangle(vertex a, vertex b, vertex c, mat4 model_matrix, vec2 screen_dimensions, float *depth_buffer, int depth_pitch, uint32_t *pixel_buffer, int pixel_pitch) {
	int depth_pitch32 = depth_pitch / sizeof(float);
	int pixel_pitch32 = pixel_pitch / sizeof(uint32_t);

	vec2 vertex1 = (XY(a.position) * 0.5 + 0.5) * screen_dimensions;
	vec2 vertex2 = (XY(b.position) * 0.5 + 0.5) * screen_dimensions;
	vec2 vertex3 = (XY(c.position) * 0.5 + 0.5) * screen_dimensions;


	vec2 min_coordinate = MAX2(VEC2(fmin(fmin(X(vertex1), X(vertex2)), X(vertex3)),
				fmin(fmin(Y(vertex1), Y(vertex2)), Y(vertex3))),
			VEC2(0, 0));
	vec2 max_coordinate = MIN2(VEC2(fmax(fmax(X(vertex1), X(vertex2)), X(vertex3)),
				fmax(fmax(Y(vertex1), Y(vertex2)), Y(vertex3))),
			screen_dimensions);

	for (int y = Y(min_coordinate); y <= Y(max_coordinate); ++y) {
		for (int x = X(min_coordinate); x <= X(max_coordinate); ++x) {
			// https://stackoverflow.com/questions/24441631/how-exactly-does-opengl-do-perspectively-correct-linear-interpolation
			// helped a bit with this and https://www.youtube.com/watch?v=yyJ-hdISgnw
			// https://www.youtube.com/watch?v=yyJ-hdISgnw helped with the entire
			// project actually
			tri_detection_data info = inside_tri(vertex1, vertex2, vertex3, VEC2(x, y));
			if (info.inside) {
				vec3 vertex_depths = VEC3(W(a.position), W(b.position), W(c.position));

				vec3 vertex_depths_z = VEC3(Z(a.position), Z(b.position), Z(c.position));

				float depth = DOT3(vertex_depths, info.weights);
				float z_depth = DOT3(vertex_depths_z, info.weights);
				if (z_depth < depth_buffer[y * pixel_pitch32 + x]) {
					vec2 coord =
						a.uv * vertex_depths[0] * X(info.weights) +
						b.uv * vertex_depths[1] * Y(info.weights) +
						c.uv * vertex_depths[2] * Z(info.weights);
					;
					vec3 normal =
						a.normal * vertex_depths[0] * X(info.weights) +
						b.normal * vertex_depths[1] * Y(info.weights) +
						c.normal * vertex_depths[2] * Z(info.weights);

					normal /= depth;
					coord /= depth;

					normal /= (float)MAG3(normal);
					normal = m4_v4_mul(model_matrix, VEC4_V3(normal, 0));

					float shading = DOT3(normal, VEC3(0, 1, 0)) * 0.5 + 0.5;
					int checker_index =
						((int)(coord[0] * 100) + ((int)(coord[1] * 100) % 2)) % 2;
					int r = shading * checker_index * 255;
					int b = shading * checker_index * 255;
					int g = 0;
					pixel_buffer[y * pixel_pitch32 + x] = pack_color32(r, g, b, 255);
					depth_buffer[y * depth_pitch32 + x] = z_depth;
				}
			}
		}
	}
}
