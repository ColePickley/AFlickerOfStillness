#include "user_data_handling.h"

#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include <limits.h>

void loadUserData(UserData *user_data) {
    if (user_data == NULL) {
        return;
    }

    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }

    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%suser_data/settings/settings.csv", base_path);
    normalizePath(target_dir);

    size_t file_size = 0;
    char *file_data = (char *)SDL_LoadFile(target_dir, &file_size);
    if (file_data == NULL) {
        SDL_Log("Error loading settings file '%s': %s", target_dir, SDL_GetError());
        return;
    }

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

        if (*line == '\0') {
            line = next_line;
            continue;
        }

        char *saveptr = NULL;
        const char *token = SDL_strtok_r(line, ",", &saveptr);
        int token_num = 0;

        while (token != NULL) {
            char *end_token = NULL;
            const long token_as_long = SDL_strtol(token, &end_token, 10);

            if (end_token == token || *end_token != '\0' || token_as_long < INT_MIN || token_as_long > INT_MAX) {
                SDL_Log("Invalid setting value '%s' in settings.csv", token);
                SDL_free(file_data);
                return;
            }

            const int token_as_int = (int)token_as_long;
            switch (token_num) {
                case 0:
                    user_data->frame_rate_cap = token_as_int;
                    break;
                case 1:
                    user_data->fullscreen = token_as_int;
                    break;
                case 2:
                    user_data->graphics_quality = token_as_int;
                    break;
                case 3:
                    user_data->sensitivity = token_as_int;
                    break;
                default:
                    break;
            }

            token = SDL_strtok_r(NULL, ",", &saveptr);
            token_num += 1;
        }

        line = next_line;
    }

    SDL_free(file_data);
}

void saveUserData(const UserData *user_data) {
    if (user_data == NULL) {
        return;
    }

    const char *base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return;
    }

    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%suser_data/settings/settings.csv", base_path);
    normalizePath(target_dir);

    SDL_IOStream *file = SDL_IOFromFile(target_dir, "w");
    if (file == NULL) {
        SDL_Log("Error writing settings file '%s': %s", target_dir, SDL_GetError());
        return;
    }

    SDL_IOprintf(file, "%d,%d,%d,%d\n",
                 user_data->frame_rate_cap,
                 user_data->fullscreen,
                 user_data->graphics_quality,
                 user_data->sensitivity);

    SDL_CloseIO(file);
}