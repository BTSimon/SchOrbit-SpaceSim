#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdbool.h>
#include <stdio.h>

#include "../../headers/event_handler.h"
#include "../../headers/graphics.h"
#include "../../headers/main.h"
#include "../../headers/ui.h"
#include "../../headers/window.h"
#include "../../headers/window_renderers.h"
#include "../../headers/debugmalloc.h"

/*

    SDL3 basics and framework are from 
    -   https://wiki.libsdl.org/SDL3/FrontPage
    -   https://wiki.libsdl.org/SDL3/Tutorials

*/

static const char *WINDOW_TITLE = "SchORBIT";
static const int WINDOW_WIDTH = 1000;
static const int WINDOW_HEIGHT = 600;
static const float FONT_SIZE = 15.0f;
static const char *FONT_RELATIVE_PATH = "assets/fonts/Roboto.ttf";

static SDL_Window *window;
static SDL_Renderer *renderer;
static TTF_Font *font;
static bool ttf_initialized;

AppStatus init_window(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        exit_window();
        return APP_STATUS_ERROR;
    }

    if (!SDL_CreateWindowAndRenderer(
            WINDOW_TITLE,
            WINDOW_WIDTH,
            WINDOW_HEIGHT,
            0,
            &window,
            &renderer)) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        exit_window();
        return APP_STATUS_ERROR;
    }

    if (!TTF_Init()) {
        SDL_Log("SDL_ttf initialization failed: %s", SDL_GetError());
        exit_window();
        return APP_STATUS_ERROR;
    }
    ttf_initialized = true;

    char font_path[4096];
    const char *executable_directory = SDL_GetBasePath();
    if (executable_directory == NULL) {
        SDL_Log("Could not locate the executable directory: %s", SDL_GetError());
        exit_window();
        return APP_STATUS_ERROR;
    }

    const int font_path_length = snprintf(
        font_path,
        sizeof(font_path),
        "%s%s",
        executable_directory,
        FONT_RELATIVE_PATH
    );
    if (font_path_length < 0 || font_path_length >= (int)sizeof(font_path)) {
        SDL_Log("Font path is too long");
        exit_window();
        return APP_STATUS_ERROR;
    }

    font = TTF_OpenFont(font_path, FONT_SIZE);
    if (font == NULL) {
        SDL_Log("Failed to load font '%s': %s", font_path, SDL_GetError());
        exit_window();
        return APP_STATUS_ERROR;
    }

    return APP_STATUS_OK;
}

void exit_window(void) {
    if (font != NULL) {
        TTF_CloseFont(font);
        font = NULL;
    }
    if (ttf_initialized) {
        TTF_Quit();
        ttf_initialized = false;
    }
    if (renderer != NULL) {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }
    if (window != NULL) {
        SDL_DestroyWindow(window);
        window = NULL;
    }

    exit_statistics_window();
    SDL_Quit();
}

void render_loop(void) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            quit_game();
            return;
        }

        if (event.type == SDL_EVENT_KEY_DOWN) {
            UI_ACTIONS action = ui_handle_event(&event);
            event_handler(action);
        }
    }

    render_frame(renderer, font);
}
