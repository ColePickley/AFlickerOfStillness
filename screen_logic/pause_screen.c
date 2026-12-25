#include "pause_screen.h"

#include "../functions.h"
#include "../file_handling/map_reader.h"
#include "../file_handling/save_handling.h"
#include <stdlib.h>
#include <SDL3_image/SDL_image.h>

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Helper Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool setPauseScreenSurfaces(const PauseScreen* pause_screen);

static bool setPauseScreenButtons(PauseScreen* pause_screen);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initPauseScreen(PauseScreen** pause_screen) {
    if (pause_screen == NULL) {
        SDL_Log("Failed to initialize PauseScreen: PauseScreen is NULL");
        return false;
    }

    *pause_screen = malloc(sizeof(PauseScreen));
    if (*pause_screen == NULL) {
        SDL_Log("Failed to allocate PauseScreen.");
        SDL_Log("Failed to initialize PauseScreen.");
        return false;
    }

    (*pause_screen)->textures = malloc(sizeof(PauseScreenTextures));
    if ((*pause_screen)->textures == NULL) {
        SDL_Log("Failed to allocate PauseScreenTextures.");
        SDL_Log("Failed to initialize PauseScreen.");
        free(*pause_screen);
        *pause_screen = NULL;
        return false;
    }
    (*pause_screen)->surfaces = malloc(sizeof(PauseScreenSurfaces));
    if ((*pause_screen)->surfaces == NULL) {
        SDL_Log("Failed to allocate PauseScreenSurfaces.");
        SDL_Log("Failed to initialize PauseScreen.");
        free((*pause_screen)->textures);
        free(*pause_screen);
        *pause_screen = NULL;
        return false;
    }

    for (int i = 0; i < 24; i++) {
        (*pause_screen)->surfaces->background_surfaces[i] = NULL;
        (*pause_screen)->textures->background_textures[i] = NULL;
    }
    (*pause_screen)->resume_button = NULL;
    (*pause_screen)->last_checkpoint_button = NULL;
    (*pause_screen)->restart_level_button = NULL;
    (*pause_screen)->settings_button = NULL;
    (*pause_screen)->exit_button = NULL;

    if (!setPauseScreenSurfaces(*pause_screen)) {
        SDL_Log("Failed to initialize PauseScreen.");
        destroyPauseScreen(pause_screen);
        return false;
    }
    if (!setPauseScreenButtons(*pause_screen)) {
        SDL_Log("Failed to initialize PauseScreen.");
        destroyPauseScreen(pause_screen);
        return false;
    }

    (*pause_screen)->last_paint_time = 0;
    (*pause_screen)->do_entrance_animation = false;
    (*pause_screen)->animation_state = 0.0f;
    (*pause_screen)->animation_speed = 0.0f;
    return true;
}

bool setPauseScreenTextures(const PauseScreen* pause_screen, SDL_Renderer* renderer) {
    for (int i = 0; i < 24; i++) {
        pause_screen->textures->background_textures[i] =
            SDL_CreateTextureFromSurface(renderer, pause_screen->surfaces->background_surfaces[i]);
        if (!pause_screen->textures->background_textures[i]) {
            SDL_Log("Failed to create texture: %s", SDL_GetError());
            for (int j = 0; j < i; j++) {
                SDL_DestroyTexture(pause_screen->textures->background_textures[j]);
                pause_screen->textures->background_textures[j] = NULL;
            }
            for (int j = i; j < 24; j++) {
                SDL_DestroySurface(pause_screen->surfaces->background_surfaces[j]);
                pause_screen->surfaces->background_surfaces[j] = NULL;
            }
            return false;
        }
        SDL_DestroySurface(pause_screen->surfaces->background_surfaces[i]);
        pause_screen->surfaces->background_surfaces[i] = NULL;
    }
    return true;
}

void destroyPauseScreen(PauseScreen** pause_screen) {
    if (pause_screen == NULL || *pause_screen == NULL) return;
    destroyButton(&(*pause_screen)->resume_button);
    destroyButton(&(*pause_screen)->last_checkpoint_button);
    destroyButton(&(*pause_screen)->restart_level_button);
    destroyButton(&(*pause_screen)->settings_button);
    destroyButton(&(*pause_screen)->exit_button);
    if ((*pause_screen)->textures != NULL) {
        for (int i = 0; i < 24; i++) {
            if ((*pause_screen)->textures->background_textures[i] != NULL) {
                SDL_DestroyTexture((*pause_screen)->textures->background_textures[i]);
            }
        }
        free((*pause_screen)->textures);
        (*pause_screen)->textures = NULL;
    }
    if ((*pause_screen)->surfaces != NULL) {
        for (int i = 0; i < 24; i++) {
            if ((*pause_screen)->surfaces->background_surfaces[i] != NULL) {
                SDL_DestroySurface((*pause_screen)->surfaces->background_surfaces[i]);
            }
        }
        free((*pause_screen)->surfaces);
        (*pause_screen)->surfaces = NULL;
    }
    free(*pause_screen);
    *pause_screen = NULL;
}

void shuffleBackgroundTextures(SDL_Texture* (*textures)[24]) {
    for (int i = 23; i > 0; i--) {
        const size_t j = randInt() % (i + 1);
        SDL_Texture* temp = (*textures)[i];
        (*textures)[i] = (*textures)[j];
        (*textures)[j] = temp;
    }
}

void shuffleTextureSet(SDL_Texture* (*textures)[12]) {
    for (int i = 11; i > 0; i--) {
        const size_t j = randInt() % (i + 1);
        SDL_Texture* temp = (*textures)[i];
        (*textures)[i] = (*textures)[j];
        (*textures)[j] = temp;
    }
}

ScreenChange paintPauseScreen(PauseScreen* pause_screen, SDL_Renderer* renderer, bool* do_exit_animation) {
    ScreenChange screen_change = NO_CHANGE;

    /*
     * checking for entrance animation
     */

    if (pause_screen->last_paint_time == 0) {
        pause_screen->last_paint_time = SDL_GetTicks();
        pause_screen->do_entrance_animation = true;
        pause_screen->animation_speed = 2.0f;
        pause_screen->animation_state = 0.0f;
        shuffleBackgroundTextures(&pause_screen->textures->background_textures);
        for (int i = 0; i < 12; i++) {
            pause_screen->textures->texture_set_1[i] = pause_screen->textures->background_textures[i];
            pause_screen->textures->texture_set_2[i] = pause_screen->textures->background_textures[i + 12];
        }
    }

    /*
     * drawing background
     */

    for (int i = 0; i < 12; i++) {
        float animation_adjustment = 1.0f;
        if (i / 4 == 1) {
            animation_adjustment *= -1.0f;
        }
        SDL_FRect rect = {
            .x = (float) (int) ((float) i / 4.0f) * BACKGROUND_TEXTURE_WIDTH,
            .y = (float) (i % 4) * BACKGROUND_TEXTURE_HEIGHT + animation_adjustment * pause_screen->animation_state,
            .w = BACKGROUND_TEXTURE_WIDTH,
            .h = BACKGROUND_TEXTURE_HEIGHT
        };
        if (pause_screen->do_entrance_animation) {
            rect.y -= animation_adjustment * BACKGROUND_TEXTURE_HEIGHT * 4;
        }
        SDL_Texture* bottom_texture = pause_screen->textures->texture_set_1[i];
        SDL_RenderTexture(renderer, bottom_texture, NULL, &rect);
        rect.y -= animation_adjustment * BACKGROUND_TEXTURE_HEIGHT * 4;
        SDL_Texture* top_texture = pause_screen->textures->texture_set_2[i];
        SDL_RenderTexture(renderer, top_texture, NULL, &rect);
    }

    /*
     * painting buttons
     */

    if (!*do_exit_animation && !pause_screen->do_entrance_animation) {
        paintLabel(renderer, pause_screen->resume_button->label);
        paintLabel(renderer, pause_screen->last_checkpoint_button->label);
        paintLabel(renderer, pause_screen->restart_level_button->label);
        paintLabel(renderer, pause_screen->settings_button->label);
        paintLabel(renderer, pause_screen->exit_button->label);
    }

    /*
     * adjusting animation
     */

    if (*do_exit_animation) {
        pause_screen->animation_speed = 2.0f;
    }
    const uint64_t time_elapsed = SDL_GetTicks() - pause_screen->last_paint_time;
    pause_screen->animation_state += (float) time_elapsed * pause_screen->animation_speed;
    if (pause_screen->animation_state > 1084.5f && !*do_exit_animation) {
        while (pause_screen->animation_state > 1084.5f) {
            pause_screen->animation_state -= 1084.5f;
        }
        if (pause_screen->do_entrance_animation) {
            pause_screen->do_entrance_animation = false;
            pause_screen->animation_speed = 0.15f;
        } else {
            for (int i = 0; i < 12; i++) {
                SDL_Texture* temp = pause_screen->textures->texture_set_1[i];
                pause_screen->textures->texture_set_1[i] = pause_screen->textures->texture_set_2[i];
                pause_screen->textures->texture_set_2[i] = temp;
            }
            shuffleTextureSet(&pause_screen->textures->texture_set_2);
        }
    }

    if (pause_screen->animation_state >= 2169.0f + 50.0f) {
        *do_exit_animation = false;
        pause_screen->last_paint_time = 0;
        screen_change = ANIMATION_FINISHED;
    }

    /*
     * recording the end time for the next animation cycle
     */

    if (pause_screen->last_paint_time != 0) {
        pause_screen->last_paint_time = SDL_GetTicks();
    }

    return screen_change;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void pauseScreenMousePressed(const PauseScreen* pause_screen, const SDL_FPoint mouse_pos) {
    if (buttonPressCheck(pause_screen->resume_button, mouse_pos)) return;
    if (buttonPressCheck(pause_screen->last_checkpoint_button, mouse_pos)) return;
    if (buttonPressCheck(pause_screen->restart_level_button, mouse_pos)) return;
    if (buttonPressCheck(pause_screen->settings_button, mouse_pos)) return;
    buttonPressCheck(pause_screen->exit_button, mouse_pos);
}

ScreenChange pauseScreenMouseReleased(const PauseScreen* pause_screen, const SDL_FPoint mouse_pos,
        GameData** game_data, bool* program_running) {
    ScreenChange screen_change = NO_CHANGE;
    if (buttonReleaseCheck(pause_screen->resume_button, mouse_pos)) {
        screen_change = GAME_SCREEN;
    }
    if (buttonReleaseCheck(pause_screen->last_checkpoint_button, mouse_pos)) {
        screen_change = GAME_SCREEN;
        const uint8_t save_index = (*game_data)->save_index;
        const uint8_t level_index = (*game_data)->level_index;
        destroyGameData(game_data);
        if (!initGameData(game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
        (*game_data)->save_index = save_index;
        (*game_data)->level_index = level_index;
        if (!readMap(*game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
        if (!loadSave(*game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
    }
    if (buttonReleaseCheck(pause_screen->restart_level_button, mouse_pos)) {
        screen_change = GAME_SCREEN;
        const uint8_t save_index = (*game_data)->save_index;
        const uint8_t level_index = (*game_data)->level_index;
        destroyGameData(game_data);
        if (!initGameData(game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
        (*game_data)->save_index = save_index;
        (*game_data)->level_index = level_index;
        if (!readMap(*game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
        writeSave(*game_data);
        if (!loadSave(*game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
    }
    if (buttonReleaseCheck(pause_screen->settings_button, mouse_pos)) {
        screen_change = SETTINGS_SCREEN;
    }
    if (buttonReleaseCheck(pause_screen->exit_button, mouse_pos)) {
        screen_change = START_SCREEN;
        destroyGameData(game_data);
        if (!initGameData(game_data)) {
            *program_running = false;
            return NO_CHANGE;
        }
    }
    return screen_change;
}

void pauseScreenMouseDragged(const PauseScreen* pause_screen, const SDL_FPoint mouse_pos) {
    buttonMouseDragCheck(pause_screen->resume_button, mouse_pos);
    buttonMouseDragCheck(pause_screen->last_checkpoint_button, mouse_pos);
    buttonMouseDragCheck(pause_screen->restart_level_button, mouse_pos);
    buttonMouseDragCheck(pause_screen->settings_button, mouse_pos);
    buttonMouseDragCheck(pause_screen->exit_button, mouse_pos);
}

void pauseScreenMouseMoved(const PauseScreen* pause_screen, const SDL_FPoint mouse_pos) {

}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Helper functions
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool setPauseScreenSurfaces(const PauseScreen* pause_screen) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        SDL_Log("Failed to set PauseScreen surfaces");
        return false;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/textures/pause_screen/background_img",
        base_path);
    // set surfaces
    for (int i = 0; i < 24; i++) {
        char file_type[5] = ".png";
        char full_path[512];
        SDL_snprintf(full_path, sizeof(full_path), "%s%d%s", target_dir, i + 1, file_type);
        pause_screen->surfaces->background_surfaces[i] = IMG_Load(full_path);
        if (!pause_screen->surfaces->background_surfaces[i]) {
            SDL_Log("Failed to load image: %s", SDL_GetError());
            SDL_Log("Failed to set PauseScreen surfaces");
            for (int j = 0; j < i; j++) {
                SDL_DestroySurface(pause_screen->surfaces->background_surfaces[j]);
                pause_screen->surfaces->background_surfaces[j] = NULL;
            }
            return false;
        }
    }
    return true;
}

static bool setPauseScreenButtons(PauseScreen* pause_screen) {
    //consistent data
    const float x = (WINDOW_WIDTH - 800.0f) / 2.0f;
    const float y = 90.0f;
    const float width = 800.0f;
    const float height = 120.0f;
    const float spacing = 30.0f;
    const SDL_Color fill_color = {.r = 75, .g = 50, .b = 50, .a = 100};
    const LabelStyleData style_data = {
        .border_thickness = 10,
        .bevel_radius = 30,
        .border_color = {.r = 255, .g = 255, .b = 255, .a = 100}
    };
    const float font_size = 70.0f;
    const float line_spacing = 0.0f;
    const float vertical_text_margin = 0.0f; const float horizontal_text_margin = 0.0f;
    const int vertical_text_alignment = ALIGN_CENTER; const int horizontal_text_alignment = ALIGN_CENTER;
    const SDL_Color text_color = {.r = 255, .g = 255, .b = 255, .a = 100};

    const SDL_Color click_color = {.r = 100, .g = 0, .b = 0, .a = 100};
    const ButtonColorData color_data = {
        .boarder_click_color = click_color,
        .boarder_idle_color = style_data.border_color,
        .text_click_color = click_color,
        .text_idle_color = text_color,
        .fill_click_color = fill_color,
        .fill_idle_color = fill_color,
    };
    //Resume button
    LabelTextData resume_label_text_data;
    const char* play_label_text = "Resume";
    setLabelTextData(&resume_label_text_data, play_label_text, FONT_KLARISSA, font_size, line_spacing,
        vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* resume_label = NULL;
    if (!initLabel(&resume_label, (SDL_FRect) {.x = x, .y = y, .w = width, .h = height}, fill_color, style_data,
            resume_label_text_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        return false;
    }
    if (!initButton(&pause_screen->resume_button, resume_label, color_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyLabel(&resume_label);
        return false;
    }
    //Last checkpoint button
    LabelTextData last_checkpoint_label_text_data;
    const char* last_checkpoint_label_text = "Last Checkpoint";
    setLabelTextData(&last_checkpoint_label_text_data, last_checkpoint_label_text, FONT_KLARISSA, font_size,
        line_spacing, vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment,
        text_color);
    Label* last_checkpoint_label = NULL;
    if (!initLabel(&last_checkpoint_label, (SDL_FRect) {.x = x, .y = y + height + spacing, .w = width, .h = height},
            fill_color, style_data, last_checkpoint_label_text_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        return false;
    }
    if (!initButton(&pause_screen->last_checkpoint_button, last_checkpoint_label, color_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyLabel(&last_checkpoint_label);
        return false;
    }
    //Restart level button
    LabelTextData restart_level_label_text_data;
    const char* restart_level_label_text = "Restart Level";
    setLabelTextData(&restart_level_label_text_data, restart_level_label_text, FONT_KLARISSA, font_size,
        line_spacing, vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment,
        text_color);
    Label* restart_level_label = NULL;
    if (!initLabel(&restart_level_label, (SDL_FRect) {.x = x, .y = y + (height + spacing) * 2, .w = width, .h = height},
            fill_color, style_data, restart_level_label_text_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyButton(&pause_screen->last_checkpoint_button);
        return false;
    }
    if (!initButton(&pause_screen->restart_level_button, restart_level_label, color_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyButton(&pause_screen->last_checkpoint_button);
        destroyLabel(&restart_level_label);
        return false;
    }
    //Settings button
    LabelTextData settings_label_text_data;
    const char* settings_label_text = "Settings";
    setLabelTextData(&settings_label_text_data, settings_label_text, FONT_KLARISSA, font_size, line_spacing,
        vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* settings_label = NULL;
    if (!initLabel(&settings_label, (SDL_FRect) {.x = x, .y = y + (height + spacing) * 3, .w = width, .h = height},
            fill_color, style_data, settings_label_text_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyButton(&pause_screen->last_checkpoint_button);
        destroyButton(&pause_screen->restart_level_button);
        return false;
    }
    if (!initButton(&pause_screen->settings_button, settings_label, color_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyButton(&pause_screen->last_checkpoint_button);
        destroyButton(&pause_screen->restart_level_button);
        destroyLabel(&settings_label);
        return false;
    }
    //Exit button
    LabelTextData exit_text_data;
    const char* exit_text = "Exit";
    setLabelTextData(&exit_text_data, exit_text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* exit_label = NULL;
    if (!initLabel(&exit_label, (SDL_FRect) {.x = x, .y = y + (height + spacing) * 4, .w = width, .h = height},
            fill_color, style_data, exit_text_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyButton(&pause_screen->last_checkpoint_button);
        destroyButton(&pause_screen->restart_level_button);
        destroyButton(&pause_screen->settings_button);
        return false;
    }
    if (!initButton(&pause_screen->exit_button, exit_label, color_data)) {
        SDL_Log("Failed to set PauseScreen Buttons");
        destroyButton(&pause_screen->resume_button);
        destroyButton(&pause_screen->last_checkpoint_button);
        destroyButton(&pause_screen->restart_level_button);
        destroyButton(&pause_screen->settings_button);
        destroyLabel(&exit_label);
        return false;
    }
    return true;
}