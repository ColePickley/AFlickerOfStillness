#ifndef AFLICKEROFSTILLNESS_PAUSE_SCREEN_H
#define AFLICKEROFSTILLNESS_PAUSE_SCREEN_H
#include "../painting_logic/button.h"
#include "../program_data.h"

#define BACKGROUND_TEXTURE_WIDTH 482.0f
#define BACKGROUND_TEXTURE_HEIGHT 271.125f

typedef struct {
    SDL_Texture* background_textures[24];
    SDL_Texture* texture_set_1[12];
    SDL_Texture* texture_set_2[12];
}PauseScreenTextures;

typedef struct {
    SDL_Surface* background_surfaces[24];
    SDL_Surface* surface_set_1[12];
    SDL_Surface* surface_set_2[12];
}PauseScreenSurfaces;

typedef struct {
    bool do_entrance_animation;
    float animation_state;
    float animation_speed;
    uint64_t last_paint_time;
    PauseScreenTextures* textures;
    PauseScreenSurfaces* surfaces;
    Button* resume_button;
    Button* last_checkpoint_button;
    Button* restart_level_button;
    Button* settings_button;
    Button* exit_button;
}PauseScreen;

bool initPauseScreen(PauseScreen** pause_screen);

bool setPauseScreenTextures(const PauseScreen* pause_screen, SDL_Renderer* renderer);

void destroyPauseScreen(PauseScreen** pause_screen);

void shuffleBackgroundTextures(SDL_Texture* (*textures)[24]);

void shuffleTextureSet(SDL_Texture* (*textures)[12]);

ScreenChange paintPauseScreen(PauseScreen* pause_screen, SDL_Renderer* renderer, bool* do_exit_animation);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void pauseScreenMousePressed(const PauseScreen* pause_screen, SDL_FPoint mouse_pos);

ScreenChange pauseScreenMouseReleased(const PauseScreen* pause_screen, SDL_FPoint mouse_pos, GameData** game_data,
    bool* program_running);

void pauseScreenMouseDragged(const PauseScreen* pause_screen, SDL_FPoint mouse_pos);

void pauseScreenMouseMoved(const PauseScreen* pause_screen, SDL_FPoint mouse_pos);

#endif //AFLICKEROFSTILLNESS_PAUSE_SCREEN_H
