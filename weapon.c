#include "weapon.h"

#include <stdlib.h>
#include <SDL3/SDL.h>
#include <limits.h>

static int getEntityId(int weapon_id);

static bool setWeaponInfo(Weapon* weapon);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initWeapon(Weapon** weapon, const int weapon_id, int entity_id, const int mag_count,
                const int ammo_count) {
    if (weapon == NULL) return false;
    *weapon = malloc(sizeof(Weapon));
    if (*weapon == NULL) {
        SDL_Log("Failed to allocate memory for Weapon.");
        return false;
    }
    (*weapon)->weapon_id = weapon_id;
    if (entity_id == -1) entity_id = getEntityId(weapon_id);
    if (entity_id == -1) {
        SDL_Log("Failed to initialize Weapon: Unable to locate a valid entity ID.");
        free(*weapon);
        *weapon = NULL;
        return false;
    }
    (*weapon)->entity_id = entity_id;
    (*weapon)->mag_count = mag_count;
    (*weapon)->ammo_count = ammo_count;
    if (!setWeaponInfo(*weapon)) {
        SDL_Log("Failed to initialize Weapon: setWeaponInfo(...) failed");
        free(*weapon);
        *weapon = NULL;
        return false;
    }
    if (isPrimaryWeapon(*weapon) && mag_count == -1) {
        (*weapon)->mag_count = (*weapon)->default_mag_count;
        (*weapon)->ammo_count = (*weapon)->max_ammo_count;
    }
    (*weapon)->last_attack_time = 0;
    (*weapon)->last_reload_time = 0;
    return true;
}

void destroyWeapon(Weapon** weapon) {
    if (weapon == NULL || *weapon == NULL) return;
    free(*weapon);
    *weapon = NULL;
}

bool isPrimaryWeapon(const Weapon* weapon) {
    if (weapon == NULL) return false;
    if (weapon->type == WEAPON_MELEE) {
        return false;
    }
    return true;
}

static int getEntityId(const int weapon_id) {
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return -1;
    }

    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/entity_info/entity_info.csv", base_path);

    size_t file_size = 0;
    char* file_data = SDL_LoadFile(target_dir, &file_size);
    if (file_data == NULL) {
        SDL_Log("Error opening file: %s", SDL_GetError());
        return -1;
    }

    bool id_found = false;
    int entity_id = -1;
    char* line = file_data;
    while (line != NULL && *line != '\0' && !id_found) {
        char* next_line = SDL_strchr(line, '\n');
        if (next_line != NULL) {
            if (next_line > line && *(next_line - 1) == '\r') {
                *(next_line - 1) = '\0';
            }
            *next_line = '\0';
            next_line++;
        } else {
            const size_t len = SDL_strlen(line);
            if (len > 0 && line[len - 1] == '\r') {
                line[len - 1] = '\0';
            }
        }
        char* saveptr = NULL;
        const char* token = SDL_strtok_r(line, ",", &saveptr);
        int token_num = 0;
        while (token != NULL) {
            char* end_token = NULL;
            const int token_as_int = (int)SDL_strtol(token, &end_token, 10);
            if (end_token != token && *end_token == '\0') {
                if (token_num == 0) {
                    entity_id = token_as_int;
                } else if (token_num == 5) {
                    if (token_as_int == weapon_id) {
                        id_found = true;
                    }
                    break;
                }
            }
            token = SDL_strtok_r(NULL, ",", &saveptr);
            token_num++;
        }
        line = next_line;
    }
    SDL_free(file_data);
    return id_found ? entity_id : -1;
}

static bool setWeaponInfo(Weapon *weapon) {
    if (weapon == NULL) {
        return false;
    }

    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/weapon_info/weapon_info.csv", base_path);

    size_t file_size = 0;
    char* file_data = SDL_LoadFile(target_dir, &file_size);
    if (file_data == NULL) {
        SDL_Log("Error opening file: %s", SDL_GetError());
        return false;
    }

    bool id_found = false;
    int num_successful_tokens = 0;
    int weapon_id = -1;
    char* line = file_data;
    while (line != NULL && *line != '\0' && !id_found) {
        char* next_line = SDL_strchr(line, '\n');
        if (next_line != NULL) {
            if (next_line > line && *(next_line - 1) == '\r') {
                *(next_line - 1) = '\0';
            }
            *next_line = '\0';
            next_line++;
        } else {
            const size_t len = SDL_strlen(line);
            if (len > 0 && line[len - 1] == '\r') {
                line[len - 1] = '\0';
            }
        }

        char* saveptr = NULL;
        const char* token = SDL_strtok_r(line, ",", &saveptr);
        int token_num = 0;
        while (token != NULL) {
            char* end_token = NULL;
            const long token_as_long = SDL_strtol(token, &end_token, 10);
            if (end_token == token || *end_token != '\0' || token_as_long < INT_MIN || token_as_long > INT_MAX) {
                SDL_Log("Failed to convert token '%s' to int", token);
                SDL_free(file_data);
                return false;
            }

            const int token_as_int = (int)token_as_long;
            switch (token_num) {
                case 0:
                    weapon_id = token_as_int;
                    break;
                case 1:
                    weapon->type = token_as_int;
                    break;
                case 2:
                    weapon->damage = token_as_int;
                    break;
                case 3:
                    weapon->ammo_type = token_as_int;
                    break;
                case 4:
                    weapon->projectile_index = token_as_int;
                    break;
                case 5:
                    weapon->max_ammo_count = token_as_int;
                    break;
                case 6:
                    weapon->default_mag_count = token_as_int;
                    break;
                case 7:
                    weapon->max_mag_count = token_as_int;
                    break;
                case 8:
                    weapon->range = token_as_int;
                    break;
                case 9:
                    weapon->attack_cool_down = token_as_int;
                    break;
                case 10:
                    weapon->reload_speed = token_as_int;
                    break;
                default:
                    break;
            }

            if (weapon_id != weapon->weapon_id) break;
            if (!id_found) id_found = true;
            num_successful_tokens++;
            token = SDL_strtok_r(NULL, ",", &saveptr);
            token_num++;
        }
        line = next_line;
    }
    SDL_free(file_data);
    return id_found && num_successful_tokens == 11;
}