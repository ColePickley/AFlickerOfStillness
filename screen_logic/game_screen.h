#ifndef AFLICKEROFSTILLNESS_GAME_SCREEN_H
#define AFLICKEROFSTILLNESS_GAME_SCREEN_H
#include <SDL3/SDL_render.h>

#include "../painting_logic/player_ui_painter.h"
#include "../painting_logic/checkpoint_painter.h"
#include "../program_data.h"
#include "../constants.h"

#define MAX_WALKING_VIEW_BOB 10.0f
#define MAX_SPRINTING_VIEW_BOB 20.0f
#define WALKING_VIEW_BOB_SPEED 0.06f
#define SPRINTING_VIEW_BOB_SPEED 0.15f

typedef struct {
    SDL_Color texture[TEXTURE_RESOLUTION][TEXTURE_RESOLUTION];
}ColorTexture;

typedef struct {
    bool bob_down;
    uint64_t last_paint_time;
    int num_map_textures;
    int num_entity_textures;
    float view_bob_state;
    SDL_Surface* map_surfaces[MAX_NUM_MAP_TEXTURES];
    SDL_Texture* map_textures[MAX_NUM_MAP_TEXTURES];
    ColorTexture* map_color_textures[MAX_NUM_MAP_TEXTURES];
    SDL_Surface* entity_surfaces[MAX_NUM_ENTITY_TEXTURES];
    SDL_Texture* entity_textures[MAX_NUM_ENTITY_TEXTURES];
    SDL_Surface* sky_surface;
    SDL_Texture* sky_texture;
    PlayerUIPainter* ui_painter;
    CheckpointPainter* checkpoint_painter;
}GameScreen;

bool initGameScreen(GameScreen** game_screen, GameData* game_data);

bool setGameScreenTextures(GameScreen* game_screen, SDL_Renderer* renderer);

void destroyGameScreen(GameScreen** game_screen);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Painting
 *----------------------------------------------------------------------------------------------------------------------
 */

ScreenChange paintGameScreen(GameScreen* game_screen, SDL_Renderer* renderer, GameData* game_data,
    const UserData* user_data);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event Handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void gameScreenMousePressed(const GameScreen* game_screen, SDL_FPoint mouse_pos, const GameData* game_data);

ScreenChange gameScreenMouseReleased(GameScreen* game_screen, SDL_FPoint mouse_pos, const GameData* game_data,
    SDL_Window* window);

void gameScreenMouseClicked(GameScreen* game_screen, SDL_FPoint mouse_pos, GameData* game_data);

void gameScreenMouseDragged(const GameScreen* game_screen, SDL_FPoint mouse_pos, const GameData* game_data,
    const UserData* user_data);

void gameScreenMouseMoved(GameScreen* game_screen, SDL_FPoint mouse_pos, const GameData* game_data,
    const UserData* user_data);

void gameScreenKeyPressed(SDL_Keycode keycode, const GameData* game_data);

void gameScreenKeyReleased(SDL_Keycode keycode, const GameData* game_data);

ScreenChange gameScreenKeyClicked(SDL_Keycode keycode, const GameData* game_data);

#endif //AFLICKEROFSTILLNESS_GAME_SCREEN_H
