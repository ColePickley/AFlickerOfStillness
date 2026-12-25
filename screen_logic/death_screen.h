#ifndef AFLICKEROFSTILLNESS_DEATH_SCREEN_H
#define AFLICKEROFSTILLNESS_DEATH_SCREEN_H
#include "../painting_logic/button.h"
#include "../program_data.h"

typedef struct {
    bool do_entrance_animation;
    Label* game_over_label;
    Button* last_checkpoint_button;
    Button* restart_level_button;
    Button* settings_button;
    Button* exit_button;
    uint64_t last_paint_time;
    double screen_alpha;
    float animation_speed;
    SDL_Surface* background_surface;
    SDL_Texture* background_texture;
    SDL_Renderer* background_renderer;
    SDL_FPoint last_points_1[4];
    SDL_FPoint last_points_2[4];
}DeathScreen;

bool initDeathScreen(DeathScreen** death_screen);

bool setDeathScreenTextures(DeathScreen* death_screen, SDL_Renderer* renderer);

void destroyDeathScreen(DeathScreen** death_screen);

ScreenChange paintDeathScreen(DeathScreen* death_screen, SDL_Renderer* renderer, bool* do_exit_animation);

void doPrimaryAnimation(DeathScreen* death_screen);

void doExitAnimation(DeathScreen* death_screen);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void deathScreenMousePressed(const DeathScreen* death_screen, SDL_FPoint mouse_pos);

ScreenChange deathScreenMouseReleased(const DeathScreen* death_screen, SDL_FPoint mouse_pos, GameData** game_data,
    bool* program_running);

void deathScreenMouseDragged(const DeathScreen* death_screen, SDL_FPoint mouse_pos);

void deathScreenMouseMoved(const DeathScreen* death_screen, SDL_FPoint mouse_pos);

#endif //AFLICKEROFSTILLNESS_DEATH_SCREEN_H
