#include "player.h"

#include <stdlib.h>
#include <math.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_timer.h>
#include "functions.h"

typedef struct {
    int forward, left;
}Direction;

static void setPlayerVelocity(Player* player);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initKey(Key** key, const int entity_id, const int chunk) {
    if (key == NULL) return false;
    *key = malloc(sizeof(Key));
    if (*key == NULL) {
        SDL_Log("Failed to allocate key.");
        return false;
    }
    (*key)->entity_id = entity_id;
    (*key)->chunk = chunk;
    return true;
}

void destroyKey(Key** key) {
    if (key == NULL || *key == NULL) return;
    free(*key);
    *key = NULL;
}

bool initPlayer(Player** player) {
    if (player == NULL) return false;
    *player = malloc(sizeof(Player));
    if (*player == NULL) {
        SDL_Log("Failed to allocate player.");
        return false;
    }
    (*player)->w_pressed = false;
    (*player)->a_pressed = false;
    (*player)->s_pressed = false;
    (*player)->d_pressed = false;
    (*player)->is_sprinting = false;
    (*player)->primary_selected = true;
    (*player)->attacking = false;
    (*player)->reloading = false;
    (*player)->pickup_enabled = true;
    (*player)->checkpoint_active = false;
    (*player)->force_checkpoint_inactive = false;
    (*player)->block_next_attack = false;
    (*player)->num_keys = 0;
    (*player)->last_update_time = 0;
    (*player)->last_sprint_time = 0;
    (*player)->health = 100;
    (*player)->sprint_time = MAX_SPRINT_TIME;
    (*player)->x_velocity = 0;
    (*player)->y_velocity = 0;
    (*player)->x = 0;
    (*player)->y = 0;
    (*player)->rotation = 0;
    for (int i = 0; i < NUM_RAYS; i++) {
        (*player)->rays[i].x = 0.0;
        (*player)->rays[i].y = 0.0;
        (*player)->rays[i].degree = 0.25 * i - 30.0;
    }
    (*player)->primary_weapon = NULL;
    (*player)->secondary_weapon = NULL;
    return true;
}

void destroyPlayer(Player** player) {
    if (player == NULL || *player == NULL) return;
    if ((*player)->primary_weapon != NULL) {
        destroyWeapon(&(*player)->primary_weapon);
    }
    if ((*player)->secondary_weapon != NULL) {
        destroyWeapon(&(*player)->secondary_weapon);
    }
    for (int i = 0; i < (*player)->num_keys; i++) {
        destroyKey(&(*player)->keys[i]);
    }
    free(*player);
    *player = NULL;
}

void movePlayer(Player* player, int (*map_grid)[MAX_MAP_SIZE][MAX_MAP_SIZE]) {
    setPlayerVelocity(player);
    const int grid_x = (int) player->x / 64;
    const int grid_y = (int) player->y / 64;
    const uint64_t time_elapsed = SDL_GetTicks() - player->last_update_time;
    double speed;
    if (player->is_sprinting) {
        speed = (double) time_elapsed / 10.0;
    } else {
        speed = (double) time_elapsed / 15.0;
    }
    const double delta_x = player->x_velocity * speed;
    const double delta_y = player->y_velocity * speed;
    SDL_FPoint player_position = {.x = (float) player->x, .y = (float) player->y};
    if (!isXCollision(player_position, map_grid, delta_x, 10, player)) {
        player->x += delta_x;
        player_position.x = (float) player->x;
    }
    if (!isYCollision(player_position, map_grid, delta_y, 10, player)) {
        player->y += delta_y;
    }
    if (((int) player->y / 64 != grid_y || (int) player->x / 64 != grid_x) && !player->pickup_enabled) {
        player->pickup_enabled = true;
    }
}

void rotatePlayer(Player* player, const int sensitivity, double mouse_delta_x) {
    mouse_delta_x = min((double) sensitivity / 5.0, max(mouse_delta_x, (double) sensitivity / -5.0));
    player->rotation += mouse_delta_x * ((double) sensitivity / 100.0);
    while (player->rotation >= 360.0) {
        player->rotation -= 360.0;
    }
    while (player->rotation < 0.0) {
        player->rotation += 360.0;
    }
}

Entity* playerRangedAttack(Player* player, Entity* const (*entities)[MAX_NUM_ENTITIES], const int num_entities) {
    if (player == NULL || player->primary_weapon == NULL || entities == NULL || num_entities < 0 ||
            num_entities > MAX_NUM_ENTITIES) {
        return NULL;
    }
    if (player->block_next_attack) {
        player->block_next_attack = false;
        return NULL;
    }
    Weapon* weapon = player->primary_weapon;
    if ((SDL_GetTicks() - weapon->last_attack_time) / 40 < weapon->attack_cool_down) {
        return NULL;
    }
    if (weapon->ammo_count == 0 || player->is_sprinting || player->reloading) {
        return NULL;
    }

    if (weapon->type == WEAPON_PROJECTILE) {
        const double rotation = player->rotation;
        const double x = player->x + sin(toRadians(rotation)) * 20;
        const double y = player->y + cos(toRadians(rotation)) * 20;
        Entity* entity;
        if (!initDefaultEntity(&entity, weapon->projectile_index, x, y)) {
            return NULL;
        }
        entity->is_friendly = true;
        entity->x_direction = sin(toRadians(rotation));
        entity->y_direction = cos(toRadians(rotation));
        weapon->last_attack_time = SDL_GetTicks();
        weapon->ammo_count--;
        return entity;
    }
    weapon->ammo_count--;
    for (int i = num_entities - 1; i >= 0; i--) {
        if ((*entities)[i]->in_scope && (*entities)[i]->vect_mag <= weapon->range) {
            (*entities)[i]->health -= weapon->damage;
            break;
        }
    }
    weapon->last_attack_time = SDL_GetTicks();
    return NULL;
}

void playerMeleeAttack(Player* player, Entity* const (*entities)[MAX_NUM_ENTITIES], const int num_entities) {
    if (player == NULL || player->secondary_weapon == NULL || entities == NULL || num_entities < 0 ||
            num_entities > MAX_NUM_ENTITIES) {
        return;
    }
    if (player->block_next_attack) {
        player->block_next_attack = false;
        return;
    }
    Weapon* weapon = player->secondary_weapon;
    if (player->is_sprinting || player->reloading ||
            (SDL_GetTicks() - weapon->last_attack_time) / 40 < weapon->attack_cool_down) {
        return;
    }

    for (int i = 0; i < num_entities; i++) {
        if ((*entities)[i]->in_scope && (*entities)[i]->vect_mag <= weapon->range) {
            (*entities)[i]->health -= weapon->damage;
        }
    }
    weapon->last_attack_time = SDL_GetTicks();
}

void playerReload(Player* player) {
    if (player->primary_weapon == NULL || !player->primary_selected || player->primary_weapon->mag_count == 0 ||
        player->primary_weapon->ammo_count == player->primary_weapon->max_ammo_count || player->reloading) {
        return;
    }

    player->reloading = true;
    player->primary_weapon->last_reload_time = SDL_GetTicks();
    player->primary_weapon->mag_count--;
}

void playerReloadCheck(Player* player) {
    if (player->primary_weapon == NULL || !player->primary_selected || !player->reloading) {
        return;
    }
    if ((SDL_GetTicks() - player->primary_weapon->last_reload_time) / 40 < player->primary_weapon->reload_speed) {
        return;
    }

    player->primary_weapon->ammo_count = player->primary_weapon->max_ammo_count;
    player->reloading = false;
}

static void setPlayerVelocity(Player* player) {
    int forward = 0;
    if (player->w_pressed) forward = 1;
    int backward = 0;
    if (player->s_pressed) backward = 1;
    int left = 0;
    if (player->a_pressed) left = 1;
    int right = 0;
    if (player->d_pressed) right = 1;
    const Direction player_direction = {.forward = forward - backward, .left = left - right};

    if (player_direction.forward == 0 && player_direction.left == 0) {
        player->x_velocity = 0.0;
        player->y_velocity = 0.0;
    } else if (player_direction.forward == 1 && player_direction.left == 1) {
        player->x_velocity = -sin(toRadians(player->rotation + 135));
        player->y_velocity = -cos(toRadians(player->rotation + 135));
    } else if (player_direction.forward == 1 && player_direction.left == -1) {
        player->x_velocity = sin(toRadians(player->rotation + 45));
        player->y_velocity = cos(toRadians(player->rotation + 45));
    } else if (player_direction.forward == -1 && player_direction.left == 1) {
        player->x_velocity = -sin(toRadians(player->rotation + 45));
        player->y_velocity = -cos(toRadians(player->rotation + 45));
    } else if (player_direction.forward == -1 && player_direction.left == -1) {
        player->x_velocity = sin(toRadians(player->rotation + 135));
        player->y_velocity = cos(toRadians(player->rotation + 135));
    } else if (player_direction.forward == 1 && player_direction.left == 0) {
        player->x_velocity = sin(toRadians(player->rotation));
        player->y_velocity = cos(toRadians(player->rotation));
    } else if (player_direction.forward == 0 && player_direction.left == 1) {
        player->x_velocity = -sin(toRadians(player->rotation + 90));
        player->y_velocity = -cos(toRadians(player->rotation + 90));
    } else if (player_direction.forward == -1 && player_direction.left == 0) {
        player->x_velocity = -sin(toRadians(player->rotation));
        player->y_velocity = -cos(toRadians(player->rotation));
    } else if (player_direction.forward == 0 && player_direction.left == -1) {
        player->x_velocity = sin(toRadians(player->rotation + 90));
        player->y_velocity = cos(toRadians(player->rotation + 90));
    }
}