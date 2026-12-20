#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_video.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#define PIXEL_REDUCTION 4

#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_main.h>

#include <vector.h>
#include <triangle.h>
#include <parser.h>

struct progstate {
	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Texture *screen_texture;

	vec3 model_position;
	vec3 model_rotation;

	vec3 camera_position;
	vec3 camera_rotation;

	float *depth_buffer;

	vec3 *vert_data;
	vec3 *normal_data;
	vec2 *coord_data;
	int vert_count;


	int width, height;
};

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
	*appstate = calloc(1, sizeof(struct progstate));
	struct progstate *state = *appstate;
	if(*appstate == NULL) {
		fprintf(stderr, "Failed to allocate memory for program state\n");
		goto terminate;
	}

	if(!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "Failed to initialize SDL3: %s\n", SDL_GetError());
		goto terminate;
	}

	state->width = 400;
	state->height = 300;

	if(!SDL_CreateWindowAndRenderer("rasterizer", state->width * PIXEL_REDUCTION, state->height * PIXEL_REDUCTION, SDL_WINDOW_RESIZABLE, &state->window, &state->renderer)) {
		fprintf(stderr, "Failed to create SDL3 window or renderer: %s\n", SDL_GetError());
		goto terminate;
	}

	state->screen_texture = SDL_CreateTexture(state->renderer, SDL_PIXELFORMAT_ABGR32, SDL_TEXTUREACCESS_STREAMING, state->width, state->height);
	if(state->screen_texture == NULL) {
		fprintf(stderr, "Failed to create screen_texture: %s\n", SDL_GetError());
		goto terminate;
	}
	SDL_SetTextureScaleMode(state->screen_texture, SDL_SCALEMODE_NEAREST);

	state->model_position = VEC3(0, 0, 0);
	state->model_rotation = VEC3(0, 0, 0);

	state->camera_position = VEC3(0, 0, 3);
	state->camera_rotation = VEC3(0, 0, 0);

	parse_data info = load_obj_from_file("cube.obj");
	state->vert_data = info.positions;
	state->coord_data = info.texture_coordinates;
	state->normal_data = info.normals;
	state->vert_count = info.count;

	state->depth_buffer = malloc(sizeof(float) * state->width * state->height);


	//return SDL_APP_SUCCESS;



	return SDL_APP_CONTINUE;

terminate:
	fflush(stderr);
	return SDL_APP_FAILURE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
	if(appstate == NULL) return;
	struct progstate *state = appstate;

	SDL_DestroyTexture(state->screen_texture);
	SDL_DestroyRenderer(state->renderer);
	SDL_DestroyWindow(state->window);


	free(appstate);
	SDL_Quit();
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
	struct progstate *state = appstate;

	switch(event->type) {
		case SDL_EVENT_QUIT:
			return SDL_APP_SUCCESS;
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			SDL_SetWindowRelativeMouseMode(state->window, !SDL_GetWindowRelativeMouseMode(state->window));
			break;
		case SDL_EVENT_MOUSE_MOTION:
			{
				int y_size;
				SDL_GetWindowSize(state->window, NULL, &y_size);
				X(state->camera_rotation) -= event->motion.yrel / y_size;
				Y(state->camera_rotation) -= event->motion.xrel / y_size;
			}
			break;
		case SDL_EVENT_WINDOW_RESIZED:
			state->width = event->window.data1 / PIXEL_REDUCTION;
			state->height = event->window.data2 / PIXEL_REDUCTION;

			SDL_DestroyTexture(state->screen_texture);
			state->screen_texture = SDL_CreateTexture(state->renderer, SDL_PIXELFORMAT_ABGR32, SDL_TEXTUREACCESS_STREAMING, state->width, state->height);
			if(state->screen_texture == NULL) {
				fprintf(stderr, "Failed to resize screen_texture: %s\n", SDL_GetError());
				return SDL_APP_FAILURE;
			}
			SDL_SetTextureScaleMode(state->screen_texture, SDL_SCALEMODE_NEAREST);
			free(state->depth_buffer);
			state->depth_buffer = malloc(sizeof(float) * state->width * state->height);
			break;
	}

	return SDL_APP_CONTINUE;
}

uint32_t pack_color32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	return (uint32_t)0 | (uint32_t)r << 24 | (uint32_t)g << 16 | (uint32_t)b << 8 | (uint32_t)a;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
	uint64_t start_time = SDL_GetTicksNS();
	struct progstate *state = appstate;

	const bool *keyboard_state = SDL_GetKeyboardState(NULL);


	if(keyboard_state[SDL_SCANCODE_LEFT]) {
		Y(state->model_rotation) -= 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_RIGHT]) {
		Y(state->model_rotation) += 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_UP]) {
		X(state->model_rotation) -= 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_DOWN]) {
		X(state->model_rotation) += 0.1;
	}


	if(keyboard_state[SDL_SCANCODE_W]) {
		X(state->camera_position) -= sin(Y(state->camera_rotation)) * cos(X(state->camera_rotation)) * 0.1;
		Z(state->camera_position) -= cos(Y(state->camera_rotation)) * cos(X(state->camera_rotation)) * 0.1;

		Y(state->camera_position) += sin(X(state->camera_rotation)) * 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_S]) {
		X(state->camera_position) += sin(Y(state->camera_rotation)) * cos(X(state->camera_rotation)) * 0.1;
		Z(state->camera_position) += cos(Y(state->camera_rotation)) * cos(X(state->camera_rotation)) * 0.1;

		Y(state->camera_position) -= sin(X(state->camera_rotation)) * 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_A]) {
		X(state->camera_position) -= cos(Y(state->camera_rotation)) * 0.1;
		Z(state->camera_position) += sin(Y(state->camera_rotation)) * 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_D]) {
		X(state->camera_position) += cos(Y(state->camera_rotation)) * 0.1;
		Z(state->camera_position) -= sin(Y(state->camera_rotation)) * 0.1;
	}

	


	uint32_t *pixels;
	int pitch;
	SDL_LockTexture(state->screen_texture, NULL, (void**)&pixels, &pitch);
	int pitch32 = pitch / sizeof(uint32_t);
	for(int y = 0; y < state->screen_texture->h; ++y) {
		for(int x = 0; x < state->screen_texture->w; ++x) {
			pixels[y * pitch32 + x] = pack_color32(0, 0, 0, 255);
			state->depth_buffer[y * state->width + x] = INFINITY;
		}
	}

	/*vec3 vert_data[] = { // two faces
		// front face
		{-0.5, 0.5,  0.5},
		{-0.5, -0.5,  0.5},
		{0.5, -0.5,  0.5},

		{-0.5, 0.5,  0.5},
		{0.5, -0.5,  0.5},
		{0.5, 0.5,  0.5},

		// back face
		{0.5, -0.5,  -0.5},
		{-0.5, -0.5,  -0.5},
		{-0.5, 0.5,  -0.5},

		{0.5, 0.5,  -0.5},
		{0.5, -0.5,  -0.5},
		{-0.5, 0.5,  -0.5},


		// left face
		{-0.5,  0.5, -0.5},
		{-0.5,  -0.5, -0.5},
		{-0.5,  -0.5, 0.5},

		{-0.5,  -0.5, 0.5},
		{-0.5,  0.5, 0.5},
		{-0.5,  0.5, -0.5},

		// right face
		{0.5,  -0.5, 0.5},
		{0.5,  -0.5, -0.5},
		{0.5,  0.5, -0.5},

		{0.5,  0.5, -0.5},
		{0.5,  0.5, 0.5},
		{0.5,  -0.5, 0.5},

		// top face
		{-0.5,  0.5,  0.5},
		{0.5,  0.5,  -0.5},
		{-0.5,  0.5,  -0.5},

		{-0.5,  0.5,  0.5},
		{0.5,  0.5,  0.5},
		{0.5,  0.5,  -0.5},

		// bottom face
		{-0.5,  -0.5,  -0.5},
		{0.5,  -0.5,  -0.5},
		{-0.5,  -0.5,  0.5},

		{0.5,  -0.5,  -0.5},
		{0.5,  -0.5,  0.5},
		{-0.5,  -0.5,  0.5},
	};
	int vert_count = 36;*/


	mat4 model_matrix = gen_transformation_matrix(state->model_position, state->model_rotation, VEC3(1,1,1));
	mat4 camera_matrix = gen_inverse_transformation_matrix(state->camera_position, state->camera_rotation, VEC3(1,1,1));
	mat4 perspective_matrix = gen_perspective_matrix(3.141/2/2, (float)state->width/state->height, 1, 10);
	mat4 perspective_camera_model_matrix = m4_m4_mul(perspective_matrix, m4_m4_mul(camera_matrix, model_matrix));

	
	for(int i = 0; i < state->vert_count; i+=3) {

		vec2 screen_dimensions = VEC2(state->screen_texture->w-1, state->screen_texture->h-1);

		vec4 transformed_vertex1 = m4_v4_mul(perspective_camera_model_matrix,VEC4_V3(state->vert_data[i + 0], 1));
		vec4 transformed_vertex2 = m4_v4_mul(perspective_camera_model_matrix,VEC4_V3(state->vert_data[i + 1], 1));
		vec4 transformed_vertex3 = m4_v4_mul(perspective_camera_model_matrix,VEC4_V3(state->vert_data[i + 2], 1));


		 bool clip_a = false;
		 bool clip_b = false;

		 int clip_count = 0;
		
		 if(Z(transformed_vertex1) < -W(transformed_vertex1)) {
			clip_a = true;
			clip_count++;
		 }
		 if(Z(transformed_vertex2) < -W(transformed_vertex2)) {
			clip_b = true;
			clip_count++;

		 }
		 if(Z(transformed_vertex3) < -W(transformed_vertex3)) {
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
				clipped_positions[0] = transformed_vertex1;
				clipped_normals[0] = state->normal_data[i];
				clipped_coords[0] = state->coord_data[i];

				clipped_positions[1] = transformed_vertex2;
				clipped_normals[1] = state->normal_data[i + 1];
				clipped_coords[1] = state->coord_data[i + 1];

				clipped_positions[2] = transformed_vertex3;
				clipped_normals[2] = state->normal_data[i + 2];
				clipped_coords[2] = state->coord_data[i + 2];
				break;

			case 1:
				{
					tri_count = 2;
					// https://stackoverflow.com/questions/74911430/how-can-i-near-clip-vertices-in-homogenous-clip-space-w-xyz-w
					// https://www.youtube.com/watch?v=yyJ-hdISgnw
					vec4 src = clip_a? transformed_vertex1 : clip_b? transformed_vertex2 : transformed_vertex3;
					vec4 dst2 = clip_a? transformed_vertex2 : transformed_vertex1;
					vec4 dst1 = clip_a? transformed_vertex3 : clip_b? transformed_vertex3 : transformed_vertex2;

					vec2 src_coord = clip_a? state->coord_data[i + 0] : clip_b? state->coord_data[i + 1] : state->coord_data[i + 2];
					vec2 dst2_coord = clip_a? state->coord_data[i + 1] : state->coord_data[i + 0];
					vec2 dst1_coord = clip_a? state->coord_data[i + 2] : clip_b? state->coord_data[i + 2] : state->coord_data[i + 1];

					vec4 src_normal = clip_a? state->normal_data[i + 0] : clip_b? state->normal_data[i + 1] : state->normal_data[i + 2];
					vec4 dst2_normal = clip_a? state->normal_data[i + 1] : state->normal_data[i + 0];
					vec4 dst1_normal = clip_a? state->normal_data[i + 2] : clip_b? state->normal_data[i + 2] : state->normal_data[i + 1];

					float d1 = Z(src) - (-W(src));
					float d2 = Z(dst1) - (-W(dst1));

					float t1 = d1/(d1-d2);

					d2 = Z(dst2) - (-W(dst2));

					float t2 = d1/(d1-d2);

					clipped_positions[clip_b? 2 : 1] = src + (dst1-src) * t1;
					clipped_positions[clip_b? 1 : 2] = src + (dst2-src) * t2;
					clipped_positions[0] = dst2;

					clipped_positions[clip_b? 5 : 4] = dst2;
					clipped_positions[clip_b? 4 : 5] = dst1;
					clipped_positions[3] = src + (dst1-src) * t1;

					clipped_coords[clip_b? 2 : 1] = src_coord + (dst1_coord-src_coord) * t1;
					clipped_coords[clip_b? 1 : 2] = src_coord + (dst2_coord-src_coord) * t2;
					clipped_coords[0] = dst2_coord;

					clipped_coords[clip_b? 5 : 4] = dst2_coord;
					clipped_coords[clip_b? 4 : 5] = dst1_coord;
					clipped_coords[3] = src_coord + (dst1_coord-src_coord) * t1;

					clipped_normals[clip_b? 2 : 1] = src_normal + (dst1_normal-src_normal) * t1;
					clipped_normals[clip_b? 1 : 2] = src_normal + (dst2_normal-src_normal) * t2;
					clipped_normals[0] = dst2_normal;

					clipped_normals[clip_b? 5 : 4] = dst2_normal;
					clipped_normals[clip_b? 4 : 5] = dst1_normal;
					clipped_normals[3] = src_normal + (dst1_normal-src_normal) * t1;
				}
				break;

			case 2:
				{
					tri_count = 1;
					vec4 dst = clip_a? clip_b? transformed_vertex3 : transformed_vertex2 : transformed_vertex1;
					vec4 src1 = clip_a? transformed_vertex1 : clip_b? transformed_vertex2 : transformed_vertex3;
					vec4 src2 = clip_a? clip_b? transformed_vertex2 : transformed_vertex3 : clip_b? transformed_vertex3 : transformed_vertex1;

					vec2 dst_coord = clip_a? clip_b? state->coord_data[i + 2] : state->coord_data[i + 1] : state->coord_data[i + 0];
					vec2 src1_coord = clip_a? state->coord_data[i + 0] : clip_b? state->coord_data[i + 1] : state->coord_data[i + 2];
					vec2 src2_coord = clip_a? clip_b? state->coord_data[i + 1] : state->coord_data[i + 2] : clip_b? state->coord_data[i + 2] : state->coord_data[i + 0];

					vec4 dst_normal = clip_a? clip_b? state->normal_data[i + 2] : state->normal_data[i + 1] : state->normal_data[i + 0];
					vec4 src1_normal = clip_a? state->normal_data[i + 0] : clip_b? state->normal_data[i + 1] : state->normal_data[i + 2];
					vec4 src2_normal = clip_a? clip_b? state->normal_data[i + 1] : state->normal_data[i + 2] : clip_b? state->normal_data[i + 2] : state->normal_data[i + 0];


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
			default: continue;

		 }
		 


		for(int i = 0; i < tri_count * 3; ++i) {
			float pre_div_w = 1/W(clipped_positions[i]);
			clipped_positions[i] *= pre_div_w;
			W(clipped_positions[i]) = pre_div_w;
		}

		for(int i = 0; i < tri_count; ++i) {

			vec2 vertex1 = (XY(clipped_positions[0 + i * 3]) * 0.5 + 0.5) * screen_dimensions;
			vec2 vertex2 = (XY(clipped_positions[1 + i * 3]) * 0.5 + 0.5) * screen_dimensions;
			vec2 vertex3 = (XY(clipped_positions[2 + i * 3]) * 0.5 + 0.5) * screen_dimensions;

			// https://stackoverflow.com/questions/9120032/determine-winding-of-a-2d-triangles-after-triangulation
			vec3 cross = CROSS3(VEC3_V2(vertex2 - vertex1, 0), VEC3_V2(vertex3 - vertex2, 0));
			if(Z(cross) < 0) continue;


			vec2 min_coordinate = MAX2(VEC2(fmin(fmin(X(vertex1), X(vertex2)), X(vertex3)), fmin(fmin(Y(vertex1), Y(vertex2)), Y(vertex3))), VEC2(0,0));
			vec2 max_coordinate = MIN2(VEC2(fmax(fmax(X(vertex1), X(vertex2)), X(vertex3)), fmax(fmax(Y(vertex1), Y(vertex2)), Y(vertex3))), screen_dimensions);


			for(int y = Y(min_coordinate); y <= Y(max_coordinate); ++y) {
				for(int x = X(min_coordinate); x <= X(max_coordinate); ++x) {
					// https://stackoverflow.com/questions/24441631/how-exactly-does-opengl-do-perspectively-correct-linear-interpolation helped a bit with this
					// and https://www.youtube.com/watch?v=yyJ-hdISgnw
					// https://www.youtube.com/watch?v=yyJ-hdISgnw helped with the entire project actually
					tri_detection_data info = inside_tri(vertex1, vertex2, vertex3, VEC2(x,y));
					if(info.inside) {
						vec3 vertex_depths = VEC3(W(clipped_positions[0 + i * 3]), W(clipped_positions[1 + i * 3]), W(clipped_positions[2 + i * 3]));

						vec3 vertex_depths_z = VEC3(Z(clipped_positions[0 + i * 3]), Z(clipped_positions[1 + i * 3]), Z(clipped_positions[2 + i * 3]));

						float depth = DOT3(vertex_depths, info.weights);
						float z_depth = DOT3(vertex_depths_z, info.weights);
						if(z_depth < state->depth_buffer[y * state->width + x]) {


							vec2 coord = 
								clipped_coords[0 + i * 3] * vertex_depths[0] * X(info.weights) +
								clipped_coords[1 + i * 3] * vertex_depths[1] * Y(info.weights) +
								clipped_coords[2 + i * 3] * vertex_depths[2] * Z(info.weights);
							;
							vec3 normal =
								clipped_normals[0 + i * 3] * vertex_depths[0] * X(info.weights) +
								clipped_normals[0 + i * 3] * vertex_depths[1] * Y(info.weights) +
								clipped_normals[0 + i * 3] * vertex_depths[2] * Z(info.weights)
								;

							normal /= depth;
							coord /= depth;

							normal /= (float)MAG3(normal);
							normal = m4_v4_mul(model_matrix, VEC4_V3(normal, 0));


							float shading = DOT3(normal, VEC3(0, 1, 0)) * 0.5 + 0.5;
							int checker_index = ((int)(coord[0] * 100) + ((int)(coord[1] * 100) % 2)) % 2;
							int r = shading * checker_index * 255;
							int b = shading * checker_index * 255;
							int g = 0;
							pixels[y * pitch32 + x] = pack_color32(r, g, b, 255);
							state->depth_buffer[y * state->width + x] = z_depth;
						}
					}
				}
			}
		}
	}

	SDL_UnlockTexture(state->screen_texture);


	SDL_RenderTextureRotated(state->renderer, state->screen_texture, NULL, NULL, 0, NULL, SDL_FLIP_VERTICAL);
	SDL_RenderPresent(state->renderer);

	float frametime = (SDL_GetTicksNS() - start_time) / 1000000.;
	printf("\rframetime : %fms", frametime);
	fflush(stdout);

	if(frametime < 1000/60.) {
		SDL_Delay(1000/60. - frametime);
	}
	return SDL_APP_CONTINUE;
}
