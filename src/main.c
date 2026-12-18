#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>


#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_main.h>

#include <vector.h>

struct progstate {
	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Texture *screen_texture;

	vec3 model_position;
	vec3 model_rotation;

	float *depth_buffer;

	vec3 *vert_data;
	int vert_count;
};

vec3 * load_obj_from_file(const char *filename, int *count);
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

	state->vert_data = load_obj_from_file("suzanne.obj", &state->vert_count);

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

vec2 perpendicular(vec2 v) {
	return VEC2(v[1], -v[0]);
}

float tri_area(vec2 a, vec2 b, vec2 c) {
	return DOT2(perpendicular(b-a), c-a) * 0.5;
}

typedef struct {
	bool inside;
	vec3 weights;
} tri_detection_data;

tri_detection_data inside_tri(vec2 a, vec2 b, vec2 c, vec2 p) {
	float area_abp = tri_area(b, a, p);
	float area_bcp = tri_area(c, b, p);
	float area_cap = tri_area(a, c, p);

	float total_area_inv = 1/(area_abp + area_bcp + area_cap);

	tri_detection_data info;

	X(info.weights) = area_bcp * total_area_inv;
	Y(info.weights) = area_cap * total_area_inv;
	Z(info.weights) = area_abp * total_area_inv;

	info.inside = (area_abp >= 0) && (area_bcp >= 0) && (area_cap >= 0);
	return info;
}

vec3 * load_obj(char *data, int *count) {
	int positions_max = 64; // arbitrary
	int positions_count = 0;
	vec3 *positions = malloc(positions_max * sizeof(vec3)); // wasted bytes :(

	int vertex_max = 64;
	int vertex_count = 0;
	vec3 *vertices = malloc(vertex_max * sizeof(vec3));

	char *line = strtok(data, " \n");
	int line_nr = 1;
	int since_v = 10;
	while(line != NULL) {
		if(!strcmp(line, "v")) {
			positions[positions_count][0] = strtod(strtok(NULL, " \n"), NULL);
			positions[positions_count][1] = strtod(strtok(NULL, " \n"), NULL);
			positions[positions_count][2] = strtod(strtok(NULL, " \n"), NULL);
			positions_count++;
			if(positions_count >= positions_max) {
				positions_max *= 2;
				positions = realloc(positions, positions_max * sizeof(vec3));
			}
		} else if(!strcmp(line, "f")) {
			line = strtok(NULL, "\n");
			int index = 0;
			int pos = 0; 
			int count = 0;
			while(true) {
				int positions_index = strtol(line + index, NULL, 10) - 1;
				if(count < 3) {
					vertices[vertex_count++] = positions[positions_index];
					if(vertex_count >= vertex_max) {
						vertex_max *= 2;
						vertices = realloc(vertices, vertex_max * sizeof(vec3));
					}
				} else {
					if(vertex_count+4 >= vertex_max) {
						vertex_max *= 2;
						vertices = realloc(vertices, vertex_max * sizeof(vec3));
					}
					int temp_v_count = vertex_count;
					vertices[vertex_count++] = positions[positions_index];
					vertices[vertex_count++] = vertices[temp_v_count-3];
					vertices[vertex_count++] = vertices[temp_v_count-1];

				}
				pos = strcspn(line + index, " ");
				if(pos == strlen(line + index)) {
					break;
				}
				index += pos + 1;
				count++;
			}
		

		}

		*count = vertex_count;
		line = strtok(NULL, " \n");
		line_nr++;
	}
	return vertices;
}

vec3 * load_obj_from_file(const char *filename, int *count) {
	FILE *obj_file = fopen(filename, "r");

	fseek(obj_file, 0, SEEK_END);
	int file_size = ftell(obj_file);
	fseek(obj_file, 0, SEEK_SET);

	char *buffer = malloc(file_size * sizeof(char));

	fread(buffer, 1, file_size, obj_file);

	vec3 *data = load_obj(buffer, count);
	free(buffer);

	return data;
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
			state->depth_buffer[y * 600 + x] = INFINITY;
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


		transformed_vertex1 /= W(transformed_vertex1);
		transformed_vertex2 /= W(transformed_vertex2);
		transformed_vertex3 /= W(transformed_vertex3);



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
				tri_detection_data info = inside_tri(vertex1, vertex2, vertex3, VEC2(x,y));
				vec3 vertex_depths = VEC3(Z(transformed_vertex1), Z(transformed_vertex2), Z(transformed_vertex3));
				float depth = DOT3(vertex_depths, info.weights);
				if(depth < state->depth_buffer[y * 600 + x]) {
					if(info.inside) {
						pixels[y * pitch32 + x] = pack_color32(r * 255 * info.weights[0], g * 255 * info.weights[1], b * 255 * info.weights[2], 255);
						state->depth_buffer[y * 600 + x] = depth;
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
