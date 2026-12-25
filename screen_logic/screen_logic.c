#include "screen_logic.h"

#include <stdlib.h>
#include "../file_handling/save_handling.h"
#include "../file_handling/map_reader.h"
#include "../painting_logic/loading_overlay_painter.h"

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Painting Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static ScreenChange paintScreenStartScreen(const ScreenData* screen_data, SDL_Renderer* renderer);

static ScreenChange paintScreenSavesScreen(const ScreenData* screen_data, SDL_Renderer* renderer);

static ScreenChange paintScreenGameScreen(const ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data);

static ScreenChange paintScreenPauseScreen(ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running);

static ScreenChange paintScreenSettingsScreen(ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running);

static ScreenChange paintScreenDeathScreen(ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Async Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static int asyncScreenChange(void* data);

static bool asyncScreenChangeFromSavesScreen(const ThreadLoadingData* args);

static bool asyncScreenChangeFromGameScreen(const ThreadLoadingData* args);

static bool asyncScreenChangeFromPauseScreen(const ThreadLoadingData* args);

static bool asyncScreenChangeFromDeathScreen(const ThreadLoadingData* args);

static void asyncTransitionCheck(ScreenData* screen_data, ScreenChange screen_change, SDL_Renderer* renderer,
        SDL_Window* window, const GameData* game_data, bool* paint_loading_overlay, bool* program_running);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Texture Loading Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool loadScreenTextures(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
    const GameData* game_data);

static bool loadScreenChangeFromStartScreen(ScreenData* screen_data);

static bool loadScreenChangeFromSavesScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
    const GameData* game_data);

static bool loadScreenChangeFromGameScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window);

static bool loadScreenChangeFromPauseScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
    const GameData* game_data);

static bool loadScreenChangeFromDeathScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
    const GameData* game_data);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initScreenData(ScreenData** screen_data, SDL_Renderer* renderer, const UserData* user_data) {
    if (screen_data == NULL) {
        SDL_Log("Failed to initialize ScreenData: ScreenData is NULL");
        return false;
    }

    *screen_data = malloc(sizeof(ScreenData));
    if (*screen_data == NULL) {
        SDL_Log("Failed to allocate ScreenData");
        SDL_Log("Failed to initialize ScreenData");
        return false;
    }

    (*screen_data)->start_screen = NULL;
    (*screen_data)->saves_screen = NULL;
    (*screen_data)->game_screen = NULL;
    (*screen_data)->pause_screen = NULL;
    (*screen_data)->settings_screen = NULL;
    (*screen_data)->death_screen = NULL;

    (*screen_data)->active_async_task = NULL;
    (*screen_data)->bg_thread = NULL;

    if (!initStartScreen(&(*screen_data)->start_screen)) {
        SDL_Log("Failed to initialize ScreenData");
        destroyScreenData(screen_data);
        return false;
    }
    if (!setStartScreenTextures((*screen_data)->start_screen, renderer)) {
        SDL_Log("Failed to initialize ScreenData");
        destroyScreenData(screen_data);
        return false;
    }

    if (!initSavesScreen(&(*screen_data)->saves_screen)) {
        SDL_Log("Failed to initialize ScreenData");
        destroyScreenData(screen_data);
        return false;
    }
    if (!setSavesScreenTextures((*screen_data)->saves_screen, renderer)) {
        SDL_Log("Failed to initialize ScreenData");
        destroyScreenData(screen_data);
        return false;
    }

    if (!initSettingsScreen(&(*screen_data)->settings_screen, user_data, (*screen_data)->prev_screen)) {
        SDL_Log("Failed to initialize ScreenData");
        destroyScreenData(screen_data);
        return false;
    }
    if (!setSettingsScreenTextures((*screen_data)->settings_screen, renderer)) {
        SDL_Log("Failed to initialize ScreenData");
        destroyScreenData(screen_data);
        return false;
    }

    (*screen_data)->current_screen = START_SCREEN;
    (*screen_data)->prev_screen = START_SCREEN;
    (*screen_data)->next_screen = NO_CHANGE;

    (*screen_data)->do_exit_animation = false;
    (*screen_data)->do_settings_exit_animation = false;
    (*screen_data)->is_loading_game = false;
    (*screen_data)->is_loading_in_background = false;

    return true;
}

void destroyScreenData(ScreenData** screen_data) {
    if (screen_data == NULL || *screen_data == NULL) return;
    if ((*screen_data)->bg_thread != NULL) {
        SDL_WaitThread((*screen_data)->bg_thread, NULL);
        (*screen_data)->bg_thread = NULL;
    }
    if ((*screen_data)->active_async_task != NULL) {
        free((*screen_data)->active_async_task);
        (*screen_data)->active_async_task = NULL;
    }
    destroyStartScreen(&(*screen_data)->start_screen);
    destroySavesScreen(&(*screen_data)->saves_screen);
    destroyGameScreen(&(*screen_data)->game_screen);
    destroyPauseScreen(&(*screen_data)->pause_screen);
    destroySettingsScreen(&(*screen_data)->settings_screen);
    destroyDeathScreen(&(*screen_data)->death_screen);
    free(*screen_data);
    *screen_data = NULL;
}

void changeScreen(ScreenData* screen_data, const ScreenChange screen_change, SDL_Renderer* renderer,
        GameData* game_data, const UserData* user_data, SDL_Window* window, bool* program_running) {
    if (screen_change == NO_CHANGE) return;
    if (screen_data->is_loading_in_background) return;
    if (screen_change == ANIMATION_FINISHED) {
        if (!loadScreenTextures(screen_data, renderer, window, game_data)) {
            *program_running = false;
            return;
        }
        screen_data->prev_screen = screen_data->current_screen;
        screen_data->current_screen = screen_data->next_screen;
        screen_data->next_screen = NO_CHANGE;
        screen_data->do_exit_animation = false;
        screen_data->do_settings_exit_animation = false;
        return;
    }
    if (screen_change == GAME_SCREEN && screen_data->current_screen == SAVES_SCREEN) {
        screen_data->is_loading_game = true;
    }
    screen_data->next_screen = screen_change;

    ThreadLoadingData* args = malloc(sizeof(ThreadLoadingData));
    if (args == NULL) {
        SDL_Log("Failed to allocate ThreadLoadingData.");
        screen_data->is_loading_game = false;
        screen_data->next_screen = NO_CHANGE;
        return;
    }
    args->screen_data = screen_data;
    args->game_data = game_data;
    args->user_data = user_data;
    args->renderer = renderer;
    args->screen_change_successful = true;
    SDL_SetAtomicInt(&args->is_done, 0);
    screen_data->next_screen = screen_change;
    screen_data->active_async_task = args;
    screen_data->is_loading_in_background = true;
    screen_data->bg_thread = SDL_CreateThread(asyncScreenChange, "GameLoadingWorker", args);
    if (screen_data->bg_thread == NULL) {
        SDL_Log("Thread creation failed. Executing synchronously.");
        asyncScreenChange(args);
    }
}

void paintScreen(const ScreenChange screen_change, const bool is_recursive, ScreenData* screen_data,
        SDL_Renderer* renderer, GameData* game_data, const UserData* user_data, SDL_Window* window,
        bool* program_running) {
    bool paint_loading_overlay = false;
    if (screen_data->is_loading_in_background && screen_data->active_async_task && !is_recursive) {
        asyncTransitionCheck(screen_data, screen_change, renderer, window, game_data, &paint_loading_overlay,
            program_running);
    }

    // clear screen
    if (!is_recursive) {
        SDL_SetRenderDrawColor(renderer, 38, 31, 28, 255);
        SDL_RenderClear(renderer);
    }

    ScreenChange screen_change_out = NO_CHANGE;
    switch (screen_change) {
        case START_SCREEN:
            screen_change_out = paintScreenStartScreen(screen_data, renderer);
            break;
        case SAVES_SCREEN:
            screen_change_out = paintScreenSavesScreen(screen_data, renderer);
            break;
        case GAME_SCREEN:
            screen_change_out = paintScreenGameScreen(screen_data, renderer, game_data, user_data);
            break;
        case PAUSE_SCREEN:
            screen_change_out = paintScreenPauseScreen(screen_data, renderer, game_data, user_data, window,
                program_running);
            break;
        case SETTINGS_SCREEN:
            screen_change_out = paintScreenSettingsScreen(screen_data, renderer, game_data, user_data, window,
                program_running);
            break;
        case DEATH_SCREEN:
            screen_change_out = paintScreenDeathScreen(screen_data, renderer, game_data, user_data, window,
                program_running);
            break;
        default:
            break;
    }
    if (paint_loading_overlay) {
        paintLoadingOverlay(renderer);
    }
    if (!is_recursive) {
        changeScreen(screen_data, screen_change_out, renderer, game_data, user_data, window, program_running);
    }
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void mousePressed(const ScreenData* screen_data, const SDL_FPoint pt, const GameData* game_data) {
    switch (screen_data->current_screen) {
        case START_SCREEN:
            startScreenMousePressed(screen_data->start_screen, pt);
            break;
        case SAVES_SCREEN:
            savesScreenMousePressed(screen_data->saves_screen, pt);
            break;
        case GAME_SCREEN:
            gameScreenMousePressed(screen_data->game_screen, pt, game_data);
            break;
        case PAUSE_SCREEN:
            pauseScreenMousePressed(screen_data->pause_screen, pt);
            break;
        case SETTINGS_SCREEN:
            settingsScreenMousePressed(screen_data->settings_screen, pt);
            break;
        case DEATH_SCREEN:
            deathScreenMousePressed(screen_data->death_screen, pt);
            break;
        default:
            break;
    }
}

void mouseReleased(ScreenData* screen_data, const SDL_FPoint pt, SDL_Renderer* renderer, bool* program_running,
        GameData** game_data, UserData* user_data, SDL_Window* window) {
    ScreenChange screen_change = NO_CHANGE;
    switch (screen_data->current_screen) {
        case START_SCREEN:
            screen_change = startScreenMouseReleased(screen_data->start_screen, pt, program_running);
            break;
        case SAVES_SCREEN:
            screen_change = savesScreenMouseReleased(screen_data->saves_screen, pt, *game_data, program_running);
            break;
        case GAME_SCREEN:
            screen_change = gameScreenMouseReleased(screen_data->game_screen, pt, *game_data, window);
            break;
        case PAUSE_SCREEN:
            screen_change = pauseScreenMouseReleased(screen_data->pause_screen, pt, game_data, program_running);
            break;
        case SETTINGS_SCREEN:
            screen_change = settingsScreenMouseReleased(screen_data->settings_screen, pt, user_data, window);
            break;
        case DEATH_SCREEN:
            screen_change = deathScreenMouseReleased(screen_data->death_screen, pt, game_data, program_running);
            break;
        default:
            break;
    }
    changeScreen(screen_data, screen_change, renderer, *game_data, user_data, window, program_running);
}

void mouseClicked(const ScreenData* screen_data, const SDL_FPoint pt, GameData* game_data) {
    switch (screen_data->current_screen) {
        case GAME_SCREEN:
            gameScreenMouseClicked(screen_data->game_screen, pt, game_data);
            break;
        default:
            break;
    }
}

void mouseDragged(const ScreenData* screen_data, const SDL_FPoint screen_pt, const GameData* game_data,
        UserData* user_data) {
    switch (screen_data->current_screen) {
        case START_SCREEN:
            startScreenMouseDragged(screen_data->start_screen, screen_pt);
            break;
        case SAVES_SCREEN:
            savesScreenMouseDragged(screen_data->saves_screen, screen_pt);
            break;
        case GAME_SCREEN:
            gameScreenMouseDragged(screen_data->game_screen, screen_pt, game_data, user_data);
            break;
        case PAUSE_SCREEN:
            pauseScreenMouseDragged(screen_data->pause_screen, screen_pt);
            break;
        case SETTINGS_SCREEN:
            settingsScreenMouseDragged(screen_data->settings_screen, screen_pt, user_data);
            break;
        case DEATH_SCREEN:
            deathScreenMouseDragged(screen_data->death_screen, screen_pt);
            break;
        default:
            break;
    }
}

void mouseMoved(const ScreenData* screen_data, const SDL_FPoint pt, const GameData* game_data,
        const UserData* user_data) {
    switch (screen_data->current_screen) {
        case START_SCREEN:
            startScreenMouseMoved(screen_data->start_screen, pt);
            break;
        case SAVES_SCREEN:
            savesScreenMouseMoved(screen_data->saves_screen, pt);
            break;
        case GAME_SCREEN:
            gameScreenMouseMoved(screen_data->game_screen, pt, game_data, user_data);
            break;
        case PAUSE_SCREEN:
            pauseScreenMouseMoved(screen_data->pause_screen, pt);
            break;
        case SETTINGS_SCREEN:
            settingsScreenMouseMoved(screen_data->settings_screen, pt);
            break;
        case DEATH_SCREEN:
            deathScreenMouseMoved(screen_data->death_screen, pt);
            break;
        default:
            break;
    }
}

void keyPressed(const ScreenData* screen_data, const SDL_Keycode keycode, const GameData* game_data) {
    if (screen_data->current_screen == GAME_SCREEN) {
        gameScreenKeyPressed(keycode, game_data);
    }
}

void keyReleased(const ScreenData* screen_data, const SDL_Keycode keycode, const GameData* game_data) {
    if (screen_data->current_screen == GAME_SCREEN) {
        gameScreenKeyReleased(keycode, game_data);
    }
}

void keyClicked(ScreenData* screen_data, const SDL_Keycode keycode, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running) {
    ScreenChange screen_change = NO_CHANGE;
    if (screen_data->current_screen == GAME_SCREEN) {
        screen_change = gameScreenKeyClicked(keycode, game_data);
    }
    changeScreen(screen_data, screen_change, renderer, game_data, user_data, window, program_running);
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Painting Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

static ScreenChange paintScreenStartScreen(const ScreenData* screen_data, SDL_Renderer* renderer) {
    if (screen_data->start_screen == NULL) return NO_CHANGE;
    return paintStartScreen(screen_data->start_screen, renderer);
}

static ScreenChange paintScreenSavesScreen(const ScreenData* screen_data, SDL_Renderer* renderer) {
    if (screen_data->saves_screen == NULL) return NO_CHANGE;
    return paintSavesScreen(screen_data->saves_screen, renderer);
}

static ScreenChange paintScreenGameScreen(const ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data) {
    if (screen_data->game_screen == NULL) return NO_CHANGE;
    return paintGameScreen(screen_data->game_screen, renderer, game_data, user_data);
}

static ScreenChange paintScreenPauseScreen(ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running) {
    if (screen_data->pause_screen == NULL) return NO_CHANGE;

    if (screen_data->pause_screen->do_entrance_animation && screen_data->current_screen != SETTINGS_SCREEN) {
        paintScreen(screen_data->prev_screen, true, screen_data, renderer, game_data, user_data, window,
            program_running);
    } else if (screen_data->do_exit_animation && screen_data->current_screen != SETTINGS_SCREEN) {
        paintScreen(screen_data->next_screen, true, screen_data, renderer, game_data, user_data, window,
            program_running);
    }

    return paintPauseScreen(screen_data->pause_screen, renderer, &screen_data->do_exit_animation);
}

static ScreenChange paintScreenSettingsScreen(ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running) {
    if (screen_data->settings_screen == NULL) return NO_CHANGE;

    if (screen_data->settings_screen->do_entrance_animation || screen_data->do_settings_exit_animation) {
        paintScreen(screen_data->settings_screen->prev_screen_change, true, screen_data, renderer, game_data,
            user_data, window, program_running);
    }

    return paintSettingsScreen(screen_data->settings_screen, renderer, &screen_data->do_settings_exit_animation);
}

static ScreenChange paintScreenDeathScreen(ScreenData* screen_data, SDL_Renderer* renderer, GameData* game_data,
        const UserData* user_data, SDL_Window* window, bool* program_running) {
    if (screen_data->death_screen == NULL) return NO_CHANGE;

    if (screen_data->death_screen->do_entrance_animation) {
        paintScreen(screen_data->prev_screen, true, screen_data, renderer, game_data, user_data, window,
            program_running);
    }
    if (screen_data->do_exit_animation && screen_data->current_screen != SETTINGS_SCREEN) {
        paintScreen(screen_data->next_screen, true, screen_data, renderer, game_data, user_data, window,
            program_running);
    }

    return paintDeathScreen(screen_data->death_screen, renderer, &screen_data->do_exit_animation);
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Async Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

static int asyncScreenChange(void* data) {
    ThreadLoadingData* args = data;
    switch (args->screen_data->current_screen) {
        case SAVES_SCREEN:
            args->screen_change_successful = asyncScreenChangeFromSavesScreen(args);
            break;
        case GAME_SCREEN:
            args->screen_change_successful = asyncScreenChangeFromGameScreen(args);
            break;
        case PAUSE_SCREEN:
            args->screen_change_successful = asyncScreenChangeFromPauseScreen(args);
            break;
        case DEATH_SCREEN:
            args->screen_change_successful = asyncScreenChangeFromDeathScreen(args);
            break;
        default:
            break;
    }
    if (!args->screen_change_successful) {
        SDL_Log("Error completing asynchronous screen change.");
    }
    SDL_SetAtomicInt(&args->is_done, 1);
    return 0;
}

static bool asyncScreenChangeFromSavesScreen(const ThreadLoadingData* args) {
    if (args->screen_data->next_screen == START_SCREEN) {
        if (!initSettingsScreen(&args->screen_data->settings_screen, args->user_data, args->screen_data->next_screen))
            return false;
        return true;
    }
    if (args->screen_data->next_screen == GAME_SCREEN) {
        args->game_data->level_index = getLevelIndex(args->game_data->save_index);
        readMap(args->game_data);
        loadSave(args->game_data);
        writeSave(args->game_data);
        if (!initGameScreen(&args->screen_data->game_screen, args->game_data)) {
            return false;
        }
        if (!initDeathScreen(&args->screen_data->death_screen)) {
            destroyGameScreen(&args->screen_data->game_screen);
            return false;
        }
        if (!initPauseScreen(&args->screen_data->pause_screen)) {
            destroyGameScreen(&args->screen_data->game_screen);
            destroyDeathScreen(&args->screen_data->death_screen);
            return false;
        }
        return true;
    }
    return false;
}

static bool asyncScreenChangeFromGameScreen(const ThreadLoadingData* args) {
    if (args->screen_data->next_screen == PAUSE_SCREEN || args->screen_data->next_screen == DEATH_SCREEN) {
        if (!initSettingsScreen(&args->screen_data->settings_screen, args->user_data, args->screen_data->next_screen)) {
            return false;
        }
        if (!initStartScreen(&args->screen_data->start_screen)) {
            destroySettingsScreen(&args->screen_data->settings_screen);
            return false;
        }
        return true;
    }
    return false;
}

static bool asyncScreenChangeFromPauseScreen(const ThreadLoadingData* args) {
    if (args->screen_data->next_screen == START_SCREEN) {
        if (!initSavesScreen(&args->screen_data->saves_screen)) return false;
        return true;
    }
    if (args->screen_data->next_screen == GAME_SCREEN) {
        if (!initDeathScreen(&args->screen_data->death_screen)) return false;
        return true;
    }
    if (args->screen_data->next_screen == SETTINGS_SCREEN) {
        return true;
    }
    return false;
}

static bool asyncScreenChangeFromDeathScreen(const ThreadLoadingData* args) {
    if (args->screen_data->next_screen == START_SCREEN) {
        if (!initSavesScreen(&args->screen_data->saves_screen)) return false;
        return true;
    }
    if (args->screen_data->next_screen == GAME_SCREEN) {
        if (!initPauseScreen(&args->screen_data->pause_screen)) return false;
        return true;
    }
    if (args->screen_data->next_screen == SETTINGS_SCREEN) {
        return true;
    }
    return false;
}

static void asyncTransitionCheck(ScreenData* screen_data, const ScreenChange screen_change, SDL_Renderer* renderer,
        SDL_Window* window, const GameData* game_data, bool* paint_loading_overlay, bool* program_running) {
    if (SDL_GetAtomicInt(&screen_data->active_async_task->is_done)) {
        // wait and merge threads
        if (screen_data->bg_thread != NULL) {
            SDL_WaitThread(screen_data->bg_thread, NULL);
            screen_data->bg_thread = NULL;
        }
        // screen change failure
        if (!screen_data->active_async_task->screen_change_successful) {
            SDL_Log("Asynchronous screen initialization failed.");
            free(screen_data->active_async_task);
            screen_data->active_async_task = NULL;
            screen_data->bg_thread = NULL;
            screen_data->is_loading_in_background = false;
            *program_running = false;
            return;
        }
        // animate or commit post-async screen change
        if ((screen_data->current_screen == PAUSE_SCREEN || screen_data->current_screen == DEATH_SCREEN) &&
                screen_data->next_screen != SETTINGS_SCREEN) {
            screen_data->do_exit_animation = true;
        } else if (screen_data->current_screen == SETTINGS_SCREEN) {
            screen_data->do_settings_exit_animation = true;
        } else {
            if (!loadScreenTextures(screen_data, renderer, window, game_data)) {
                SDL_Log("Asynchronous screen texture initialization failed.");
                free(screen_data->active_async_task);
                screen_data->active_async_task = NULL;
                screen_data->bg_thread = NULL;
                screen_data->is_loading_in_background = false;
                *program_running = false;
                return;
            }
            screen_data->prev_screen = screen_data->current_screen;
            screen_data->current_screen = screen_data->next_screen;
            screen_data->next_screen = NO_CHANGE;
        }
        // from saves to game
        if (screen_data->prev_screen == SAVES_SCREEN && screen_data->current_screen == GAME_SCREEN) {
            screen_data->is_loading_game = false;
            resetLoadingOverlay();
        }
        // reset screen change resources
        free(screen_data->active_async_task);
        screen_data->active_async_task = NULL;
        screen_data->is_loading_in_background = false;
    } else if (screen_change == SAVES_SCREEN && screen_data->is_loading_game) {
        *paint_loading_overlay = true;
    }
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Texture Loading Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool loadScreenTextures(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
        const GameData* game_data) {
    bool success = true;
    switch (screen_data->current_screen) {
        case START_SCREEN:
            success = loadScreenChangeFromStartScreen(screen_data);
            break;
        case SAVES_SCREEN:
            success = loadScreenChangeFromSavesScreen(screen_data, renderer, window, game_data);
            break;
        case GAME_SCREEN:
            success = loadScreenChangeFromGameScreen(screen_data, renderer, window);
            break;
        case PAUSE_SCREEN:
            success = loadScreenChangeFromPauseScreen(screen_data, renderer, window, game_data);
            break;
        case DEATH_SCREEN:
            success = loadScreenChangeFromDeathScreen(screen_data, renderer, window, game_data);
            break;
        default:
            break;
    }
    if (!success) {
        SDL_Log("Error loading screen textures");
    }
    return success;
}

static bool loadScreenChangeFromStartScreen(ScreenData* screen_data) {
    if (screen_data->next_screen == SAVES_SCREEN) {
        destroySettingsScreen(&screen_data->settings_screen);
    }
    return true;
}

static bool loadScreenChangeFromSavesScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
        const GameData* game_data) {
    if (screen_data->next_screen == START_SCREEN) {
        if (!setSettingsScreenTextures(screen_data->settings_screen, renderer)) return false;
    } else if (screen_data->next_screen == GAME_SCREEN) {
        resetEntityClocks(game_data);
        destroyStartScreen(&screen_data->start_screen);
        destroySavesScreen(&screen_data->saves_screen);
        if (!setGameScreenTextures(screen_data->game_screen, renderer)) return false;
        if (!setPauseScreenTextures(screen_data->pause_screen, renderer)) return false;
        if (!setDeathScreenTextures(screen_data->death_screen, renderer)) return false;
        if (!SDL_SetWindowRelativeMouseMode(window, true)) {
            SDL_Log("Could not enable relative mouse mode: %s", SDL_GetError());
        }
    }
    return true;
}

static bool loadScreenChangeFromGameScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window) {
    if (screen_data->next_screen == PAUSE_SCREEN) {
        destroyDeathScreen(&screen_data->death_screen);
        if (!setSettingsScreenTextures(screen_data->settings_screen, renderer)) return false;
        if (!setStartScreenTextures(screen_data->start_screen, renderer)) return false;
    } else if (screen_data->next_screen == DEATH_SCREEN) {
        destroyPauseScreen(&screen_data->pause_screen);
        if (!setSettingsScreenTextures(screen_data->settings_screen, renderer)) return false;
        if (!setStartScreenTextures(screen_data->start_screen, renderer)) return false;
    }
    if (!SDL_SetWindowRelativeMouseMode(window, false)) {
        SDL_Log("Could not enable relative mouse mode: %s", SDL_GetError());
    }
    return true;
}

static bool loadScreenChangeFromPauseScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
        const GameData* game_data) {
    if (screen_data->next_screen == GAME_SCREEN) {
        resetEntityClocks(game_data);
        destroySettingsScreen(&screen_data->settings_screen);
        destroyStartScreen(&screen_data->start_screen);
        if (!setDeathScreenTextures(screen_data->death_screen, renderer)) return false;
        if (!SDL_SetWindowRelativeMouseMode(window, true)) {
            SDL_Log("Could not enable relative mouse mode: %s", SDL_GetError());
        }
    } else if (screen_data->next_screen == START_SCREEN) {
        destroyPauseScreen(&screen_data->pause_screen);
        destroyGameScreen(&screen_data->game_screen);
        if (!setSavesScreenTextures(screen_data->saves_screen, renderer)) return false;
        screen_data->settings_screen->prev_screen_change = START_SCREEN;
    }
    return true;
}

static bool loadScreenChangeFromDeathScreen(ScreenData* screen_data, SDL_Renderer* renderer, SDL_Window* window,
        const GameData* game_data) {
    if (screen_data->next_screen == GAME_SCREEN) {
        resetEntityClocks(game_data);
        destroySettingsScreen(&screen_data->settings_screen);
        destroyStartScreen(&screen_data->start_screen);
        if (!setPauseScreenTextures(screen_data->pause_screen, renderer)) return false;
        if (!SDL_SetWindowRelativeMouseMode(window, true)) {
            SDL_Log("Could not enable relative mouse mode: %s", SDL_GetError());
        }
    } else if (screen_data->next_screen == START_SCREEN) {
        destroyDeathScreen(&screen_data->death_screen);
        destroyGameScreen(&screen_data->game_screen);
        if (!setSavesScreenTextures(screen_data->saves_screen, renderer)) return false;
        screen_data->settings_screen->prev_screen_change = START_SCREEN;
    }
    return true;
}