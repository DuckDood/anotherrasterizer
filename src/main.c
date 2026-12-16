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

bool inside_tri(vec2 a, vec2 b, vec2 c, vec2 p) {
	float area_abp = tri_area(b, a, p);
	float area_bcp = tri_area(c, b, p);
	float area_cap = tri_area(a, c, p);

	return (area_abp >= 0) && (area_bcp >= 0) && (area_cap >= 0);
}


SDL_AppResult SDL_AppIterate(void *appstate) {
	struct progstate *state = appstate;

	SDL_RenderClear(state->renderer);
	uint32_t *pixels;
	int pitch;
	SDL_LockTexture(state->screen_texture, NULL, (void**)&pixels, &pitch);

	vec3 vert_data[] = { // cube
		// front face
		{-0.5, 0.5,  0.5},
		{-0.5, -0.5,  0.5},
		{0.5, -0.5,  0.5},
	};
	int vert_count;

	vec2 a = XY(vert_data[0]);
	vec2 b = XY(vert_data[1]);
	vec2 c = XY(vert_data[2]);

	int pitch32 = pitch / sizeof(uint32_t);
	for(int y = 0; y < state->screen_texture->h; ++y) {
		for(int x = 0; x < state->screen_texture->w; ++x) {
			vec2 position = VEC2((float)x / (state->screen_texture->w-1.), (float)(state->screen_texture->h - y - 1) / (state->screen_texture->h-1.)) * 2 - 1;
			pixels[y * pitch32 + x] = pack_color32(255 * inside_tri(a, b, c, position), 0, 0, 255);
		}
	}

	SDL_UnlockTexture(state->screen_texture);


	SDL_RenderTexture(state->renderer, state->screen_texture, NULL, NULL);
	SDL_RenderPresent(state->renderer);
	return SDL_APP_CONTINUE;
}
