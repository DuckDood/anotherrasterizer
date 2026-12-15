#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>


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


SDL_AppResult SDL_AppIterate(void *appstate) {
	struct progstate *state = appstate;

	SDL_RenderClear(state->renderer);
	uint32_t *pixels;
	int pitch;
	SDL_LockTexture(state->screen_texture, NULL, (void**)&pixels, &pitch);

	int pitch32 = pitch / sizeof(uint32_t);
	for(int i = 0; i < pitch32 * state->screen_texture->h; ++i) {
		pixels[i] = pack_color32(255 * ((i/8 + i / pitch32 / 8 % 2) % 2), 0, 255 * ((i/8 + i / pitch32 / 8 % 2) % 2), 255);
	}

	SDL_UnlockTexture(state->screen_texture);


	SDL_RenderTexture(state->renderer, state->screen_texture, NULL, NULL);
	SDL_RenderPresent(state->renderer);
	return SDL_APP_CONTINUE;
}
