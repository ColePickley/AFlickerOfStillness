#ifndef AFLICKEROFSTILLNESS_EVENT_HANDLING_H
#define AFLICKEROFSTILLNESS_EVENT_HANDLING_H
#include "screen_logic/screen_logic.h"

typedef struct {
    bool mouse_down;
    uint64_t mouse_down_time;
    uint64_t key_press_time;
    SDL_Keycode current_keycode;
}EventData;

void handleEvents(ScreenData* screen_data, SDL_Renderer* renderer, GameData** game_data, bool* program_running,
    EventData* event_data, UserData* user_data, SDL_Window* window);

#endif //AFLICKEROFSTILLNESS_EVENT_HANDLING_H
