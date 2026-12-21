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

typedef struct {
	mat4 matrix;
	mat4 normal_matrix;
	vec3 *vertex_data;
	vec3 *normal_data;
	vec2 *uv_data;

	int vertex_count;
} model;

struct progstate {
	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Texture *screen_texture;

	vec3 model_position;
	vec3 model_rotation;

	vec3 camera_position;
	vec3 camera_rotation;

	float *depth_buffer;

	model monkey;

	model cube;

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

	state->width = 200;
	state->height = 150;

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

	parse_data info = load_obj_from_file("suzanne.obj");
	state->monkey.vertex_data = info.positions;
	state->monkey.uv_data = info.texture_coordinates;
	state->monkey.normal_data = info.normals;
	state->monkey.vertex_count = info.count;

	info = load_obj_from_file("cube.obj");
	state->cube.vertex_data = info.positions;
	state->cube.uv_data = info.texture_coordinates;
	state->cube.normal_data = info.normals;
	state->cube.vertex_count = info.count;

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
				if(X(state->camera_rotation) > 3.141/2) {
					X(state->camera_rotation) = 3.141/2;
				}
				if(X(state->camera_rotation) < -3.141/2) {
					X(state->camera_rotation) = -3.141/2;
				}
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

static uint32_t pack_color32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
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
	Y(state->model_rotation) += 0.01;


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



	mat4 monkey_matrix = gen_transformation_matrix(state->model_position, state->model_rotation, VEC3(1,1,1));
	mat4 cube_matrix = gen_transformation_matrix(VEC3(0, -2, 0), VEC3(0,0,0), VEC3(10,1,10));
	mat4 camera_matrix = gen_inverse_transformation_matrix(state->camera_position, state->camera_rotation, VEC3(1,1,1));
	mat4 perspective_matrix = gen_perspective_matrix(3.141/2/2, (float)state->width/state->height, 1, 10);
	mat4 perspective_camera_monkey_matrix = m4_m4_mul(perspective_matrix, m4_m4_mul(camera_matrix, monkey_matrix));
	mat4 perspective_camera_cube_matrix = m4_m4_mul(perspective_matrix, m4_m4_mul(camera_matrix, cube_matrix));

	
	vec2 screen_dimensions = VEC2(state->screen_texture->w-1, state->screen_texture->h-1);
	for(int i = 0; i < state->monkey.vertex_count; i+=3) {

		vertex a, b, c;
		a.position = VEC4_V3(state->monkey.vertex_data[0 + i], 1);
		b.position = VEC4_V3(state->monkey.vertex_data[1 + i], 1);
		c.position = VEC4_V3(state->monkey.vertex_data[2 + i], 1);

		a.normal = state->monkey.normal_data[0 + i];
		b.normal = state->monkey.normal_data[1 + i];
		c.normal = state->monkey.normal_data[2 + i];

		a.uv = state->monkey.uv_data[0 + i];
		b.uv = state->monkey.uv_data[1 + i];
		c.uv = state->monkey.uv_data[2 + i];
		draw_triangle(a, b, c, perspective_camera_monkey_matrix, monkey_matrix, screen_dimensions, state->depth_buffer, state->width * sizeof(float), pixels, pitch, 1);
	}

	for(int i = 0; i < state->cube.vertex_count; i+=3) {

		vertex a, b, c;
		a.position = VEC4_V3(state->cube.vertex_data[0 + i], 1);
		b.position = VEC4_V3(state->cube.vertex_data[1 + i], 1);
		c.position = VEC4_V3(state->cube.vertex_data[2 + i], 1);

		a.normal = state->cube.normal_data[0 + i];
		b.normal = state->cube.normal_data[1 + i];
		c.normal = state->cube.normal_data[2 + i];

		a.uv = state->cube.uv_data[0 + i];
		b.uv = state->cube.uv_data[1 + i];
		c.uv = state->cube.uv_data[2 + i];
		draw_triangle(a, b, c, perspective_camera_cube_matrix, cube_matrix, screen_dimensions, state->depth_buffer, state->width * sizeof(float), pixels, pitch, 0);
	}

	SDL_UnlockTexture(state->screen_texture);


	SDL_RenderTextureRotated(state->renderer, state->screen_texture, NULL, NULL, 0, NULL, SDL_FLIP_VERTICAL);
	SDL_RenderPresent(state->renderer);

	float frametime = (SDL_GetTicksNS() - start_time) / 1000000.;
	//printf("\rframetime : %fms", frametime);
	//fflush(stdout);

	if(frametime < 1000/30.) {
		SDL_Delay(1000/30. - frametime);
	}
	return SDL_APP_CONTINUE;
}
