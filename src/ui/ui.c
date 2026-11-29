#include "../../headers/ui.h"
#include "../../headers/debugmalloc.h"

UI_ACTIONS ui_handle_event(SDL_Event *event) {
    switch (event->key.key) {
        case SDLK_ESCAPE:
            return UI_ACTION_QUIT;
        case SDLK_SPACE:
            return UI_ACTION_PAUSE;
        case SDLK_UP:
            return UI_ACTION_INCREASE;
        case SDLK_DOWN:
            return UI_ACTION_DECREASE;
        case SDLK_LEFT:
            return UI_ACTION_SOURCE_PREVIOUS;
        case SDLK_RIGHT:
            return UI_ACTION_SOURCE_NEXT;
        case SDLK_W:
            return UI_ACTION_GRAPH2_INCREASE;
        case SDLK_S:
            return UI_ACTION_GRAPH2_DECREASE;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            return UI_ACTION_CONFIRM_DESIGN;
        case SDLK_1:
            return UI_ACTION_SHOW_DESIGN;
        case SDLK_2:
            return UI_ACTION_SHOW_TEST;
        case SDLK_3:
            return UI_ACTION_SHOW_STATISTICS;
        default:
            return UI_ACTION_NONE;
    }
    return UI_ACTION_NONE;
}
