#include "game_screen.h"

#include <math.h>
#include <stdlib.h>
#include <SDL3_image/SDL_image.h>

#include "../weapon.h"
#include "../constants.h"
#include "../functions.h"
#include "../program_data.h"
#include "../ray_calculator.h"

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Painting Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static void drawSky(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data);

static void setViewBobState(GameScreen* game_screen, const Player* player);

static void drawCeilingLine(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data,
    int vert_res, int ray_num, int start_y, double angle, double pre_adjustment);

static void drawFloorLine(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data,
    int vert_res, int ray_num, float line_length, int start_y, double angle, double pre_adjustment);

static void drawWallLine(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data,
    double angle, Ray ray, float line_length, int x, int y);

static void drawEntities(const GameScreen* game_screen, SDL_Renderer* renderer, GameData* game_data);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Helper Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static void setSurfacePixelColor(const SDL_Surface* surface, int x, int y, SDL_Color* out_color);

static void setEntityVectors(const GameData* game_data);

static void quickSortEntities(Entity* entities[MAX_NUM_ENTITIES], int low, int high);

static double getEntityAngle(Entity* entity, double player_vect_x, double player_vect_y);

static int getTextureSide(double angle, Ray ray);

static SDL_Texture* getWallTexture(const GameScreen* game_screen, const GameData* game_data, double angle, Ray ray,
    int side);

static int getWallTextureIndexX(const GameData* game_data, double angle, Ray ray);

static int getWallTextureIndexY(const GameData* game_data, double angle, Ray ray);

static int getFloorX(const GameData* game_data, double angle, double post_adjustment);

static int getFloorY(const GameData* game_data, double angle, double post_adjustment);

static double getRayAngle(double ray_degree, double player_rotation);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Surface Loading Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

// returns the number of map surfaces
static int setMapSurfaces(GameScreen* game_screen);

static void setMapColorTextures(const GameScreen* game_screen);

// returns the number of entity surfaces
static int setEntitySurfaces(GameScreen* game_screen);

static bool setSkySurface(GameScreen* game_screen, int sky_texture_index);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initGameScreen(GameScreen** game_screen, GameData* game_data) {
    if (game_screen == NULL) {
        SDL_Log("Failed to initialize GameScreen: GameScreen is NULL");
        return false;
    }

    *game_screen = malloc(sizeof(GameScreen));
    if (*game_screen == NULL) {
        SDL_Log("Failed to allocate GameScreen");
        SDL_Log("Failed to initialize GameScreen");
        return false;
    }

    for (int i = 0; i < MAX_NUM_MAP_TEXTURES; i++) {
        (*game_screen)->map_surfaces[i] = NULL;
        (*game_screen)->map_textures[i] = NULL;
        (*game_screen)->map_color_textures[i] = NULL;
    }
    for (int i = 0; i < MAX_NUM_ENTITY_TEXTURES; i++) {
        (*game_screen)->entity_surfaces[i] = NULL;
        (*game_screen)->entity_textures[i] = NULL;
    }
    (*game_screen)->sky_surface = NULL;
    (*game_screen)->sky_texture = NULL;

    (*game_screen)->ui_painter = NULL;
    (*game_screen)->checkpoint_painter = NULL;

    const SDL_Color default_color = {.r = 0, .g = 0, .b = 0, .a = 255};
    for (int i = 0; i < MAX_NUM_MAP_TEXTURES; i++) {
        (*game_screen)->map_color_textures[i] = malloc(sizeof(ColorTexture));
        if ((*game_screen)->map_color_textures[i] == NULL) {
            SDL_Log("Failed to allocate ColorTexture");
            SDL_Log("Failed to initialize GameScreen");
            destroyGameScreen(game_screen);
            return false;
        }
        for (int x = 0; x < TEXTURE_RESOLUTION; x++) {
            for (int y = 0; y < TEXTURE_RESOLUTION; y++) {
                (*game_screen)->map_color_textures[i]->texture[x][y] = default_color;
            }
        }
    }

    if (!initPlayerUIPainter(&(*game_screen)->ui_painter, game_data)) {
        SDL_Log("Failed to initialize GameScreen");
        destroyGameScreen(game_screen);
        return false;
    }
    if (!initCheckpointPainter(&(*game_screen)->checkpoint_painter)) {
        SDL_Log("Failed to initialize GameScreen");
        destroyGameScreen(game_screen);
        return false;
    }

    (*game_screen)->num_map_textures = setMapSurfaces(*game_screen);
    if ((*game_screen)->num_map_textures == 0) {
        SDL_Log("Failed to initialize GameScreen");
        destroyGameScreen(game_screen);
        return false;
    }
    setMapColorTextures(*game_screen);
    (*game_screen)->num_entity_textures = setEntitySurfaces(*game_screen);
    if ((*game_screen)->num_entity_textures == 0) {
        SDL_Log("Failed to initialize Game Screen");
        destroyGameScreen(game_screen);
        return false;
    }
    if (!setSkySurface(*game_screen, game_data->sky_texture_index)) {
        SDL_Log("Failed to initialize Game Screen");
        destroyGameScreen(game_screen);
        return false;
    }

    (*game_screen)->bob_down = false;
    (*game_screen)->last_paint_time = 0;
    (*game_screen)->view_bob_state = MAX_WALKING_VIEW_BOB / 2.0f;

    return true;
}

bool setGameScreenTextures(GameScreen* game_screen, SDL_Renderer* renderer) {
    // set map textures
    for (int i = 0; i < game_screen->num_map_textures; i++) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, game_screen->map_surfaces[i]);
        if (!texture) {
            SDL_Log("Failed to create texture: %s", SDL_GetError());
            for (int j = 0; j < i; j++) {
                SDL_DestroyTexture(game_screen->map_textures[j]);
                game_screen->map_textures[j] = NULL;
            }
            for (int j = i; j < game_screen->num_map_textures; j++) {
                SDL_DestroySurface(game_screen->map_surfaces[j]);
                game_screen->map_surfaces[j] = NULL;
            }
            return false;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        game_screen->map_textures[i] = texture;
        SDL_DestroySurface(game_screen->map_surfaces[i]);
        game_screen->map_surfaces[i] = NULL;
    }
    // set entity textures
    for (int i = 0; i < game_screen->num_entity_textures; i++) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, game_screen->entity_surfaces[i]);
        if (!texture) {
            SDL_Log("Failed to create texture: %s", SDL_GetError());
            for (int j = 0; j < i; j++) {
                SDL_DestroyTexture(game_screen->entity_textures[j]);
                game_screen->entity_textures[j] = NULL;
            }
            for (int j = i; j < game_screen->num_entity_textures; j++) {
                SDL_DestroySurface(game_screen->entity_surfaces[j]);
                game_screen->entity_surfaces[j] = NULL;
            }
            return false;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        game_screen->entity_textures[i] = texture;
        SDL_DestroySurface(game_screen->entity_surfaces[i]);
        game_screen->entity_surfaces[i] = NULL;
    }
    // set sky surface
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, game_screen->sky_surface);
    if (!texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroySurface(game_screen->sky_surface);
        game_screen->sky_surface = NULL;
        return false;
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_DestroySurface(game_screen->sky_surface);
    game_screen->sky_surface = NULL;
    game_screen->sky_texture = texture;
    // set player UI painter textures
    if (!setPlayerUIPainterTextures(game_screen->ui_painter, renderer)) {
        SDL_Log("Failed to set player UI painter textures\n");
        return false;
    }
    return true;
}

void destroyGameScreen(GameScreen** game_screen) {
    if (game_screen == NULL || *game_screen == NULL) return;
    for (int i = 0; i < MAX_NUM_MAP_TEXTURES; i++) {
        if ((*game_screen)->map_textures[i] != NULL) {
            SDL_DestroyTexture((*game_screen)->map_textures[i]);
            (*game_screen)->map_textures[i] = NULL;
        }
        if ((*game_screen)->map_surfaces[i] != NULL) {
            SDL_DestroySurface((*game_screen)->map_surfaces[i]);
            (*game_screen)->map_surfaces[i] = NULL;
        }
        if ((*game_screen)->map_color_textures[i] != NULL) {
            free((*game_screen)->map_color_textures[i]);
            (*game_screen)->map_color_textures[i] = NULL;
        }
    }
    for (int i = 0; i < MAX_NUM_ENTITY_TEXTURES; i++) {
        if ((*game_screen)->entity_textures[i] != NULL) {
            SDL_DestroyTexture((*game_screen)->entity_textures[i]);
            (*game_screen)->entity_textures[i] = NULL;
        }
        if ((*game_screen)->entity_surfaces[i] != NULL) {
            SDL_DestroySurface((*game_screen)->entity_surfaces[i]);
            (*game_screen)->entity_surfaces[i] = NULL;
        }
    }
    if ((*game_screen)->sky_texture != NULL) {
        SDL_DestroyTexture((*game_screen)->sky_texture);
        (*game_screen)->sky_texture = NULL;
    }
    if ((*game_screen)->sky_surface != NULL) {
        SDL_DestroySurface((*game_screen)->sky_surface);
        (*game_screen)->sky_surface = NULL;
    }
    destroyPlayerUIPainter(&(*game_screen)->ui_painter);
    destroyCheckpointPainter(&(*game_screen)->checkpoint_painter);
    free(*game_screen);
    *game_screen = NULL;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Painting
 *----------------------------------------------------------------------------------------------------------------------
 */

ScreenChange paintGameScreen(GameScreen* game_screen, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data) {
    drawSky(game_screen, renderer, game_data);
    setPlayerRays(game_data->player, game_data->num_map_rows, game_data->num_map_cols, game_data->map_grid);
    setViewBobState(game_screen, game_data->player);
    for (int i = 0; i < NUM_RAYS; i++) {
        const double ray_length = game_data->player->rays[i].length;
        const double ray_degree = toRadians(game_data->player->rays[i].degree);
        const double adjusted_ray_length = max(0.0001, ray_length * cos(ray_degree));
        const float line_length = GRID_SIZE * WINDOW_HEIGHT / adjusted_ray_length;

        int y = (WINDOW_HEIGHT - (int) line_length) / 2;
        const int x = i * LINE_WIDTH;
        const double angle = getRayAngle(game_data->player->rays[i].degree, game_data->player->rotation);
        const double pre_adjustment = (double) WINDOW_HEIGHT / 2.0 * (double) GRID_SIZE /
            cos(toRadians(game_data->player->rays[i].degree));
        int vert_res = LINE_WIDTH;
        if (user_data->graphics_quality == GRAPHICS_QUALITY_MEDIUM) {
            vert_res = LINE_WIDTH / 2;
        } else if (user_data->graphics_quality == GRAPHICS_QUALITY_HIGH) {
            vert_res = 1;
        }
        drawCeilingLine(game_screen, renderer, game_data, vert_res, i, y, angle, pre_adjustment);
        drawFloorLine(game_screen, renderer, game_data, vert_res, i, line_length, y, angle, pre_adjustment);
        drawWallLine(game_screen, renderer, game_data, angle, game_data->player->rays[i], line_length, x, y);
    }
    drawEntities(game_screen, renderer, game_data);
    paintPlayerUI(game_screen->ui_painter, renderer, game_data->player, game_screen->entity_textures);
    if (game_data->player->checkpoint_active) {
        paintCheckpoint(game_screen->checkpoint_painter, renderer, game_data->current_checkpoint);
    }
    return NO_CHANGE;
}

static void drawSky(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data) {
    const SDL_FRect dst_rect1 = {
        .x = (float) game_data->player->rotation * -24.0f,
        .y = 0.0f,
        .w = WINDOW_WIDTH * LINE_WIDTH,
        .h = WINDOW_HEIGHT / 2.0f
    };
    SDL_RenderTexture(renderer, game_screen->sky_texture, NULL, &dst_rect1);
    const SDL_FRect dst_rect2 = {
        .x = (float) game_data->player->rotation * -24.0f + WINDOW_WIDTH * LINE_WIDTH,
        .y = 0.0f,
        .w = WINDOW_WIDTH * LINE_WIDTH,
        .h = WINDOW_HEIGHT / 2.0f
    };
    SDL_RenderTexture(renderer, game_screen->sky_texture, NULL, &dst_rect2);
}

static void setViewBobState(GameScreen* game_screen, const Player* player) {
    if (game_screen->last_paint_time == 0) {
        game_screen->last_paint_time = SDL_GetTicks();
    }
    const bool is_moving = fabs(player->x_velocity) >= 0.5 || fabs(player->y_velocity) >= 0.5;
    const uint64_t time_elapsed = SDL_GetTicks() - game_screen->last_paint_time;
    float view_bob_adjustment;
    if (!is_moving) {
        if (game_screen->view_bob_state <= 1.0f && game_screen->view_bob_state >= -1.0f) {
            game_screen->last_paint_time = SDL_GetTicks();
            return;
        }
        if (game_screen->view_bob_state > 0.0f) {
            view_bob_adjustment = -1.0f * min(2.0f, WALKING_VIEW_BOB_SPEED * (float) time_elapsed);
        } else {
            view_bob_adjustment = min(2.0f, WALKING_VIEW_BOB_SPEED * (float) time_elapsed);
        }
        if (game_screen->view_bob_state < 2.0f &&
                game_screen->view_bob_state > -2.0f) {
            game_screen->view_bob_state = 0.0f;
        }
    } else if (player->is_sprinting) {
        if (game_screen->bob_down) {
            view_bob_adjustment = -SPRINTING_VIEW_BOB_SPEED * (float) time_elapsed;
        } else {
            view_bob_adjustment = SPRINTING_VIEW_BOB_SPEED * (float) time_elapsed;
        }
    } else {
        if (game_screen->bob_down) {
            view_bob_adjustment = -WALKING_VIEW_BOB_SPEED * (float) time_elapsed;
        } else {
            view_bob_adjustment = WALKING_VIEW_BOB_SPEED * (float) time_elapsed;
        }
    }
    if (player->is_sprinting) {
        game_screen->view_bob_state = min(MAX_SPRINTING_VIEW_BOB,
            max(-MAX_SPRINTING_VIEW_BOB, game_screen->view_bob_state + view_bob_adjustment));
        if (game_screen->view_bob_state <= -MAX_SPRINTING_VIEW_BOB ||
                game_screen->view_bob_state >= MAX_SPRINTING_VIEW_BOB) {
            game_screen->bob_down = !game_screen->bob_down;
        }
    } else {
        game_screen->view_bob_state = min(MAX_WALKING_VIEW_BOB,
            max(-MAX_WALKING_VIEW_BOB, game_screen->view_bob_state + view_bob_adjustment));
        if (game_screen->view_bob_state <= -MAX_WALKING_VIEW_BOB ||
                game_screen->view_bob_state >= MAX_WALKING_VIEW_BOB) {
            game_screen->bob_down = !game_screen->bob_down;
        }
    }
    game_screen->last_paint_time = SDL_GetTicks();
}

static void drawCeilingLine(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data,
        const int vert_res, const int ray_num, const int start_y, const double angle, const double pre_adjustment) {
    for (int y = start_y; y >= -LINE_WIDTH - (int) MAX_SPRINTING_VIEW_BOB; y -= vert_res) {
        const double dy = (double) WINDOW_HEIGHT / 2.0 - (double) y;
        const double post_adjustment = pre_adjustment / dy;
        int ceiling_x = getFloorX(game_data, angle, post_adjustment);
        const int texture_x = max(0, ceiling_x % GRID_SIZE);
        ceiling_x = max(0, min(game_data->num_map_cols - 1, ceiling_x / GRID_SIZE));
        int ceiling_y = getFloorY(game_data, angle, post_adjustment);
        const int texture_y = max(0, ceiling_y % GRID_SIZE);
        ceiling_y = max(0, min(game_data->num_map_rows - 1, ceiling_y / GRID_SIZE));
        const int texture_index = game_data->texture_locations[ceiling_y][ceiling_x][4];
        if (texture_index <= 0 || texture_index >= MAX_NUM_MAP_TEXTURES ||
                game_screen->map_color_textures[texture_index] == NULL) {
            continue;
        }
        const SDL_Color color = game_screen->map_color_textures[texture_index]->texture[texture_x][texture_y];
        SDL_FRect rect = {
            .x = (float) (ray_num * LINE_WIDTH),
            .y = (float) y + game_screen->view_bob_state,
            .w = LINE_WIDTH,
            .h = (float) vert_res
        };
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &rect);
    }
}

static void drawFloorLine(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data,
        const int vert_res, const int ray_num, const float line_length, const int start_y, const double angle,
        const double pre_adjustment) {
    for (int y = start_y + (int) line_length; y < WINDOW_HEIGHT + (int) MAX_SPRINTING_VIEW_BOB; y += vert_res) {
        const double dy = y - WINDOW_HEIGHT / 2.0;
        const double post_adjustment = pre_adjustment / dy;
        int floor_x = getFloorX(game_data, angle, post_adjustment);
        const int texture_x = max(0, floor_x % GRID_SIZE);
        floor_x = max(0, min(game_data->num_map_cols - 1, floor_x / GRID_SIZE));
        int floor_y = getFloorY(game_data, angle, post_adjustment);
        const int texture_y = max(0, floor_y % GRID_SIZE);
        floor_y = max(0, min(game_data->num_map_rows - 1, floor_y / GRID_SIZE));
        const int texture_index = game_data->texture_locations[floor_y][floor_x][5];
        if (texture_index <= 0 || texture_index >= MAX_NUM_MAP_TEXTURES ||
                game_screen->map_color_textures[texture_index] == NULL) {
            continue;
        }
        const SDL_Color color = game_screen->map_color_textures[texture_index]->texture[texture_x][texture_y];
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_FRect rect = {
            .x = (float) (ray_num * LINE_WIDTH),
            .y = (float) y + game_screen->view_bob_state,
            .w = LINE_WIDTH,
            .h = (float) vert_res
        };
        SDL_RenderFillRect(renderer, &rect);
    }
}

static void drawWallLine(const GameScreen* game_screen, SDL_Renderer* renderer, const GameData* game_data,
        const double angle, const Ray ray, const float line_length, const int x, const int y) {
    // get texture
    const int side = getTextureSide(angle, ray);
    SDL_Texture* texture = getWallTexture(game_screen, game_data, angle, ray, side);
    float img_x;
    if (ray.vert_collision) {
        img_x = (float) round(GRID_SIZE - (int) ray.y % GRID_SIZE);
    } else {
        img_x = (float) round(GRID_SIZE - (int) ray.x % GRID_SIZE);
    }
    img_x = min(GRID_SIZE - 1, max(0, img_x));
    if (side <= 1) {
        img_x = GRID_SIZE - 1 - img_x;
    }
    const SDL_FRect src_rect = {.x = img_x, .y = 0, .w = 1, .h = TEXTURE_RESOLUTION};
    const SDL_FRect dst_rect = {
        .x = (float) x,
        .y = (float) y + game_screen->view_bob_state,
        .w = LINE_WIDTH,
        .h = line_length + LINE_WIDTH
    };
    SDL_RenderTexture(renderer, texture, &src_rect, &dst_rect);
}

static void drawEntities(const GameScreen* game_screen, SDL_Renderer* renderer, GameData* game_data) {
    setEntityVectors(game_data);
    quickSortEntities(game_data->entities, 0, game_data->num_entities - 1);
    const double player_vect_x = cos(toRadians(game_data->player->rotation - 90.0));
    const double player_vect_y = -1.0 * sin(toRadians(game_data->player->rotation - 90.0));
    for (int i = 0; i < game_data->num_entities; i++) {
        Entity* entity = game_data->entities[i];
        if (entity->vect_mag == 0) continue;
        const double angle = getEntityAngle(entity, player_vect_x, player_vect_y);
        const double adjusted_entity_vect_mag = entity->vect_mag * cos(toRadians(max(-30.0, min(30.0, angle))));
        if (adjusted_entity_vect_mag <= 0.0001) continue;

        const int entity_size = (int) round(entity->scale * WINDOW_HEIGHT / adjusted_entity_vect_mag);
        const int entity_height = (int) round(entity->height * 2 * WINDOW_HEIGHT / adjusted_entity_vect_mag);
        const int height_offset = (int) round((GRID_SIZE - entity->scale) * WINDOW_HEIGHT / adjusted_entity_vect_mag);
        const int entity_height_adjustment = entity_size - height_offset + entity_height;

        const int start_x = (int) ((angle + 30.0) * (double) LINE_WIDTH * 4.0 - (double) entity_size / 2.0);
        const int start_ray = start_x / LINE_WIDTH;
        const int end_ray = (start_x + entity_size) / LINE_WIDTH;
        for (int ray_num = max(0, start_ray); ray_num < min(NUM_RAYS, end_ray); ray_num++) {
            if (game_data->player->rays[ray_num].length < adjusted_entity_vect_mag) continue;
            float texture_x = (float) round((ray_num - start_ray) / ((end_ray - start_ray) / 64.0));
            texture_x = min(63, max(0, texture_x));
            const int start_y = (int) ((WINDOW_HEIGHT - entity_height_adjustment) / 2.0);
            if (WINDOW_WIDTH / 2 - 10 <= ray_num * LINE_WIDTH && ray_num * LINE_WIDTH <= WINDOW_WIDTH / 2 + 10) {
                entity->in_scope = true;
            }
            SDL_Texture* texture = game_screen->entity_textures[entity->texture_id];
            SDL_FRect src_rect = {
                .x = texture_x,
                .y = 0,
                .w = 1,
                .h = TEXTURE_RESOLUTION
            };
            SDL_FRect dst_rect = {
                .x = (float) (ray_num * LINE_WIDTH),
                .y = (float) start_y + LINE_WIDTH / 2.0f + game_screen->view_bob_state,
                .w = LINE_WIDTH,
                .h = (float) entity_size
            };
            SDL_RenderTexture(renderer, texture, &src_rect, &dst_rect);
        }
    }
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event processing
 *----------------------------------------------------------------------------------------------------------------------
 */

void gameScreenMousePressed(const GameScreen* game_screen, const SDL_FPoint mouse_pos, const GameData* game_data) {
    if (game_data->player->checkpoint_active) {
        checkpointMousePressed(game_screen->checkpoint_painter, mouse_pos, game_data->current_checkpoint);
        return;
    }
    if (!game_data->player->primary_selected) return;
    if (game_data->player->primary_weapon == NULL || game_data->player->primary_weapon->ammo_count == 0) return;
    if (game_data->player->primary_weapon->type != WEAPON_AUTOMATIC) return;
    game_data->player->attacking = true;
}

ScreenChange gameScreenMouseReleased(GameScreen* game_screen, const SDL_FPoint mouse_pos, const GameData* game_data,
        SDL_Window* window) {
    if (game_data->player->checkpoint_active) {
        checkpointMouseReleased(game_screen->checkpoint_painter, mouse_pos, game_data->current_checkpoint, game_data,
            window);
        return NO_CHANGE;
    }
    game_data->player->attacking = false;
    return NO_CHANGE;
}

void gameScreenMouseClicked(GameScreen* game_screen, SDL_FPoint mouse_pos, GameData* game_data) {
    if (game_data->player->checkpoint_active) return;
    if (game_data->player->primary_selected && (game_data->player->primary_weapon == NULL ||
        game_data->player->primary_weapon->ammo_count == 0)) return;
    if (!game_data->player->primary_selected && game_data->player->secondary_weapon == NULL) return;

    if (game_data->player->primary_selected && game_data->player->primary_weapon->type != WEAPON_AUTOMATIC) {
        Entity* entity = playerRangedAttack(game_data->player, &game_data->entities, game_data->num_entities);
        if (entity != NULL) {
            if (!addEntity(game_data, entity)) {
                destroyEntity(&entity);
            }
        }
        game_data->player->attacking = true;
    } else if (!game_data->player->primary_selected) {
        playerMeleeAttack(game_data->player, &game_data->entities, game_data->num_entities);
        game_data->player->attacking = true;
    }
}

void gameScreenMouseDragged(const GameScreen* game_screen, const SDL_FPoint mouse_pos, const GameData* game_data,
        const UserData* user_data) {
    if (game_data->player->checkpoint_active) {
        checkpointMouseDragged(game_screen->checkpoint_painter, mouse_pos);
    }
}

void gameScreenMouseMoved(GameScreen* game_screen, const SDL_FPoint mouse_pos, const GameData* game_data,
        const UserData* user_data) {
    if (!game_data->player->checkpoint_active) {
        rotatePlayer(game_data->player, user_data->sensitivity, mouse_pos.x);
    }
}

void gameScreenKeyPressed(const SDL_Keycode keycode, const GameData* game_data) {
    switch (keycode) {
        case SDLK_W:
            game_data->player->w_pressed = true;
            break;
        case SDLK_A:
            game_data->player->a_pressed = true;
            break;
        case SDLK_S:
            game_data->player->s_pressed = true;
            break;
        case SDLK_D:
            game_data->player->d_pressed = true;
            break;
        case SDLK_1:
            if (!game_data->player->reloading) {
                game_data->player->primary_selected = true;
            }
            break;
        case SDLK_2:
            if (!game_data->player->reloading) {
                game_data->player->primary_selected = false;
            }
            break;
        case SDLK_LSHIFT:
            if (game_data->player->sprint_time > 0)
                game_data->player->is_sprinting = true;
            break;
        default:
            break;
    }
}

void gameScreenKeyReleased(const SDL_Keycode keycode, const GameData* game_data) {
    switch (keycode) {
        case SDLK_W:
            game_data->player->w_pressed = false;
            break;
        case SDLK_A:
            game_data->player->a_pressed = false;
            break;
        case SDLK_S:
            game_data->player->s_pressed = false;
            break;
        case SDLK_D:
            game_data->player->d_pressed = false;
            break;
        case SDLK_LSHIFT:
            game_data->player->is_sprinting = false;
            break;
        default:
            break;
    }
}

ScreenChange gameScreenKeyClicked(const SDL_Keycode keycode, const GameData* game_data) {
    ScreenChange screen_change = NO_CHANGE;
    switch (keycode) {
        case SDLK_ESCAPE:
            screen_change = PAUSE_SCREEN;
            break;
        case SDLK_R:
            playerReload(game_data->player);
            break;
        case SDLK_TAB:
            game_data->player->primary_selected = !game_data->player->primary_selected;
            break;
        default:
            break;
    }
    return screen_change;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Helper Functions
 *----------------------------------------------------------------------------------------------------------------------
 */

static void setSurfacePixelColor(const SDL_Surface* surface, const int x, const int y, SDL_Color* out_color) {
    if (surface == NULL) {
        SDL_Log("Failed to set surface pixel color: surface is NULL");
        return;
    }
    if (out_color == NULL) {
        SDL_Log("Failed to set surface pixel color: out_color is NULL");
        return;
    }
    if (x < 0 || y < 0 || x >= surface->w || y >= surface->h) {
        SDL_Log("Failed to set surface pixel color: coordinates are invalid");
        return;
    }
    const Uint8* pixel_ptr = (const Uint8*) surface->pixels + y * surface->pitch + x * 4;
    const Uint32 pixel_value = *(const Uint32*) pixel_ptr;
    out_color->r = (pixel_value >> 24) & 0xFF;
    out_color->g = (pixel_value >> 16) & 0xFF;
    out_color->b = (pixel_value >> 8) & 0xFF;
    out_color->a = pixel_value & 0xFF;
}

static void setEntityVectors(const GameData* game_data) {
    for (int i = 0; i < game_data->num_entities; i++) {
        game_data->entities[i]->vect_x = game_data->entities[i]->x - game_data->player->x;
        game_data->entities[i]->vect_y = game_data->entities[i]->y - game_data->player->y;
        game_data->entities[i]->vect_mag = sqrt(pow(game_data->entities[i]->vect_x, 2) +
            pow(game_data->entities[i]->vect_y, 2));
        game_data->entities[i]->in_scope = false;
    }
}

static void quickSortEntities(Entity* entities[MAX_NUM_ENTITIES], const int low, const int high) {
    if (low < high) {
        const double pivot = entities[high]->vect_mag;
        int i = low - 1;
        for (int j = low; j < high; j++) {
            if (entities[j]->vect_mag >= pivot) {
                i++;
                Entity* temp = entities[i];
                entities[i] = entities[j];
                entities[j] = temp;
            }
        }
        Entity* temp = entities[i + 1];
        entities[i + 1] = entities[high];
        entities[high] = temp;
        const int pi = i + 1;
        quickSortEntities(entities, low, pi - 1);
        quickSortEntities(entities, pi + 1, high);
    }
}

static double getEntityAngle(Entity* entity, const double player_vect_x, const double player_vect_y) {
    const double dot_product = entity->vect_x * player_vect_x + entity->vect_y * player_vect_y;
    if (entity->vect_mag <= 0.0001) {
        entity->vect_mag = 0.1;
    }
    double cosine = dot_product / entity->vect_mag;
    cosine = max(-1.0, min(1.0, cosine));
    double angle = toDegrees(acos(cosine));
    const double determinant = entity->vect_x * player_vect_y - entity->vect_y * player_vect_x;
    if (determinant < 0)
        angle *= -1;
    return angle;
}

static int getTextureSide(const double angle, const Ray ray) {
    if (ray.vert_collision) {
        if (angle < 180) {
            return 3;
        }
        return 1;
    }
    if (angle < 90 || angle >= 270) {
        return 0;
    }
    return 2;
}

static SDL_Texture* getWallTexture(const GameScreen* game_screen, const GameData* game_data, const double angle,
        const Ray ray, const int side) {
    if (side < 0 || side > 5) return game_screen->map_textures[0];
    const int x = getWallTextureIndexX(game_data, angle, ray);
    const int y = getWallTextureIndexY(game_data, angle, ray);
    if (x < 0 || x >= game_data->num_map_cols || y < 0 || y >= game_data->num_map_rows ||
            game_data->texture_locations[y][x][side] < 0 ||
            game_data->texture_locations[y][x][side] >= game_screen->num_map_textures) {
        return game_screen->map_textures[0];
    }
    SDL_Texture* texture = game_screen->map_textures[game_data->texture_locations[y][x][side]];
    if (texture == NULL) return game_screen->map_textures[0];
    return texture;
}

static int getWallTextureIndexX(const GameData* game_data, const double angle, const Ray ray) {
    int ray_x = (int) ray.x;
    if (GRID_SIZE - fmod(ray.x, 64.0) < 0.00000001) {
        ray_x = (int) round(ray.x);
    }
    int x = ray_x / GRID_SIZE;
    if (angle >= 180 && ray.vert_collision) {
        x -= 1;
    }
    return max(0, min(game_data->num_map_cols - 1, x));
}

static int getWallTextureIndexY(const GameData* game_data, const double angle, const Ray ray) {
    int ray_y = (int) ray.y;
    if (GRID_SIZE - fmod(ray.y, 64.0) < 0.00000001) {
        ray_y = (int) round(ray.y);
    }
    int y = ray_y / GRID_SIZE;
    if (90.0 <= angle && angle < 270.0 && !ray.vert_collision) {
        y -= 1;
    }
    return max(0, min(game_data->num_map_rows - 1, y));
}

static int getFloorX(const GameData* game_data, const double angle, const double post_adjustment) {
    if (angle < 90) {
        return (int) (game_data->player->x + sin(toRadians(angle)) * post_adjustment);
    }
    if (angle < 180) {
        return (int) (game_data->player->x + cos(toRadians(angle - 90)) * post_adjustment);
    }
    if (angle < 270) {
        return (int) (game_data->player->x - sin(toRadians(angle - 180)) * post_adjustment);
    }
    return (int) (game_data->player->x - cos(toRadians(angle - 270)) * post_adjustment);
}

static int getFloorY(const GameData* game_data, const double angle, const double post_adjustment) {
    if (angle < 90) {
        return (int) (game_data->player->y + cos(toRadians(angle)) * post_adjustment);
    }
    if (angle < 180) {
        return (int) (game_data->player->y - sin(toRadians(angle - 90)) * post_adjustment);
    }
    if (angle < 270) {
        return (int) (game_data->player->y - cos(toRadians(angle - 180)) * post_adjustment);
    }
    return (int) (game_data->player->y + sin(toRadians(angle - 270)) * post_adjustment);
}

static double getRayAngle(const double ray_degree, const double player_rotation) {
    double angle = ray_degree + player_rotation;
    if (angle < 0.0) {
        angle += 360.0;
    } else if (angle >= 360.0) {
        angle -= 360.0;
    }
    return angle;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Surface Loading
 *----------------------------------------------------------------------------------------------------------------------
 */

static int setMapSurfaces(GameScreen* game_screen) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return 0;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/textures/surfaces/", base_path);
    int num_files = 0;
    char** files = SDL_GlobDirectory(target_dir, NULL, SDL_GLOB_CASEINSENSITIVE,
        &num_files);
    if (files == NULL) {
        SDL_Log("Failed to list directory: %s", SDL_GetError());
        return 0;
    }
    // store images
    for (int i = 0; i < num_files; i++) {
        char surface_index_str[3];
        SDL_snprintf(surface_index_str, sizeof(surface_index_str), "%.2s", files[i]);
        char* end_ptr;
        const long surface_index = strtol(surface_index_str, &end_ptr, 10);
        if (end_ptr == surface_index_str || *end_ptr != '\0' || surface_index < 0 ||
                surface_index >= min(num_files, MAX_NUM_MAP_TEXTURES)) {
            SDL_Log("Invalid texture index.\n");
            SDL_free(files);
            return 0;
        }
        // load image
        char full_file_path[1024];
        SDL_snprintf(full_file_path, sizeof(full_file_path), "%s%s", target_dir, files[i]);
        SDL_Surface* surface = IMG_Load(full_file_path);
        if (!surface) {
            SDL_Log("Failed to load image %s: %s", files[i], SDL_GetError());
            SDL_free(files);
            return 0;
        }
        // resize and format image
        SDL_Surface* resized_surface = SDL_ScaleSurface(surface, TEXTURE_RESOLUTION, TEXTURE_RESOLUTION,
            SDL_SCALEMODE_LINEAR);
        if (!resized_surface) {
            SDL_Log("Failed to scale surface: %s", SDL_GetError());
            SDL_DestroySurface(surface);
            SDL_free(files);
            return 0;
        }
        SDL_Surface* formatted_surface = SDL_ConvertSurface(resized_surface, SDL_PIXELFORMAT_RGBA8888);
        if (!formatted_surface) {
            SDL_Log("Failed to format surface: %s", SDL_GetError());
            SDL_DestroySurface(surface);
            SDL_DestroySurface(resized_surface);
            SDL_free(files);
            return 0;
        }
        // storing and destroying
        game_screen->map_surfaces[surface_index] = formatted_surface;
        SDL_DestroySurface(surface);
        SDL_DestroySurface(resized_surface);
    }
    SDL_free(files);
    return num_files;
}

static void setMapColorTextures(const GameScreen* game_screen) {
    for (int i = 0; i < game_screen->num_map_textures; i++) {
        for (int x = 0; x < TEXTURE_RESOLUTION; x++) {
            for (int y = 0; y < TEXTURE_RESOLUTION; y++) {
                SDL_Color* color = &game_screen->map_color_textures[i]->texture[x][y];
                setSurfacePixelColor(game_screen->map_surfaces[i], x, y, color);
            }
        }
    }
}

static int setEntitySurfaces(GameScreen* game_screen) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return 0;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/textures/entities/", base_path);
    int num_files = 0;
    char** files = SDL_GlobDirectory(target_dir, NULL, SDL_GLOB_CASEINSENSITIVE, &num_files);
    if (files == NULL) {
        SDL_Log("Failed to list directory: %s", SDL_GetError());
        return 0;
    }
    // store images
    for (int i = 0; i < num_files; i++) {
        char surface_index_str[3];
        SDL_snprintf(surface_index_str, sizeof(surface_index_str), "%.2s", files[i]);
        char* end_ptr;
        const long surface_index = strtol(surface_index_str, &end_ptr, 10);
        if (end_ptr == surface_index_str || *end_ptr != '\0' || surface_index < 0 ||
                surface_index >= min(num_files, MAX_NUM_ENTITY_TEXTURES)) {
            SDL_Log("Invalid texture index.\n");
            SDL_free(files);
            return 0;
        }
        // load image
        char full_file_path[1024];
        SDL_snprintf(full_file_path, sizeof(full_file_path), "%s%s", target_dir, files[i]);
        SDL_Surface* surface = IMG_Load(full_file_path);
        if (!surface) {
            SDL_Log("Failed to load image %s: %s", files[i], SDL_GetError());
            SDL_free(files);
            return 0;
        }
        // resize image
        SDL_Surface* resized_surface = SDL_ScaleSurface(surface, TEXTURE_RESOLUTION, TEXTURE_RESOLUTION,
            SDL_SCALEMODE_LINEAR);
        if (!resized_surface) {
            SDL_Log("Failed to scale surface: %s", SDL_GetError());
            SDL_DestroySurface(surface);
            SDL_free(files);
            return 0;
        }
        SDL_Surface* formatted_surface = SDL_ConvertSurface(resized_surface, SDL_PIXELFORMAT_RGBA8888);
        if (!formatted_surface) {
            SDL_Log("Failed to format surface: %s", SDL_GetError());
            SDL_DestroySurface(surface);
            SDL_DestroySurface(resized_surface);
            SDL_free(files);
            return 0;
        }
        // storing and destroying
        game_screen->entity_surfaces[surface_index] = formatted_surface;
        SDL_DestroySurface(surface);
        SDL_DestroySurface(resized_surface);
    }
    SDL_free(files);
    return num_files;
}

static bool setSkySurface(GameScreen* game_screen, const int sky_texture_index) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/textures/skies/", base_path);
    int num_files = 0;
    char** files = SDL_GlobDirectory(target_dir, NULL, SDL_GLOB_CASEINSENSITIVE, &num_files);
    if (files == NULL) {
        SDL_Log("Failed to list directory: %s", SDL_GetError());
        return false;
    }
    // find image
    char* file = NULL;
    for (int i = 0; i < num_files; i++) {
        char surface_index_str[3];
        SDL_snprintf(surface_index_str, sizeof(surface_index_str), "%.2s", files[i]);
        char* end_ptr;
        const long surface_index = strtol(surface_index_str, &end_ptr, 10);
        if (end_ptr == surface_index_str || *end_ptr != '\0') {
            SDL_Log("Failed to parse surface index.\n");
            SDL_free(files);
            return false;
        }
        if (surface_index == sky_texture_index) {
            file = files[i];
        }
    }
    if (file == NULL) {
        SDL_Log("Failed to find file: %s", SDL_GetError());
        SDL_free(files);
        return false;
    }
    // load image
    char full_file_path[1024];
    SDL_snprintf(full_file_path, sizeof(full_file_path), "%s%s", target_dir, file);
    SDL_Surface* surface = IMG_Load(full_file_path);
    if (!surface) {
        SDL_Log("Failed to load image %s: %s", file, SDL_GetError());
        SDL_free(files);
        return false;
    }
    // resize image
    SDL_Surface* resized_surface = SDL_ScaleSurface(surface, WINDOW_WIDTH * LINE_WIDTH, WINDOW_HEIGHT / 2,
        SDL_SCALEMODE_LINEAR);
    if (!resized_surface) {
        SDL_Log("Failed to scale surface: %s", SDL_GetError());
        SDL_DestroySurface(surface);
        SDL_free(files);
        return false;
    }
    SDL_Surface* formatted_surface = SDL_ConvertSurface(resized_surface, SDL_PIXELFORMAT_RGBA8888);
    if (!formatted_surface) {
        SDL_Log("Failed to format surface: %s", SDL_GetError());
        SDL_DestroySurface(surface);
        SDL_DestroySurface(resized_surface);
        SDL_free(files);
        return false;
    }
    // storing and destroying
    game_screen->sky_surface = formatted_surface;
    SDL_DestroySurface(surface);
    SDL_DestroySurface(resized_surface);
    SDL_free(files);
    return true;
}