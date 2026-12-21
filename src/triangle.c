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

void rasterize_triangle(vertex a, vertex b, vertex c, mat4 normal_matrix, vec2 screen_dimensions, float *depth_buffer, int depth_pitch, uint32_t *pixel_buffer, int pixel_pitch, int material) {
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
					normal = m4_v4_mul(normal_matrix, VEC4_V3(normal, 0));

					vec3 light_dir = VEC3(0.436436, 0.872872, 0.218218);
					float shading = DOT3(normal, light_dir) * 0.5 + 0.5;
					int r;
					int b;
					int g;
					switch(material) {
						default:
						case 0:
							{
								int checker_index =
									((int)(coord[0] * 100) + ((int)(coord[1] * 100) % 2)) % 2;
								r = shading * checker_index * 255;
								b = shading * checker_index * 255;
								g = 0;
							}
						break;
						case 1:
							{
								float mat_index = sin(coord[0] * 100) * 0.5 + 0.5;
								float mat_index_2 = sin(coord[1] * 100) * 0.5 + 0.5; 
								r = sqrt(mat_index * 255*255) * shading;
								g = sqrt((1-mat_index) * 255*255) * shading;
								b = mat_index_2 * 255 * shading;
									
							}
						break;
					}
					pixel_buffer[y * pixel_pitch32 + x] = pack_color32(r, g, b, 255);
					depth_buffer[y * depth_pitch32 + x] = z_depth;
				}
			}
		}
	}
}

void draw_triangle(vertex a, vertex b, vertex c, mat4 perspective_view_model_matrix, mat4 normal_matrix, vec2 screen_dimensions, float *depth_buffer, int depth_pitch, uint32_t *pixel_buffer, int pixel_pitch, int material) {
	a.position = m4_v4_mul(perspective_view_model_matrix, a.position);
	b.position = m4_v4_mul(perspective_view_model_matrix, b.position);
	c.position = m4_v4_mul(perspective_view_model_matrix, c.position);

	

	// https://stackoverflow.com/questions/9120032/determine-winding-of-a-2d-triangles-after-triangulation
	vec3 cross = CROSS3(VEC3_V2(XY(b.position/W(b.position)) - XY(a.position/W(a.position)), 0), VEC3_V2(XY(c.position/W(c.position)) - XY(b.position/W(b.position)), 0));
	if(fmin(fmin(W(a.position), W(b.position)), W(c.position)) > 0) {
		if(Z(cross) < 0) return;
	}


	bool clip_a = false;
	bool clip_b = false;

	int clip_count = 0;

	if(Z(a.position) < -W(a.position)) {
		clip_a = true;
		clip_count++;
	}
	if(Z(b.position) < -W(b.position)) {
		clip_b = true;
		clip_count++;

	}
	if(Z(c.position) < -W(c.position)) {
		clip_count++;
	}

	//if(clip_count >= 3) continue;

	vec4 clipped_positions[6];
	vec4 clipped_normals[6];
	vec2 clipped_coords[6];
	int tri_count = 0;

	switch(clip_count) {
		case 0:
			tri_count = 1;
			clipped_positions[0] = a.position;
			clipped_normals[0] = a.normal;
			clipped_coords[0] = a.uv;

			clipped_positions[1] = b.position;
			clipped_normals[1] = b.normal;
			clipped_coords[1] = b.uv;

			clipped_positions[2] = c.position;
			clipped_normals[2] = c.normal;
			clipped_coords[2] = c.uv;
			break;

		case 1:
			{
				tri_count = 2;
				// https://stackoverflow.com/questions/74911430/how-can-i-near-clip-vertices-in-homogenous-clip-space-w-xyz-w
				// https://www.youtube.com/watch?v=yyJ-hdISgnw
				vec4 src = clip_a? a.position : clip_b? b.position : c.position;
				vec4 dst2 = clip_a? b.position : a.position;
				vec4 dst1 = clip_a? c.position : clip_b? c.position : b.position;

				vec2 src_coord = clip_a? a.uv : clip_b? b.uv : c.uv;
				vec2 dst2_coord = clip_a? b.uv : a.uv;
				vec2 dst1_coord = clip_a? c.uv : clip_b? c.uv : b.uv;

				vec4 src_normal = clip_a? a.normal : clip_b? b.normal : c.normal;
				vec4 dst2_normal = clip_a? b.normal : a.normal;
				vec4 dst1_normal = clip_a? c.normal : clip_b? c.normal : b.normal;

				float d1 = Z(src) - (-W(src));
				float d2 = Z(dst1) - (-W(dst1));

				float t1 = d1/(d1-d2);

				d2 = Z(dst2) - (-W(dst2));

				float t2 = d1/(d1-d2);

				clipped_positions[2] = src + (dst1-src) * t1;
				clipped_positions[1] = src + (dst2-src) * t2;
				clipped_positions[0] = dst2;

				clipped_positions[5] = dst2;
				clipped_positions[4] = dst1;
				clipped_positions[3] = src + (dst1-src) * t1;

				clipped_coords[2] = src_coord + (dst1_coord-src_coord) * t1;
				clipped_coords[1] = src_coord + (dst2_coord-src_coord) * t2;
				clipped_coords[0] = dst2_coord;

				clipped_coords[5] = dst2_coord;
				clipped_coords[4] = dst1_coord;
				clipped_coords[3] = src_coord + (dst1_coord-src_coord) * t1;

				clipped_normals[2] = src_normal + (dst1_normal-src_normal) * t1;
				clipped_normals[1] = src_normal + (dst2_normal-src_normal) * t2;
				clipped_normals[0] = dst2_normal;

				clipped_normals[5] = dst2_normal;
				clipped_normals[4] = dst1_normal;
				clipped_normals[3] = src_normal + (dst1_normal-src_normal) * t1;
			}
			break;

		case 2:
			{
				tri_count = 1;
				vec4 dst = clip_a? clip_b? c.position : b.position : a.position;
				vec4 src1 = clip_a? a.position : clip_b? b.position : c.position;
				vec4 src2 = clip_a? clip_b? b.position : c.position : clip_b? c.position : a.position;

				vec2 dst_coord = clip_a? clip_b? c.uv : b.uv : a.uv;
				vec2 src1_coord = clip_a? a.uv : clip_b? b.uv : c.uv;
				vec2 src2_coord = clip_a? clip_b? b.uv : c.uv : clip_b? c.uv : a.uv;

				vec4 dst_normal = clip_a? clip_b? c.normal : b.normal : a.normal;
				vec4 src1_normal = clip_a? a.normal : clip_b? b.normal : c.normal;
				vec4 src2_normal = clip_a? clip_b? b.normal : c.normal : clip_b? c.normal : a.normal;


				float d1 = Z(src1) - (-W(src1));
				float d2 = Z(dst) - (-W(dst));

				float t1 = d1/(d1-d2);

				d1 = Z(src2) - (-W(src2));

				float t2 = d1/(d1-d2);

				clipped_positions[0] = dst;
				clipped_positions[1] = src1 + (dst-src1) * t1;
				clipped_positions[2] = src2 + (dst-src2) * t2;

				clipped_coords[0] = dst_coord;
				clipped_coords[1] = src1_coord + (dst_coord-src1_coord) * t1;
				clipped_coords[2] = src2_coord + (dst_coord-src2_coord) * t2;

				clipped_normals[0] = dst_normal;
				clipped_normals[1] = src1_normal + (dst_normal-src1_normal) * t1;
				clipped_normals[2] = src2_normal + (dst_normal-src2_normal) * t2;
			}
			break;
		default: return;

	}



	for(int i = 0; i < tri_count * 3; ++i) {
		float pre_div_w = 1/W(clipped_positions[i]);
		clipped_positions[i] *= pre_div_w;
		W(clipped_positions[i]) = pre_div_w;
	}

	for(int i = 0; i < tri_count; ++i) {
		vertex a, b, c;
		a.position = clipped_positions[i * 3];
		b.position = clipped_positions[1 + i * 3];
		c.position = clipped_positions[2 + i * 3];

		a.normal = clipped_normals[i * 3];
		b.normal = clipped_normals[1 + i * 3];
		c.normal = clipped_normals[2 + i * 3];

		a.uv = clipped_coords[i * 3];
		b.uv = clipped_coords[1 + i * 3];
		c.uv = clipped_coords[2 + i * 3];
		rasterize_triangle(a, b, c, normal_matrix, screen_dimensions, depth_buffer, depth_pitch, pixel_buffer, pixel_pitch, material);
	}
}
