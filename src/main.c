#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>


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

	float *depth_buffer;

	vec3 *vert_data;
	vec3 *normal_data;
	vec2 *coord_data;
	int vert_count;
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

	if(!SDL_CreateWindowAndRenderer("rasterizer", 800, 600, 0, &state->window, &state->renderer)) {
		fprintf(stderr, "Failed to create SDL3 window or renderer: %s\n", SDL_GetError());
		goto terminate;
	}

	state->screen_texture = SDL_CreateTexture(state->renderer, SDL_PIXELFORMAT_ABGR32, SDL_TEXTUREACCESS_STREAMING, 800, 600);
	if(state->screen_texture == NULL) {
		fprintf(stderr, "Failed to create screen_texture: %s\n", SDL_GetError());
		goto terminate;
	}

	state->model_position = VEC3(0, 0, -3);
	state->model_rotation = VEC3(0, 0, 0);

	parse_data info = load_obj_from_file("suzanne.obj");
	state->vert_data = info.positions;
	state->coord_data = info.texture_coordinates;
	state->normal_data = info.normals;
	state->vert_count = info.count;

	state->depth_buffer = malloc(sizeof(float) * 800 * 600);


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

	if(keyboard_state[SDL_SCANCODE_UP]) {
		Y(state->model_position) += 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_DOWN]) {
		Y(state->model_position) -= 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_RIGHT]) {
		X(state->model_position) += 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_LEFT]) {
		X(state->model_position) -= 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_COMMA]) {
		Z(state->model_position) += 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_PERIOD]) {
		Z(state->model_position) -= 0.1;
	}


	if(keyboard_state[SDL_SCANCODE_W]) {
		Y(state->model_rotation) += 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_S]) {
		Y(state->model_rotation) -= 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_D]) {
		X(state->model_rotation) += 0.1;
	}
	if(keyboard_state[SDL_SCANCODE_A]) {
		X(state->model_rotation) -= 0.1;
	}

	


	uint32_t *pixels;
	int pitch;
	SDL_LockTexture(state->screen_texture, NULL, (void**)&pixels, &pitch);
	int pitch32 = pitch / sizeof(uint32_t);
	for(int y = 0; y < state->screen_texture->h; ++y) {
		for(int x = 0; x < state->screen_texture->w; ++x) {
			pixels[y * pitch32 + x] = pack_color32(0, 0, 0, 255);
			state->depth_buffer[y * 800 + x] = INFINITY;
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


	mat4 rotation_matrix = gen_transformation_matrix(state->model_position, state->model_rotation, VEC3(1,1,1));
	mat4 perspective_matrix = gen_perspective_matrix(3.141/2/2, 800./600, 0.1, 10);
	for(int i = 0; i < state->vert_count; i+=3) {

		vec2 screen_dimensions = VEC2(state->screen_texture->w-1, state->screen_texture->h-1);

		vec4 transformed_vertex1 = m4_v4_mul(perspective_matrix, m4_v4_mul(rotation_matrix,VEC4_V3(state->vert_data[i + 0], 1)));
		vec4 transformed_vertex2 = m4_v4_mul(perspective_matrix, m4_v4_mul(rotation_matrix,VEC4_V3(state->vert_data[i + 1], 1)));
		vec4 transformed_vertex3 = m4_v4_mul(perspective_matrix, m4_v4_mul(rotation_matrix,VEC4_V3(state->vert_data[i + 2], 1)));



		W(transformed_vertex1) = 1/W(transformed_vertex1);
		W(transformed_vertex2) = 1/W(transformed_vertex2);
		W(transformed_vertex3) = 1/W(transformed_vertex3);

		float pre_div_w1 = W(transformed_vertex1);
		float pre_div_w2 = W(transformed_vertex2);
		float pre_div_w3 = W(transformed_vertex3);

		transformed_vertex1 *= W(transformed_vertex1);
		transformed_vertex2 *= W(transformed_vertex2);
		transformed_vertex3 *= W(transformed_vertex3);

		 W(transformed_vertex1) = pre_div_w1;
		 W(transformed_vertex2) = pre_div_w2;
		 W(transformed_vertex3) = pre_div_w3;



		float min_z = fmin(fmin(Z(transformed_vertex1), Z(transformed_vertex2)), Z(transformed_vertex3));
		float max_z = fmax(fmax(Z(transformed_vertex1), Z(transformed_vertex2)), Z(transformed_vertex3));
		if(min_z < -1 || max_z > 1) {
			continue;
		}



		vec2 vertex1 = (XY(transformed_vertex1) * 0.5 + 0.5) * screen_dimensions;
		vec2 vertex2 = (XY(transformed_vertex2) * 0.5 + 0.5) * screen_dimensions;
		vec2 vertex3 = (XY(transformed_vertex3) * 0.5 + 0.5) * screen_dimensions;

		vec2 min_coordinate = MAX2(VEC2(fmin(fmin(X(vertex1), X(vertex2)), X(vertex3)), fmin(fmin(Y(vertex1), Y(vertex2)), Y(vertex3))), VEC2(0,0));
		vec2 max_coordinate = MIN2(VEC2(fmax(fmax(X(vertex1), X(vertex2)), X(vertex3)), fmax(fmax(Y(vertex1), Y(vertex2)), Y(vertex3))), screen_dimensions);


		srand(i);
		float r = rand() / (double)RAND_MAX;
		//float r = i *;
		float g = rand() / (double)RAND_MAX;
		float b = rand() / (double)RAND_MAX;


		for(int y = Y(min_coordinate); y <= Y(max_coordinate); ++y) {
			for(int x = X(min_coordinate); x <= X(max_coordinate); ++x) {
				// https://stackoverflow.com/questions/24441631/how-exactly-does-opengl-do-perspectively-correct-linear-interpolation helped a bit with this
				// and https://www.youtube.com/watch?v=yyJ-hdISgnw
				// https://www.youtube.com/watch?v=yyJ-hdISgnw helped with the entire project actually
				tri_detection_data info = inside_tri(vertex1, vertex2, vertex3, VEC2(x,y));
				vec3 vertex_depths = VEC3(W(transformed_vertex1), W(transformed_vertex2), W(transformed_vertex3));

				vec3 vertex_depths_z = VEC3(Z(transformed_vertex1), Z(transformed_vertex2), Z(transformed_vertex3));

				float depth = DOT3(vertex_depths, info.weights);
				float z_depth = DOT3(vertex_depths_z, info.weights);


				vec2 coord = 
						state->coord_data[i + 0] * vertex_depths[0] * X(info.weights) +
						state->coord_data[i + 1] * vertex_depths[1] * Y(info.weights) +
						state->coord_data[i + 2] * vertex_depths[2] * Z(info.weights);
					;
				vec3 normal =
						state->normal_data[i + 0] * vertex_depths[0] * X(info.weights) +
						state->normal_data[i + 1] * vertex_depths[1] * Y(info.weights) +
						state->normal_data[i + 2] * vertex_depths[2] * Z(info.weights)
					;

				normal /= depth;
				coord /= depth;
				normal = normal * 0.5 + 0.5;

				if(z_depth < state->depth_buffer[y * 800 + x]) {
					if(info.inside) {
						//pixels[y * pitch32 + x] = pack_color32(r * 255 * info.weights[0], g * 255 * info.weights[1], b * 255 * info.weights[2], 255);
						//pixels[y * pitch32 + x] = pack_color32(r * 255, g * 255, b * 255, 255);
						//pixels[y * pitch32 + x] = pack_color32(normal[0] * 255, normal[1] * 255, normal[2] * 255, 255);
						switch(SDL_GetTicks() / 1000 % 2) {
						case 0:
							{
								int checker_index = ((int)(coord[0] * 10) + ((int)(coord[1] * 10) % 2)) % 2;
								int r = checker_index * 255;
								int b = checker_index * 255;
								int g = 0;
								pixels[y * pitch32 + x] = pack_color32(r, g, b, 255);
							}
							break;
						case 1:
							{
								pixels[y * pitch32 + x] = pack_color32(normal[0] * 255, normal[1] * 255, normal[2] * 255, 255);
							}
							break;
					}
						state->depth_buffer[y * 800 + x] = z_depth;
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
