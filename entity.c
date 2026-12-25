#include "entity.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL_timer.h>
#include <math.h>
#include <errno.h>

#include "astar.h"
#include "functions.h"

static bool setEntityData(Entity* entity);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initDefaultEntity(Entity** entity, const int texture_id, const double x, const double y) {
    if (entity == NULL) {
        SDL_Log("Failed to initialize Entity: Invalid pointer.");
        return false;
    }
    if (texture_id < 0 || texture_id >= MAX_NUM_ENTITY_TEXTURES) {
        SDL_Log("Failed to initialize default Entity: Invalid entity texture ID.");
        return false;
    }

    *entity = malloc(sizeof(Entity));
    if (*entity == NULL) {
        SDL_Log("Failed to allocate Entity.");
        return false;
    }
    // universal data
    (*entity)->x = x;
    (*entity)->y = y;
    (*entity)->vect_x = 0.0;
    (*entity)->vect_y = 0.0;
    (*entity)->vect_mag = 0.0;
    (*entity)->subtype_id = -1;
    (*entity)->texture_id = texture_id;
    (*entity)->chunk_id = 0;
    (*entity)->last_move_time = 0;
    (*entity)->last_path_time = 0;
    (*entity)->last_melee_attack_time = 0;
    (*entity)->last_ranged_attack_time = 0;
    (*entity)->last_force_move_time = 0;
    // type-specific data
    if (!setEntityData(*entity)) {
        SDL_Log("Failed to set entity data.");
        free(*entity);
        *entity = NULL;
        return false;
    }
    (*entity)->ammo_count = -1;
    (*entity)->mag_count = -1;
    (*entity)->in_range = false;
    (*entity)->in_scope = false;
    (*entity)->force_move = false;
    (*entity)->is_friendly = false;
    // movement
    (*entity)->path = NULL;
    (*entity)->x_direction = 0;
    (*entity)->y_direction = 0;
    return true;
}

void destroyEntity(Entity** entity) {
    if (entity == NULL || *entity == NULL) return;

    if ((*entity)->path != NULL) {
        destroyEntityPath(&(*entity)->path);
    }
    free(*entity);
    *entity = NULL;
}

int getEntityType(const Entity* entity) {
    if (entity == NULL) return -1;
    switch (entity->subtype_id) {
        case ENTITY_SUBTYPE_AESTHETIC:
            return ENTITY_TYPE_AESTHETIC;
        case ENTITY_SUBTYPE_COLLECTABLE_HEALTH:
        case ENTITY_SUBTYPE_COLLECTABLE_WEAPON:
        case ENTITY_SUBTYPE_COLLECTABLE_AMMO:
        case ENTITY_SUBTYPE_COLLECTABLE_KEY:
            return ENTITY_TYPE_COLLECTABLE;
        case ENTITY_SUBTYPE_PROJECTILE:
            return ENTITY_TYPE_PROJECTILE;
        case ENTITY_SUBTYPE_ENEMY_MELEE:
        case ENTITY_SUBTYPE_ENEMY_PROJECTILE:
        case ENTITY_SUBTYPE_ENEMY_MELEE_AND_PROJECTILE:
            return ENTITY_TYPE_ENEMY;
        default:
            return -1;
    }
}

void moveEnemy(Entity* entity, int (*map_grid)[MAX_MAP_SIZE][MAX_MAP_SIZE], Entity* entities[MAX_NUM_ENTITIES],
        const int num_entities) {
    if (entity->last_move_time == 0) {
        entity->last_move_time = SDL_GetTicks();
    }
    if (entity->x_direction == 0.0 && entity->y_direction == 0.0) {
        entity->last_move_time = SDL_GetTicks();
        return;
    }

    const uint64_t time_elapsed = SDL_GetTicks() - entity->last_move_time;
    const double speed = (double) time_elapsed / 150.0;
    const uint64_t force_move_time_elapsed = SDL_GetTicks() - entity->last_force_move_time;
    double delta_x, delta_y;
    if (entity->x_direction == 0 || entity->y_direction == 0) {
        delta_x = entity->x_direction * speed * entity->speed;
        delta_y = entity->y_direction * speed * entity->speed;
    } else {
        const double diagonal_speed = speed * entity->speed / sqrt(2.0);
        delta_x = entity->x_direction * diagonal_speed;
        delta_y = entity->y_direction * diagonal_speed;
    }
    // check if there is another enemy it's going to collide with
    if (!entity->force_move) {
        for (int i = 0; i < num_entities; i++) {
            if (entities[i] == entity || getEntityType(entities[i]) != ENTITY_TYPE_ENEMY) {
                continue;
            }
            const double min_distance = (double) (entities[i]->scale + entity->scale) / 4.0;
            if (fabs(entities[i]->x - (entity->x + delta_x)) <= min_distance &&
                    fabs(entities[i]->y - (entity->y + delta_y)) <= min_distance) {
                entities[i]->force_move = true;
                entities[i]->last_force_move_time = SDL_GetTicks();
                entity->last_move_time = SDL_GetTicks();
                return;
            }
        }
    }

    // check for wall collisions and move entity
    SDL_FPoint entity_position = (SDL_FPoint) {.x = (float) entity->x, .y = (float) entity->y};
    if (!isXCollision(entity_position, map_grid, delta_x, 28, NULL)) {
        entity->x += delta_x;
        entity_position.x = (float) entity->x;
    }
    if (!isYCollision(entity_position, map_grid, delta_y, 28, NULL)) {
        entity->y += delta_y;
    }
    if (force_move_time_elapsed > 500) {
        entity->force_move = false;
    }
    entity->last_move_time = SDL_GetTicks();
}

void moveProjectile(Entity* entity, int (*map_grid)[MAX_MAP_SIZE][MAX_MAP_SIZE], bool* destroy_projectile) {
    if (entity->last_move_time == 0) {
        entity->last_move_time = SDL_GetTicks();
    }
    *destroy_projectile = false;
    const uint64_t time_elapsed = SDL_GetTicks() - entity->last_move_time;
    const double speed = (double) time_elapsed / 150.0;
    if (speed > 1) {
        entity->last_move_time = SDL_GetTicks();
        return;
    }
    const double delta_x = entity->x_direction * speed * entity->speed;
    const double delta_y = entity->y_direction * speed * entity->speed;
    SDL_FPoint entity_position = {.x = (float) entity->x, .y = (float) entity->y};
    if (!isXCollision(entity_position, map_grid, delta_x, 5, NULL)) {
        entity->x += delta_x;
        entity_position.x = (float) entity->x;
    } else {
        *destroy_projectile = true;
        entity->last_move_time = SDL_GetTicks();
        return;
    }
    if (!isYCollision(entity_position, map_grid, delta_y, 5, NULL)) {
        entity->y += delta_y;
    } else {
        *destroy_projectile = true;
    }
    entity->last_move_time = SDL_GetTicks();
}

int enemyMeleeAttack(Entity* entity) {
    const uint64_t time_elapsed = SDL_GetTicks() - entity->last_melee_attack_time;
    if (time_elapsed < (uint64_t) entity->melee_cool_down) return 0;
    entity->last_melee_attack_time = SDL_GetTicks();
    return entity->melee_damage;
}

static bool setEntityData(Entity* entity) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/entity_info/entity_info.csv", base_path);

    // retrieve file
    size_t file_size = 0;
    char* file_data = SDL_LoadFile(target_dir, &file_size);
    if (file_data == NULL) {
        SDL_Log("Error opening file: %s", SDL_GetError());
        return false;
    }

    bool entity_set = false;
    char* line = file_data;
    while (line != NULL && *line != '\0' && !entity_set) {
        char *next_line = SDL_strchr(line, '\n');
        if (next_line != NULL) {
            *next_line = '\0';
            next_line++;
        }
        line[strcspn(line, "\r\n")] = '\0';
        char* saveptr = NULL;
        const char *token = SDL_strtok_r(line, ",", &saveptr);
        int token_num = 0;
        while (token != NULL) {
            char* endptr = NULL;
            const long token_as_long = SDL_strtol(token, &endptr, 10);
            if (endptr == token || *endptr != '\0' || token_as_long < INT_MIN || token_as_long > INT_MAX) {
                SDL_Log("Failed to convert token '%s' to int", token);
                SDL_free(file_data);
                return false;
            }
            const int token_as_int = (int)token_as_long;
            if (token_num == 0 && entity->texture_id != token_as_int) {
                break;
            }
            switch (token_num) {
                case 1:
                    entity->scale = token_as_int;
                    break;
                case 2:
                    entity->height = token_as_int;
                    break;
                case 3:
                    entity->subtype_id = token_as_int;
                    break;
                case 4:
                    entity->health_amount = token_as_int;
                    break;
                case 5:
                    entity->weapon_index = token_as_int;
                    break;
                case 6:
                    entity->mag_amount = token_as_int;
                    break;
                case 7:
                    entity->ammo_type = token_as_int;
                    break;
                case 8:
                    entity->melee_range = token_as_int;
                    break;
                case 9:
                    entity->projectile_range = token_as_int;
                    break;
                case 10:
                    entity->melee_cool_down = token_as_int;
                    break;
                case 11:
                    entity->projectile_cool_down = token_as_int;
                    break;
                case 12:
                    entity->melee_damage = token_as_int;
                    break;
                case 13:
                    entity->projectile_damage = token_as_int;
                    break;
                case 14:
                    entity->projectile_index = token_as_int;
                    break;
                case 15:
                    entity->speed = token_as_int;
                    break;
                case 16:
                    entity->health = token_as_int;
                    entity_set = true;
                    break;
                default:
                    break;
            }
            token = SDL_strtok_r(NULL, ",", &saveptr);
            token_num++;
        }
        line = next_line;
    }

    SDL_free(file_data);
    return entity_set;
}