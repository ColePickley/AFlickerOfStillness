#include "program_data.h"

#include <stdlib.h>
#include <math.h>
#include "functions.h"

bool initGameData(GameData** game_data) {
    if (game_data == NULL) {
        SDL_Log("Failed to initialize GameData: GameData is NULL.");
        return false;
    }

    *game_data = malloc(sizeof(GameData));
    if (*game_data == NULL) {
        SDL_Log("Failed to allocate GameData.");
        return false;
    }
    (*game_data)->level_index = 0;
    (*game_data)->save_index = 0;
    (*game_data)->num_hit_checkpoints = 0;
    (*game_data)->num_map_rows = 0;
    (*game_data)->num_map_cols = 0;
    for (int i = 0; i < MAX_MAP_SIZE; i++) {
        for (int j = 0; j < MAX_MAP_SIZE; j++) {
            (*game_data)->map_grid[i][j] = 0;
            (*game_data)->chunk_grid[i][j] = 0;
            for (int k = 0; k < 6; k++) {
                (*game_data)->texture_locations[i][j][k] = 0;
            }
        }
    }
    (*game_data)->num_entities = 0;
    for (int i = 0; i < MAX_NUM_ENTITIES; i++) {
        (*game_data)->entities[i] = NULL;
    }
    (*game_data)->checkpoint_queue = NULL;
    if (!initCheckpointQueue(&(*game_data)->checkpoint_queue)) {
        SDL_Log("Failed to initialize GameData: CheckpointQueue initialization failed");
        free(*game_data);
        *game_data = NULL;
        return false;
    }
    (*game_data)->current_checkpoint = NULL;
    (*game_data)->last_checkpoint = NULL;
    (*game_data)->player = NULL;
    (*game_data)->sky_texture_index = 0;
    return true;
}

void destroyGameData(GameData** game_data) {
    if (game_data == NULL || *game_data == NULL) return;
    if ((*game_data)->checkpoint_queue != NULL) {
        destroyCheckpointQueue(&(*game_data)->checkpoint_queue);
    }
    if ((*game_data)->player != NULL) {
        destroyPlayer(&(*game_data)->player);
    }
    for (int i = 0; i < (*game_data)->num_entities; i++) {
        destroyEntity(&(*game_data)->entities[i]);
    }
    if ((*game_data)->current_checkpoint != NULL) {
        destroyCheckpoint(&(*game_data)->current_checkpoint);
    }
    if ((*game_data)->last_checkpoint != NULL) {
        destroyCheckpoint(&(*game_data)->last_checkpoint);
    }
    free(*game_data);
    *game_data = NULL;
}

bool initUserData(UserData** user_data) {
    if (user_data == NULL) {
        SDL_Log("Failed to initialize UserData: UserData is NULL.");
        return false;
    }

    *user_data = malloc(sizeof(UserData));
    if (*user_data == NULL) {
        SDL_Log("Failed to allocate UserData.");
        return false;
    }
    (*user_data)->frame_rate_cap = 60;
    (*user_data)->fullscreen = false;
    (*user_data)->graphics_quality = GRAPHICS_QUALITY_LOW;
    (*user_data)->sensitivity = 50;
    return true;
}

void resetUserData(UserData* user_data) {
    user_data->frame_rate_cap = 60;
    user_data->fullscreen = false;
    user_data->graphics_quality = GRAPHICS_QUALITY_LOW;
    user_data->sensitivity = 50;
}

void destroyUserData(UserData** user_data) {
    if (user_data == NULL || *user_data == NULL) return;
    free(*user_data);
    *user_data = NULL;
}

bool addEntity(GameData* game_data, Entity* entity) {
    if (game_data == NULL || entity == NULL) {
        SDL_Log("Error adding entity: Entity is NULL.");
        return false;
    }
    if (game_data->num_entities >= MAX_NUM_ENTITIES) {
        SDL_Log("Error adding entity: Entity array is full.");
        return false;
    }
    game_data->num_entities++;
    game_data->entities[game_data->num_entities - 1] = entity;
    return true;
}

void removeEntity(GameData* game_data, const int entity_index) {
    if (game_data == NULL || entity_index < 0 || entity_index >= game_data->num_entities) {
        return;
    }
    destroyEntity(&game_data->entities[entity_index]);
    game_data->entities[entity_index] = NULL;
    for (int i = entity_index; i < game_data->num_entities - 1; i++) {
        game_data->entities[i] = game_data->entities[i + 1];
    }
    game_data->num_entities--;
    game_data->entities[game_data->num_entities] = NULL;
}

void resetEntityClocks(const GameData* game_data) {
    const uint64_t now = SDL_GetTicks();
    for (int i = 0; i < game_data->num_entities; i++) {
        Entity* entity = game_data->entities[i];
        entity->last_melee_attack_time = now;
        entity->last_ranged_attack_time = now;
        entity->last_move_time = now;
        entity->last_path_time = now;
        entity->last_force_move_time = now;
    }
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Entity Collection Functions
 *----------------------------------------------------------------------------------------------------------------------
 */

bool collectAmmo(GameData* game_data, const int entity_index) {
    Weapon* weapon = game_data->player->primary_weapon;
    const Entity* pickup_entity = game_data->entities[entity_index];
    if (weapon == NULL) return false;
    if (weapon->mag_count >= weapon->max_mag_count) return false;

    if (pickup_entity->ammo_type == weapon->ammo_type) {
        weapon->mag_count += pickup_entity->mag_amount;
        if (weapon->mag_count > weapon->max_mag_count)
            weapon->mag_count = weapon->max_mag_count;
        removeEntity(game_data, entity_index);
        return true;
    }
    return false;
}

bool collectWeapon(GameData* game_data, const int entity_index) {
    if (!game_data->player->pickup_enabled) return false;
    const Entity* pickup_entity = game_data->entities[entity_index];
    Weapon* new_weapon;
    if (!initWeapon(&new_weapon, pickup_entity->weapon_index, pickup_entity->texture_id,
            pickup_entity->mag_count, pickup_entity->ammo_count)) {
        SDL_Log("Failed to collect weapon entity: Weapon initialization failed.");
        return false;
    }
    Weapon* old_weapon;
    if (isPrimaryWeapon(new_weapon)) {
        old_weapon = game_data->player->primary_weapon;
        game_data->player->primary_weapon = new_weapon;
    } else {
        old_weapon = game_data->player->secondary_weapon;
        game_data->player->secondary_weapon = new_weapon;
    }
    if (old_weapon != NULL) {
        Entity* new_entity;
        if (!initDefaultEntity(&new_entity, old_weapon->entity_id, pickup_entity->x, pickup_entity->y)) {
            SDL_Log("Failed to collect weapon entity: Dropped Entity initialization failed.");
            destroyWeapon(&new_weapon);
            if (isPrimaryWeapon(old_weapon)) {
                game_data->player->primary_weapon = old_weapon;
            } else {
                game_data->player->secondary_weapon = old_weapon;
            }
            return false;
        }
        new_entity->mag_count = old_weapon->mag_count;
        new_entity->ammo_count = old_weapon->ammo_count;
        if (!addEntity(game_data, new_entity)) destroyEntity(&new_entity);
        game_data->player->pickup_enabled = false;
    }
    destroyWeapon(&old_weapon);
    removeEntity(game_data, entity_index);
    return true;
}

bool collectHealth(GameData* game_data, const int entity_index) {
    if (game_data->player->health < MAX_PLAYER_HEALTH) {
        game_data->player->health += game_data->entities[entity_index]->health_amount;
        game_data->player->health = min(game_data->player->health, MAX_PLAYER_HEALTH);
        removeEntity(game_data, entity_index);
        return true;
    }
    return false;
}

bool collectKey(GameData* game_data, const int entity_index) {
    if (game_data->player->num_keys >= MAX_NUM_KEYS) return false;
    const Entity* pickup_entity = game_data->entities[entity_index];
    const int entity_id = pickup_entity->texture_id;
    const int grid_y = (int) (pickup_entity->y / GRID_SIZE);
    const int grid_x = (int) (pickup_entity->x / GRID_SIZE);
    const int chunk = game_data->chunk_grid[grid_y][grid_x];
    Key* new_key;
    if (!initKey(&new_key, entity_id, chunk)) {
        return false;
    }
    game_data->player->keys[game_data->player->num_keys] = new_key;
    game_data->player->num_keys++;
    removeEntity(game_data, entity_index);
    return true;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Collision Checking
 *----------------------------------------------------------------------------------------------------------------------
 */

bool playerEntityCollisionCheck(GameData* game_data, const int entity_index) {
    Entity* entity = game_data->entities[entity_index];
    Player* player = game_data->player;
    const bool is_collision = fabs(entity->x - player->x) < 10 && fabs(entity->y - player->y) < 10;
    if (!is_collision) return false;
    switch (game_data->entities[entity_index]->subtype_id) {
        case ENTITY_SUBTYPE_AESTHETIC:
        case ENTITY_SUBTYPE_ENEMY_MELEE:
        case ENTITY_SUBTYPE_ENEMY_PROJECTILE:
        case ENTITY_SUBTYPE_ENEMY_MELEE_AND_PROJECTILE:
            return false;
        case ENTITY_SUBTYPE_COLLECTABLE_AMMO:
            return collectAmmo(game_data, entity_index);
        case ENTITY_SUBTYPE_COLLECTABLE_HEALTH:
            return collectHealth(game_data, entity_index);
        case ENTITY_SUBTYPE_COLLECTABLE_WEAPON:
            return collectWeapon(game_data, entity_index);
        case ENTITY_SUBTYPE_COLLECTABLE_KEY:
            return collectKey(game_data, entity_index);
        case ENTITY_SUBTYPE_PROJECTILE:
            if (!entity->is_friendly) {
                player->health -= entity->projectile_damage;
                removeEntity(game_data, entity_index);
                return true;
            }
            return false;
        default:
            return false;
    }
}

bool entityEntityCollisionCheck(GameData* game_data, const int entity_index1, const int entity_index2) {
    const Entity* entity1 = game_data->entities[entity_index1];
    Entity* entity2 = game_data->entities[entity_index2];
    const double max_collision_distance = (entity1->scale + entity2->scale) / 8.0;
    const double x_distance = fabs(entity2->x - entity1->x);
    const double y_distance = fabs(entity2->y - entity1->y);
    const bool is_collision = x_distance <= max_collision_distance && y_distance <= max_collision_distance;
    if (!is_collision) return false;
    const int type1 = getEntityType(entity1);
    const int type2 = getEntityType(entity2);
    if (type1 == ENTITY_TYPE_PROJECTILE && type2 == ENTITY_TYPE_ENEMY && entity1->is_friendly) {
        entity2->health -= entity1->projectile_damage;
        removeEntity(game_data, entity_index1);
        return true;
    }
    return false;
}