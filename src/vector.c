#include <vector.h>
#include <string.h>


mat4 m4_m4_mul(mat4 x, mat4 y) { 
	return (mat4)
	{	
		(vec4){y.columns[0][0] * x.columns[0][0] + y.columns[0][1] * x.columns[1][0] + y.columns[0][2] * x.columns[2][0] + y.columns[0][3] * x.columns[3][0] , y.columns[0][0] * x.columns[0][1] + y.columns[0][1] * x.columns[1][1] + y.columns[0][2] * x.columns[2][1] + y.columns[0][3] * x.columns[3][1] , y.columns[0][0] * x.columns[0][2] + y.columns[0][1] * x.columns[1][2] + y.columns[0][2] * x.columns[2][2] + y.columns[0][3] * x.columns[3][2] , y.columns[0][0] * x.columns[0][3] + y.columns[0][1] * x.columns[1][3] + y.columns[0][2] * x.columns[2][3] + y.columns[0][3] * x.columns[3][3]},
		(vec4){y.columns[1][0] * x.columns[0][0] + y.columns[1][1] * x.columns[1][0] + y.columns[1][2] * x.columns[2][0] + y.columns[1][3] * x.columns[3][0] , y.columns[1][0] * x.columns[0][1] + y.columns[1][1] * x.columns[1][1] + y.columns[1][2] * x.columns[2][1] + y.columns[1][3] * x.columns[3][1] , y.columns[1][0] * x.columns[0][2] + y.columns[1][1] * x.columns[1][2] + y.columns[1][2] * x.columns[2][2] + y.columns[1][3] * x.columns[3][2] , y.columns[1][0] * x.columns[0][3] + y.columns[1][1] * x.columns[1][3] + y.columns[1][2] * x.columns[2][3] + y.columns[1][3] * x.columns[3][3]},
		(vec4){y.columns[2][0] * x.columns[0][0] + y.columns[2][1] * x.columns[1][0] + y.columns[2][2] * x.columns[2][0] + y.columns[2][3] * x.columns[3][0] , y.columns[2][0] * x.columns[0][1] + y.columns[2][1] * x.columns[1][1] + y.columns[2][2] * x.columns[2][1] + y.columns[2][3] * x.columns[3][1] , y.columns[2][0] * x.columns[0][2] + y.columns[2][1] * x.columns[1][2] + y.columns[2][2] * x.columns[2][2] + y.columns[2][3] * x.columns[3][2] , y.columns[2][0] * x.columns[0][3] + y.columns[2][1] * x.columns[1][3] + y.columns[2][2] * x.columns[2][3] + y.columns[2][3] * x.columns[3][3]},
		(vec4){y.columns[3][0] * x.columns[0][0] + y.columns[3][1] * x.columns[1][0] + y.columns[3][2] * x.columns[2][0] + y.columns[3][3] * x.columns[3][0] , y.columns[3][0] * x.columns[0][1] + y.columns[3][1] * x.columns[1][1] + y.columns[3][2] * x.columns[2][1] + y.columns[3][3] * x.columns[3][1] , y.columns[3][0] * x.columns[0][2] + y.columns[3][1] * x.columns[1][2] + y.columns[3][2] * x.columns[2][2] + y.columns[3][3] * x.columns[3][2] , y.columns[3][0] * x.columns[0][3] + y.columns[3][1] * x.columns[1][3] + y.columns[3][2] * x.columns[2][3] + y.columns[3][3] * x.columns[3][3]}
	};
}

vec4 m4_v4_mul(mat4 m, vec4 v) {
	return (vec4)
	{	
		v[0] * m.columns[0][0] + v[1] * m.columns[1][0] + v[2] * m.columns[2][0] + v[3] * m.columns[3][0],
		v[0] * m.columns[0][1] + v[1] * m.columns[1][1] + v[2] * m.columns[2][1] + v[3] * m.columns[3][1],
		v[0] * m.columns[0][2] + v[1] * m.columns[1][2] + v[2] * m.columns[2][2] + v[3] * m.columns[3][2],
		v[0] * m.columns[0][3] + v[1] * m.columns[1][3] + v[2] * m.columns[2][3] + v[3] * m.columns[3][3]
	};
}

mat4 transpose(mat4 mat) {
	mat4 out;
	out.columns[0][0] = mat.columns[0][0];
	out.columns[1][0] = mat.columns[0][1];
	out.columns[2][0] = mat.columns[0][2];
	out.columns[3][0] = mat.columns[0][3];

	out.columns[0][1] = mat.columns[1][0];
	out.columns[1][1] = mat.columns[1][1];
	out.columns[2][1] = mat.columns[1][2];
	out.columns[3][1] = mat.columns[1][3];

	out.columns[0][2] = mat.columns[2][0];
	out.columns[1][2] = mat.columns[2][1];
	out.columns[2][2] = mat.columns[2][2];
	out.columns[3][2] = mat.columns[2][3];

	out.columns[0][3] = mat.columns[3][0];
	out.columns[1][3] = mat.columns[3][1];
	out.columns[2][3] = mat.columns[3][2];
	out.columns[3][3] = mat.columns[3][3];

	return out;
}

mat4 construct_mat4_cm(float array[16]) {
	mat4 out;
	memcpy(&out, array, sizeof(float) * 16);
	return out;
}

mat4 construct_mat4_rm(float array[16]) {
	mat4 out;
	memcpy(&out, array, sizeof(float) * 16);
	return transpose(out);
}

mat4 gen_rotation_matrix(float yaw, float pitch, float roll) {
	return construct_mat4_cm((float[16]){
		cos(roll) * cos(yaw),
		sin(roll) * cos(yaw),
		-sin(yaw),
		0,

		cos(roll) * sin(yaw) * sin(pitch) - sin(roll) * cos(pitch),
		sin(roll) * sin(yaw) * sin(pitch) + cos(roll) * cos(pitch),
		cos(yaw) * sin(pitch),
		0,

		cos(roll) * sin(yaw) * cos(pitch) + sin(roll) * sin(pitch),
		sin(roll) * sin(yaw) * cos(pitch) - cos(roll) * sin(pitch),
		cos(yaw) * cos(pitch),
		0,

		0,
		0,
		0,
		1
		});

}

mat4 gen_scale_matrix(vec3 scale) {
	return construct_mat4_cm((float[16]){
		scale[0],
		0,
		0,
		0,

		0,
		scale[1],
		0,
		0,

		0,
		0,
		scale[2],
		0,

		0,
		0,
		0,
		1
		});
}

mat4 gen_translation_matrix(vec3 pos) {
	return construct_mat4_cm((float[16]){
		1,
		0,
		0,
		0,

		0,
		1,
		0,
		0,

		0,
		0,
		1,
		0,

		pos[0],
		pos[1],
		pos[2],
		1
		});
}

mat4 gen_transformation_matrix(vec3 position, vec3 rotation, vec3 scale) {
	return m4_m4_mul(gen_translation_matrix(position), m4_m4_mul(gen_rotation_matrix(rotation[1], rotation[0], rotation[2]), gen_scale_matrix(scale)));
}

mat4 gen_inverse_transformation_matrix(vec3 position, vec3 rotation, vec3 scale) {
	//return m4_m4_mul(gen_translation_matrix(position), m4_m4_mul(gen_rotation_matrix(rotation[1], rotation[0], rotation[2]), gen_scale_matrix(scale)));
	return m4_m4_mul(gen_scale_matrix(1/scale), m4_m4_mul(transpose(gen_rotation_matrix(rotation[1], rotation[0], rotation[2])), gen_translation_matrix(-position)));
}

mat4 gen_perspective_matrix(float fov, float aspect_ratio, float near_clip_dist, float far_clip_dist) { 
	return construct_mat4_cm((float[16]){
		1/(aspect_ratio*tan(fov/2)),
		0,
		0,
		0,

		0,
		1/(tan(fov/2)),
		0,
		0,

		0,
		0,
		-((far_clip_dist+near_clip_dist)/(far_clip_dist-near_clip_dist)),
		-1,

		0,
		0,
		-((2*far_clip_dist*near_clip_dist)/(far_clip_dist-near_clip_dist)),
		0,
		});
}
