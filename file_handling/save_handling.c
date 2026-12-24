#include "save_handling.h"

#include <stdlib.h>
#include <time.h>

#include "../functions.h"

static void setSaveMapGrid(GameData* game_data, char line[500], int line_num, int* file_section);

static void dequeHitCheckpoints(GameData* game_data, char line[500], int* file_section);

static void setSaveEntities(GameData* game_data, char line[500], int* file_section);

static void setSavePlayer(GameData* game_data, char line[500], int* file_section);

static void setNewSaveText(char* save_text, size_t save_text_size);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool loadSave(GameData *game_data) {
    if (game_data == NULL) {
        return false;
    }

    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }

    char full_path[512] = {'\0'};
    SDL_snprintf(full_path, sizeof(full_path), "%suser_data/saves/save%d.csv", base_path, game_data->save_index);
    normalizePath(full_path);

    size_t file_size = 0;
    char *file_data = (char *)SDL_LoadFile(full_path, &file_size);
    if (file_data == NULL) {
        SDL_Log("Error loading save file\nPath: %s | %s", full_path, SDL_GetError());
        return false;
    }

    // Clear variables that will be reset
    for (int i = 0; i < MAX_MAP_SIZE; i++) {
        for (int j = 0; j < MAX_MAP_SIZE; j++) {
            game_data->map_grid[i][j] = 0;
        }
    }
    destroyPlayer(&game_data->player);
    for (int i = 0; i < game_data->num_entities; i++) {
        destroyEntity(&game_data->entities[i]);
    }
    game_data->num_entities = 0;

    int file_section = 0;
    int line_num = 0;
    char *line = file_data;

    while (line != NULL && *line != '\0') {
        char *next_line = SDL_strchr(line, '\n');
        if (next_line != NULL) {
            if (next_line > line && *(next_line - 1) == '\r') {
                *(next_line - 1) = '\0';
            }
            *next_line = '\0';
            next_line++;
        } else {
            size_t len = SDL_strlen(line);
            if (len > 0 && line[len - 1] == '\r') {
                line[len - 1] = '\0';
            }
        }

        if (line_num < 4) {
            line_num++;
            line = next_line;
            continue;
        }

        switch (file_section) {
            case FILE_SECTION_SAVE_MAP_GRID:
                setSaveMapGrid(game_data, line, line_num, &file_section);
                break;
            case FILE_SECTION_NUM_CHECKPOINTS_HIT:
                dequeHitCheckpoints(game_data, line, &file_section);
                break;
            case FILE_SECTION_SAVE_ENTITIES:
                setSaveEntities(game_data, line, &file_section);
                break;
            case FILE_SECTION_SAVE_PLAYER:
                setSavePlayer(game_data, line, &file_section);
                break;
            default:
                break;
        }

        line_num++;
        line = next_line;
    }
    SDL_free(file_data);
    return true;
}

int getLevelIndex(const uint8_t save_index) {
    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return 0;
    }

    char full_path[512] = {'\0'};
    SDL_snprintf(full_path, sizeof(full_path), "%suser_data/saves/save%u.csv", base_path, (unsigned int)save_index);
    normalizePath(full_path);

    size_t file_size = 0;
    char *file_data = (char *)SDL_LoadFile(full_path, &file_size);
    if (file_data == NULL) {
        SDL_Log("Path: %s | Error opening save file: %s", full_path, SDL_GetError());
        return 0;
    }

    if (*file_data == '\0') {
        SDL_free(file_data);
        return 0;
    }

    // Isolate the first line
    char *next_line = SDL_strchr(file_data, '\n');
    if (next_line != NULL) {
        if (next_line > file_data && *(next_line - 1) == '\r') {
            *(next_line - 1) = '\0';
        }
        *next_line = '\0';
    } else {
        size_t len = SDL_strlen(file_data);
        if (len > 0 && file_data[len - 1] == '\r') {
            file_data[len - 1] = '\0';
        }
    }

    char *saveptr = NULL;
    const char *token = SDL_strtok_r(file_data, ",", &saveptr);
    if (token == NULL) {
        SDL_free(file_data);
        return -1;
    }

    char *end_token = NULL;
    const long level_as_long = SDL_strtol(token, &end_token, 10);
    const bool valid = (end_token != token && *end_token == '\0' &&
                        level_as_long >= 0 && level_as_long <= INT_MAX);

    SDL_free(file_data);
    return valid ? (int)level_as_long : -1;
}

void setSaveText(char *save_text, const size_t save_text_size, const uint8_t save_index) {
    if (save_text == NULL || save_text_size == 0) {
        return;
    }

    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }

    char full_path[512] = {'\0'};
    SDL_snprintf(full_path, sizeof(full_path), "%suser_data/saves/save%u.csv", base_path,
        (unsigned int)save_index);
    normalizePath(full_path);

    size_t file_size = 0;
    char *file_data = (char *)SDL_LoadFile(full_path, &file_size);
    if (file_data == NULL) {
        SDL_snprintf(save_text, save_text_size, "EMPTY");
        return;
    }

    // Advance to the 3rd line (index 2, matching the 3rd fgets() call)
    char *line = file_data;
    for (int i = 0; i < 2; i++) {
        char *next_line = SDL_strchr(line, '\n');
        if (next_line == NULL) {
            SDL_free(file_data);
            return;
        }
        line = next_line + 1;
    }

    if (*line == '\0') {
        SDL_free(file_data);
        return;
    }

    // Isolate the 3rd line and strip trailing '\r' or '\n'
    char *end_of_line = SDL_strchr(line, '\n');
    if (end_of_line != NULL) {
        if (end_of_line > line && *(end_of_line - 1) == '\r') {
            *(end_of_line - 1) = '\0';
        }
        *end_of_line = '\0';
    } else {
        size_t len = SDL_strlen(line);
        if (len > 0 && line[len - 1] == '\r') {
            line[len - 1] = '\0';
        }
    }

    char *saveptr = NULL;
    const char *token = SDL_strtok_r(line, ",", &saveptr);
    if (token != NULL) {
        SDL_snprintf(save_text, save_text_size, "%s", token);
    }

    SDL_free(file_data);
}

void writeSave(const GameData *game_data) {
    if (game_data == NULL) {
        return;
    }

    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }

    char full_path[512] = {'\0'};
    SDL_snprintf(full_path, sizeof(full_path), "%suser_data/saves/save%d.csv", base_path, game_data->save_index);
    normalizePath(full_path);

    SDL_IOStream *file = SDL_IOFromFile(full_path, "w");
    if (file == NULL) {
        SDL_Log("Error writing to save file '%s': %s", full_path, SDL_GetError());
        return;
    }

    SDL_IOprintf(file, "%d\n\"\"\n", game_data->level_index);

    char save_text[100];
    setNewSaveText(save_text, sizeof(save_text));
    SDL_IOprintf(file, "%s\n\"\"\n", save_text);

    for (int row = 0; row < game_data->num_map_rows; row++) {
        for (int col = 0; col < game_data->num_map_cols; col++) {
            SDL_IOprintf(file, "%d", game_data->map_grid[row][col]);
            if (col < game_data->num_map_cols - 1) {
                SDL_IOprintf(file, ",");
            }
        }
        SDL_IOprintf(file, "\n");
    }

    SDL_IOprintf(file, "\"\"\n%d\n\"\"\n", game_data->num_hit_checkpoints);

    for (int i = 0; i < game_data->num_entities; i++) {
        if (game_data->entities[i] == NULL) {
            SDL_Log("Error in writeSave: entity at index %d is NULL", i);
            SDL_CloseIO(file);
            return;
        }
        const Entity *entity = game_data->entities[i];
        SDL_IOprintf(file, "%lf,%lf,%d,%d,%d,%d,%d,%d\n",
                     entity->x, entity->y, entity->texture_id, entity->health,
                     entity->melee_cool_down, entity->projectile_cool_down,
                     entity->ammo_count, entity->mag_count);
    }

    if (game_data->player == NULL) {
        SDL_Log("Error in writeSave: player is NULL");
        SDL_CloseIO(file);
        return;
    }

    SDL_IOprintf(file, "\"\"\n%lf,%lf,%lf,%d,",
                 game_data->player->x, game_data->player->y,
                 game_data->player->rotation, game_data->player->health);

    if (game_data->player->primary_weapon != NULL) {
        SDL_IOprintf(file, "%d,%d,%d,",
                     game_data->player->primary_weapon->weapon_id,
                     game_data->player->primary_weapon->ammo_count,
                     game_data->player->primary_weapon->mag_count);
    } else {
        SDL_IOprintf(file, "%d,%d,%d,", -1, -1, -1);
    }

    if (game_data->player->secondary_weapon != NULL) {
        SDL_IOprintf(file, "%d", game_data->player->secondary_weapon->weapon_id);
    } else {
        SDL_IOprintf(file, "%d", -1);
    }

    SDL_CloseIO(file);
}

void deleteSave(const uint8_t save_index) {
    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }

    char full_path[512] = {'\0'};
    SDL_snprintf(full_path, sizeof(full_path), "%suser_data/saves/save%u.csv", base_path,
        (unsigned int)save_index);
    normalizePath(full_path);

    if (!SDL_RemovePath(full_path)) {
        SDL_Log("Error clearing save %u.\nPath: %s | %s", (unsigned int)save_index, full_path, SDL_GetError());
    }
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Helper functions
 *----------------------------------------------------------------------------------------------------------------------
 */

static void setSaveMapGrid(GameData* game_data, char line[500], const int line_num, int* file_section) {
    const char* token = strtok(line, ",");
    if (token[0] == '"') {
        *file_section += 1;
        return;
    }
    int token_num = 0;
    while (token != NULL) {
        char* end_token;
        const int token_as_int = (int) strtol(token, &end_token, 10);
        game_data->map_grid[line_num - 4][token_num] = token_as_int;
        token = strtok(NULL, ",");
        token_num += 1;
    }
}

static void dequeHitCheckpoints(GameData* game_data, char line[500], int* file_section) {
    const char* token = strtok(line, ",");
    if (token[0] == '"') {
        *file_section += 1;
        return;
    }
    char* end_token;
    const int token_as_int = (int) strtol(token, &end_token, 10);
    for (int i = 0; i < token_as_int; i++) {
        if (game_data->last_checkpoint != NULL) {
            destroyCheckpoint(&game_data->last_checkpoint);
        }
        if (game_data->current_checkpoint != NULL) {
            game_data->last_checkpoint = game_data->current_checkpoint;
        }
        game_data->current_checkpoint = dequeueCheckpoint(game_data->checkpoint_queue);
        game_data->hit_checkpoints[game_data->num_hit_checkpoints] = (SDL_Point) {
            .x = game_data->current_checkpoint->x,
            .y = game_data->current_checkpoint->y
        };
        game_data->num_hit_checkpoints++;
    }
}

static void setSaveEntities(GameData* game_data, char line[500], int* file_section) {
    const char *token = strtok(line, ",");
    if (token[0] == '"') {
        *file_section += 1;
        return;
    }
    int token_num = 0;
    double x = -1;
    double y = -1;
    int texture_id = -1;
    int health = -1;
    int melee_cool_down_state = -1;
    int projectile_cool_down_state = -1;
    int ammo_count = -1;
    int mag_count = -1;
    while (token != NULL && token_num < 8) {
        char* end_token;
        const int token_as_int = (int) strtol(token, &end_token, 10);
        const double token_as_double = strtod(token, &end_token);
        switch (token_num) {
            case 0:
                x = token_as_double;
                break;
            case 1:
                y = token_as_double;
                break;
            case 2:
                texture_id = token_as_int;
                break;
            case 3:
                health = token_as_int;
                break;
            case 4:
                melee_cool_down_state = token_as_int;
                break;
            case 5:
                projectile_cool_down_state = token_as_int;
                break;
            case 6:
                ammo_count = token_as_int;
                break;
            case 7:
                mag_count = token_as_int;
                break;
            default:
                break;
        }
        token = strtok(NULL, ",");
        token_num++;
    }
    Entity* entity;
    initDefaultEntity(&entity, texture_id, x, y);
    game_data->entities[game_data->num_entities] = entity;
    game_data->entities[game_data->num_entities]->health = health;
    game_data->entities[game_data->num_entities]->melee_cool_down = melee_cool_down_state;
    game_data->entities[game_data->num_entities]->projectile_cool_down = projectile_cool_down_state;
    game_data->entities[game_data->num_entities]->ammo_count = ammo_count;
    game_data->entities[game_data->num_entities]->mag_count = mag_count;
    game_data->num_entities++;
}

static void setSavePlayer(GameData* game_data, char line[500], int* file_section) {
    const char* token = strtok(line, ",");
    if (token[0] == '"') {
        *file_section += 1;
        return;
    }
    int token_num = 0;
    if (game_data->player == NULL) {
        initPlayer(&game_data->player);
        if (game_data->player == NULL) {
            SDL_Log("Failed to allocate player.");
        }
    }
    //weapon info
    int primary_weapon_index = -1;
    int ammo_count = -1;
    int mag_count = -1;
    int secondary_weapon_index = -1;
    while (token != NULL && token_num < 8) {
        char* end_token;
        const double token_as_double = strtod(token, &end_token);
        const int token_as_int = (int) strtol(token, &end_token, 10);
        switch (token_num) {
            case 0:
                game_data->player->x = token_as_double;
                break;
            case 1:
                game_data->player->y = token_as_double;
                break;
            case 2:
                game_data->player->rotation = token_as_double;
                break;
            case 3:
                game_data->player->health = token_as_int;
                break;
            case 4:
                primary_weapon_index = token_as_int;
                break;
            case 5:
                ammo_count = token_as_int;
                break;
            case 6:
                mag_count = token_as_int;
                break;
            case 7:
                secondary_weapon_index = token_as_int;
                break;
            default:
                break;
        }
        token = strtok(NULL, ",");
        token_num++;
    }
    if (primary_weapon_index != -1) {
        initWeapon(&game_data->player->primary_weapon, primary_weapon_index, -1, mag_count,
            ammo_count);
    }
    if (secondary_weapon_index != -1) {
        initWeapon(&game_data->player->secondary_weapon, secondary_weapon_index, -1, -1,
            -1);
    }
}

static void setNewSaveText(char* save_text, const size_t save_text_size) {
    const time_t raw_time = time(NULL);
    const struct tm* local_time = localtime(&raw_time);
    const int year = local_time->tm_year + 1900;
    const int month = local_time->tm_mon + 1;
    const int day = local_time->tm_mday;
    const int hour = local_time->tm_hour;
    const int min = local_time->tm_min;
    SDL_snprintf(save_text, save_text_size, "%04d-%02d-%02d %02d:%02d", year, month, day, hour, min);
}