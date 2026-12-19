#include "save_handling.h"

#include <stdio.h>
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

bool loadSave(GameData* game_data) {
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }
    char file_path[21] = "user_data/saves/save";
    char file_type[5] = ".csv";
    char full_path[512] = {'\0'};
    snprintf(full_path, sizeof(full_path), "%s%s%d%s", base_path, file_path, game_data->save_index, file_type);
    normalizePath(full_path);
    FILE* file = fopen(full_path, "r");
    if (file == NULL) {
        printf("Path: %s | ", full_path);
        perror("Error loading save file");
        return false;
    }

    // clear variables that will be reset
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

    char line[500];
    int file_section = 0;
    int line_num = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line_num < 4) {
            line_num++;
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
    }
    fclose(file);
    return true;
}

int getLevelIndex(const uint8_t save_index) {
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return 0;
    }
    char file_path[21] = "user_data/saves/save";
    char file_type[5] = ".csv";
    char full_path[512] = {'\0'};
    snprintf(full_path, sizeof(full_path), "%s%s%d%s", base_path, file_path, save_index, file_type);
    normalizePath(full_path);
    FILE* file = fopen(full_path, "r");
    if (file == NULL) {
        printf("Path: %s | ", full_path);
        perror("Error opening save file");
        return 0;
    }
    char line[500];
    if (fgets(line, sizeof(line), file) == NULL) {
        return 0;
    }
    line[strcspn(line, "\r\n")] = '\0';
    const char* token = strtok(line, ",");
    char* end_token;
    const int level_index = (int) strtol(token, &end_token, 10);
    fclose(file);
    if (end_token == line || *end_token != '\0' || level_index < 0) return -1;
    return level_index;
}

void setSaveText(char* save_text, const size_t save_text_size, const uint8_t save_index) {
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }
    char file_path[21] = "user_data/saves/save";
    char file_type[5] = ".csv";
    char full_path[512] = {'\0'};
    snprintf(full_path, sizeof(full_path), "%s%s%d%s", base_path, file_path, save_index, file_type);
    normalizePath(full_path);
    FILE* file = fopen(full_path, "r");
    if (file == NULL) {
        const char* new_save_text = "EMPTY";
        snprintf(save_text, save_text_size, "%s", new_save_text);
        return;
    }
    char line[500];
    fgets(line, sizeof(line), file);
    fgets(line, sizeof(line), file);
    if (fgets(line, sizeof(line), file) == NULL) {
        return;
    }
    line[strcspn(line, "\r\n")] = '\0';
    const char* token = strtok(line, ",");
    snprintf(save_text, save_text_size, "%s", token);
    fclose(file);
}

void writeSave(const GameData* game_data) {
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }
    char file_path[21] = "user_data/saves/save";
    char file_type[5] = ".csv";
    char full_path[512] = {'\0'};
    snprintf(full_path, sizeof(full_path), "%s%s%d%s", base_path, file_path, game_data->save_index, file_type);
    normalizePath(full_path);
    FILE* file = fopen(full_path, "w");
    if (file == NULL) {
        perror("Error writing to save file");
        return;
    }
    fprintf(file, "%d\n\"\"\n", game_data->level_index);
    char save_text[100];
    setNewSaveText(save_text, sizeof(save_text));
    fprintf(file, "%s\n\"\"\n", save_text);
    for (int row = 0; row < game_data->num_map_rows; row++) {
        for (int col = 0; col < game_data->num_map_cols; col++) {
            fprintf(file, "%d", game_data->map_grid[row][col]);
            if (col < game_data->num_map_cols - 1) {
                fprintf(file, ",");
            }
        }
        fprintf(file, "\n");
    }
    fprintf(file, "\"\"\n%d\n\"\"\n", game_data->num_hit_checkpoints);
    for (int i = 0; i < game_data->num_entities; i++) {
        if (game_data->entities[i] == NULL) {
            perror("entity is null");
        }
        const Entity* entity = game_data->entities[i];
        fprintf(file, "%lf,%lf,%d,%d,%d,%d,%d,%d\n", entity->x, entity->y, entity->texture_id, entity->health,
            entity->melee_cool_down, entity->projectile_cool_down, entity->ammo_count, entity->mag_count);
    }
    if (game_data->player == NULL) {
        perror("player is null");
    }
    fprintf(file, "\"\"\n%lf,%lf,%lf,%d,", game_data->player->x, game_data->player->y,
        game_data->player->rotation, game_data->player->health);
    if (game_data->player->primary_weapon != NULL) {
        fprintf(file, "%d,%d,%d,", game_data->player->primary_weapon->weapon_id,
        game_data->player->primary_weapon->ammo_count, game_data->player->primary_weapon->mag_count);
    } else {
        fprintf(file, "%d,%d,%d,", -1, -1, -1);
    }
    if (game_data->player->secondary_weapon != NULL) {
        fprintf(file, "%d", game_data->player->secondary_weapon->weapon_id);
    } else {
        fprintf(file, "%d", -1);
    }
    fclose(file);
}

void deleteSave(const uint8_t save_index) {
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }
    char file_path[21] = "user_data/saves/save";
    char file_type[5] = ".csv";
    char full_path[512] = {'\0'};
    snprintf(full_path, sizeof(full_path), "%s%s%d%s", base_path, file_path, save_index, file_type);
    normalizePath(full_path);
    if (remove(full_path) != 0) {
        printf("Path: %s | ", full_path);
        printf("Error clearing save %d.\n", save_index);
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
            printf("Failed to allocate player.\n");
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
    snprintf(save_text, save_text_size, "%04d-%02d-%02d %02d:%02d", year, month, day, hour, min);
}