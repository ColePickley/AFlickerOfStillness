#include "settings_screen.h"

#include <math.h>
#include <stdlib.h>
#include <SDL3_image/SDL_image.h>
#include "../constants.h"
#include "../functions.h"
#include "start_screen.h"

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Helper Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool setSettingsScreenSurfaces(const SettingsScreen* settings_screen);

static bool setSettingsScreenLabels(SettingsScreen* settings_screen, const UserData* user_data);

static void setAllSettingsScreenLabelTextData(const UserData* user_data, LabelTextData* settings_label_text_data,
    LabelTextData* fps_label_text_data, LabelTextData* graphics_quality_label_text_data,
    LabelTextData* sensitivity_label_text_data);

static void resetSettingsScreenText(const SettingsScreen* settings_screen, const UserData* user_data);

static bool setSettingsScreenButtons(SettingsScreen* settings_screen, const UserData* user_data);

static void setSettingsScreenRects(SettingsScreen* settings_screen);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initSettingsScreen(SettingsScreen** settings_screen, const UserData* user_data, const ScreenChange prev_screen) {
    if (settings_screen == NULL) {
        SDL_Log("Failed to initialize SettingsScreen: SettingsScreen is NULL");
        return false;
    }

    *settings_screen = malloc(sizeof(SettingsScreen));
    if (*settings_screen == NULL) {
        SDL_Log("Failed to allocate SettingsScreen");
        SDL_Log("Failed to initialize SettingsScreen");
        return false;
    }

    (*settings_screen)->surfaces = malloc(sizeof(SettingsScreenSurfaces));
    if ((*settings_screen)->surfaces == NULL) {
        SDL_Log("Failed to allocate SettingsScreenSurfaces");
        SDL_Log("Failed to initialize SettingsScreen");
        free(*settings_screen);
        *settings_screen = NULL;
        return false;
    }
    (*settings_screen)->textures = malloc(sizeof(SettingsScreenTextures));
    if ((*settings_screen)->textures == NULL) {
        SDL_Log("Failed to allocate SettingsScreenTextures");
        SDL_Log("Failed to initialize SettingsScreen");
        free((*settings_screen)->surfaces);
        free(*settings_screen);
        *settings_screen = NULL;
        return false;
    }

    (*settings_screen)->surfaces->left_background_surface = NULL;
    (*settings_screen)->surfaces->right_background_surface = NULL;
    (*settings_screen)->textures->left_background_texture = NULL;
    (*settings_screen)->textures->right_background_texture = NULL;

    (*settings_screen)->settings_label = NULL;
    (*settings_screen)->fps_label = NULL;
    (*settings_screen)->graphics_quality_label = NULL;
    (*settings_screen)->sensitivity_label = NULL;

    (*settings_screen)->graphics_quality_button = NULL;
    (*settings_screen)->sensitivity_button = NULL;
    (*settings_screen)->reset_button = NULL;
    (*settings_screen)->back_button = NULL;
    (*settings_screen)->fps_button = NULL;
    (*settings_screen)->fullscreen_button = NULL;
    (*settings_screen)->save_button = NULL;

    if (!setSettingsScreenSurfaces(*settings_screen)) {
        SDL_Log("Failed to initialize SettingsScreen");
        destroySettingsScreen(settings_screen);
        return false;
    }
    if (!setSettingsScreenLabels(*settings_screen, user_data)) {
        SDL_Log("Failed to initialize SettingsScreen");
        destroySettingsScreen(settings_screen);
        return false;
    }
    if (!setSettingsScreenButtons(*settings_screen, user_data)) {
        SDL_Log("Failed to initialize SettingsScreen");
        destroySettingsScreen(settings_screen);
        return false;
    }
    setSettingsScreenRects(*settings_screen);

    (*settings_screen)->last_paint_time = 0;
    (*settings_screen)->do_entrance_animation = false;
    (*settings_screen)->prev_screen_change = prev_screen;
    return true;
}

bool setSettingsScreenTextures(const SettingsScreen* settings_screen, SDL_Renderer* renderer) {
    settings_screen->textures->left_background_texture =
        SDL_CreateTextureFromSurface(renderer, settings_screen->surfaces->left_background_surface);
    SDL_DestroySurface(settings_screen->surfaces->left_background_surface);
    settings_screen->surfaces->left_background_surface = NULL;
    if (!settings_screen->textures->left_background_texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroySurface(settings_screen->surfaces->right_background_surface);
        settings_screen->surfaces->right_background_surface = NULL;
        return false;
    }

    settings_screen->textures->right_background_texture =
        SDL_CreateTextureFromSurface(renderer, settings_screen->surfaces->right_background_surface);
    SDL_DestroySurface(settings_screen->surfaces->right_background_surface);
    settings_screen->surfaces->right_background_surface = NULL;
    if (!settings_screen->textures->right_background_texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroyTexture(settings_screen->textures->left_background_texture);
        settings_screen->textures->left_background_texture = NULL;
        return false;
    }
    return true;
}

void destroySettingsScreen(SettingsScreen** settings_screen) {
    if (settings_screen == NULL || *settings_screen == NULL) return;
    destroyLabel(&(*settings_screen)->settings_label);
    destroyLabel(&(*settings_screen)->fps_label);
    destroyLabel(&(*settings_screen)->graphics_quality_label);
    destroyLabel(&(*settings_screen)->sensitivity_label);
    destroyButton(&(*settings_screen)->fullscreen_button);
    destroyButton(&(*settings_screen)->fps_button);
    destroyButton(&(*settings_screen)->graphics_quality_button);
    destroyButton(&(*settings_screen)->sensitivity_button);
    destroyButton(&(*settings_screen)->back_button);
    destroyButton(&(*settings_screen)->reset_button);
    destroyButton(&(*settings_screen)->save_button);

    if ((*settings_screen)->textures != NULL) {
        if ((*settings_screen)->textures->left_background_texture != NULL) {
            SDL_DestroyTexture((*settings_screen)->textures->left_background_texture);
        }
        if ((*settings_screen)->textures->right_background_texture != NULL) {
            SDL_DestroyTexture((*settings_screen)->textures->right_background_texture);
        }
        free((*settings_screen)->textures);
    }

    if ((*settings_screen)->surfaces != NULL) {
        if ((*settings_screen)->surfaces->left_background_surface != NULL) {
            SDL_DestroySurface((*settings_screen)->surfaces->left_background_surface);
        }
        if ((*settings_screen)->surfaces->right_background_surface != NULL) {
            SDL_DestroySurface((*settings_screen)->surfaces->right_background_surface);
        }
        free((*settings_screen)->surfaces);
    }

    free(*settings_screen);
    *settings_screen = NULL;
}

ScreenChange paintSettingsScreen(SettingsScreen* settings_screen, SDL_Renderer* renderer, bool* do_exit_animation) {
    ScreenChange screen_change = NO_CHANGE;

    /*
     * checking for entrance animation
     */

    if (settings_screen->last_paint_time == 0) {
        settings_screen->last_paint_time = SDL_GetTicks();
        settings_screen->do_entrance_animation = true;
    }

    /*
     * entrance animation
     */

    if (settings_screen->left_background_rect.x < 0 && settings_screen->do_entrance_animation) {
        const uint64_t time_elapsed = SDL_GetTicks() - settings_screen->last_paint_time;
        settings_screen->left_background_rect.x += (float) time_elapsed * 1.7f;
        settings_screen->right_background_rect.x -= (float) time_elapsed * 1.7f;
        if (settings_screen->left_background_rect.x > 0) {
            settings_screen->left_background_rect.x = 0;
            settings_screen->right_background_rect.x = 0;
        }
        if (settings_screen->left_background_rect.x == 0) {
            settings_screen->do_entrance_animation = false;
        }
    }

    /*
     * exit animation
     */

    if (settings_screen->left_background_rect.x > -2.0f * WINDOW_WIDTH / 3 && *do_exit_animation) {
        const uint64_t time_elapsed = SDL_GetTicks() - settings_screen->last_paint_time;
        settings_screen->left_background_rect.x -= (float) time_elapsed * 1.7f;
        settings_screen->right_background_rect.x += (float) time_elapsed * 1.7f;
        if (settings_screen->left_background_rect.x < -2.0f * WINDOW_WIDTH / 3) {
            settings_screen->left_background_rect.x = -2.0f * WINDOW_WIDTH / 3;
            settings_screen->right_background_rect.x = 2.0f * WINDOW_WIDTH / 3;
        }
        if (settings_screen->left_background_rect.x == -2.0f * WINDOW_WIDTH / 3) {
            *do_exit_animation = false;
            settings_screen->last_paint_time = 0;
            screen_change = ANIMATION_FINISHED;
        }
    }

    /*
     * drawing background
     */

    SDL_RenderTexture(renderer, settings_screen->textures->left_background_texture, NULL,
        &settings_screen->left_background_rect);
    SDL_RenderTexture(renderer, settings_screen->textures->right_background_texture, NULL,
        &settings_screen->right_background_rect);

    /*
     * drawing settings
     */

    if (!settings_screen->do_entrance_animation && !*do_exit_animation &&
            settings_screen->last_paint_time != 0) {
        paintLabel(renderer, settings_screen->settings_label);
        paintLabel(renderer, settings_screen->fps_label);
        paintLabel(renderer, settings_screen->graphics_quality_label);
        paintLabel(renderer, settings_screen->sensitivity_label);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 150);
        for (int i = 0; i < 5; i++) {
            SDL_RenderFillRect(renderer, &settings_screen->fps_slider_rects[i]);
            SDL_RenderFillRect(renderer, &settings_screen->graphics_quality_slider_rects[i]);
        }
        SDL_RenderFillRect(renderer, &settings_screen->sensitivity_slider_rect);

        paintLabel(renderer, settings_screen->fps_button->label);
        paintLabel(renderer, settings_screen->graphics_quality_button->label);
        paintLabel(renderer, settings_screen->sensitivity_button->label);

        paintLabel(renderer, settings_screen->fullscreen_button->label);
        paintLabel(renderer, settings_screen->back_button->label);
        paintLabel(renderer, settings_screen->reset_button->label);
        paintLabel(renderer, settings_screen->save_button->label);
    }

    /*
     * recording the end time for the next animation cycle
     */

    if (settings_screen->last_paint_time != 0) {
        settings_screen->last_paint_time = SDL_GetTicks();
    }

    return screen_change;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void settingsScreenMousePressed(const SettingsScreen* settings_screen, const SDL_FPoint mouse_pos) {
    if (buttonPressCheck(settings_screen->fps_button, mouse_pos)) return;
    if (buttonPressCheck(settings_screen->graphics_quality_button, mouse_pos)) return;
    if (buttonPressCheck(settings_screen->sensitivity_button, mouse_pos)) return;
    if (buttonPressCheck(settings_screen->fullscreen_button, mouse_pos)) return;
    if (buttonPressCheck(settings_screen->back_button, mouse_pos)) return;
    if (buttonPressCheck(settings_screen->reset_button, mouse_pos)) return;
    buttonPressCheck(settings_screen->save_button, mouse_pos);
}

ScreenChange settingsScreenMouseReleased(const SettingsScreen* settings_screen, const SDL_FPoint mouse_pos,
        UserData* user_data, SDL_Window* window) {
    turnOffButton(settings_screen->fps_button);
    turnOffButton(settings_screen->graphics_quality_button);
    turnOffButton(settings_screen->sensitivity_button);

    ScreenChange screen_change = NO_CHANGE;
    if (settings_screen->fps_button->is_selected) {
        float adjusted_x = mouse_pos.x - ((WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f);
        adjusted_x = max(0.0f, min(730.0f, adjusted_x));
        const int slider_state = max(0, min(2, (int) round((double) adjusted_x / 730.0 * 2.0)));
        int frame_rate_cap = 30;
        if (slider_state == 1) {
            frame_rate_cap = 60;
        } else if (slider_state == 2) {
            frame_rate_cap = 120;
        }
        user_data->frame_rate_cap = frame_rate_cap;
        resetSettingsScreenText(settings_screen, user_data);
    } else if (settings_screen->graphics_quality_button->is_selected) {
        float adjusted_x = mouse_pos.x - ((WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f);
        adjusted_x = max(0.0f, min(730.0f, adjusted_x));
        user_data->graphics_quality = (uint8_t) max(0, min(2, round((double) adjusted_x / 730.0 * 2.0)));
        resetSettingsScreenText(settings_screen, user_data);
    } else if (settings_screen->sensitivity_button->is_selected) {
        float adjusted_x = mouse_pos.x - ((WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f);
        adjusted_x = max(0.0f, min(730.0f, adjusted_x));
        user_data->sensitivity = (uint8_t) max(0, min(100, (int) (adjusted_x / 730.0f * 100.0f)));
        resetSettingsScreenText(settings_screen, user_data);
    } else if (buttonReleaseCheck(settings_screen->fullscreen_button, mouse_pos)) {
        user_data->fullscreen = !user_data->fullscreen;
        if (!SDL_SetWindowFullscreen(window, user_data->fullscreen)) {
            SDL_Log("SDL_SetWindowFullscreen failed! Error: %s", SDL_GetError());
            user_data->fullscreen = !user_data->fullscreen;
        } else {
            resetSettingsScreenText(settings_screen, user_data);
        }
    } else if (buttonReleaseCheck(settings_screen->back_button, mouse_pos)) {
        screen_change = settings_screen->prev_screen_change;
    } else if (buttonReleaseCheck(settings_screen->reset_button, mouse_pos)) {
        const bool prev_fullscreen = user_data->fullscreen;
        resetUserData(user_data);
        if (!SDL_SetWindowFullscreen(window, user_data->fullscreen)) {
            SDL_Log("SDL_SetWindowFullscreen failed! Error: %s", SDL_GetError());
            if (prev_fullscreen != user_data->fullscreen) user_data->fullscreen = !user_data->fullscreen;
        } else {
            resetSettingsScreenText(settings_screen, user_data);
        }
    } else if (buttonReleaseCheck(settings_screen->save_button, mouse_pos)) {
        saveUserData(user_data);
    }

    settings_screen->fps_button->is_selected = false;
    settings_screen->graphics_quality_button->is_selected = false;
    settings_screen->sensitivity_button->is_selected = false;
    return screen_change;
}

void settingsScreenMouseDragged(const SettingsScreen* settings_screen, const SDL_FPoint mouse_pos,
        UserData* user_data) {
    if (settings_screen->fps_button->is_selected) {
        float adjusted_x = mouse_pos.x - ((WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f);
        adjusted_x = max(0.0f, min(730.0f, adjusted_x));
        const int slider_state = (int) round((double) adjusted_x / 730.0 * 2.0);
        int frame_rate_cap = 30;
        if (slider_state == 1) {
            frame_rate_cap = 60;
        } else if (slider_state == 2) {
            frame_rate_cap = 120;
        }
        user_data->frame_rate_cap = frame_rate_cap;
        const float slider_x = 730.0f * ((float) slider_state / 2.0f);
        settings_screen->fps_button->label->rect.x = slider_x + ((WINDOW_WIDTH - 800.0f) / 2.0f + 25.0f);
        resetSettingsScreenText(settings_screen, user_data);
    }

    if (settings_screen->graphics_quality_button->is_selected) {
        float adjusted_x = mouse_pos.x - ((WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f);
        adjusted_x = max(0.0f, min(730.0f, adjusted_x));
        user_data->graphics_quality = (int) round((double) adjusted_x / 730.0 * 2.0);
        const float slider_x = 730.0f * ((float) user_data->graphics_quality / 2.0f);
        settings_screen->graphics_quality_button->label->rect.x = slider_x + ((WINDOW_WIDTH - 800.0f) / 2.0f + 25.0f);
        resetSettingsScreenText(settings_screen, user_data);
    }

    if (settings_screen->sensitivity_button->is_selected) {
        float adjusted_x = mouse_pos.x - ((WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f);
        adjusted_x = max(0.0f, min(730.0f, adjusted_x));
        user_data->sensitivity = (int) (adjusted_x / 730.0f * 100.0f);
        const float slider_x = 730.0f * ((float) user_data->sensitivity / 100.0f);
        settings_screen->sensitivity_button->label->rect.x = slider_x + ((WINDOW_WIDTH - 800.0f) / 2.0f + 25.0f);
        resetSettingsScreenText(settings_screen, user_data);
    }

    buttonMouseDragCheck(settings_screen->fullscreen_button, mouse_pos);
    buttonMouseDragCheck(settings_screen->back_button, mouse_pos);
    buttonMouseDragCheck(settings_screen->reset_button, mouse_pos);
    buttonMouseDragCheck(settings_screen->save_button, mouse_pos);
}

void settingsScreenMouseMoved(SettingsScreen* settings_screen, const SDL_FPoint mouse_pos) {

}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Helper functions
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool setSettingsScreenSurfaces(const SettingsScreen* settings_screen) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/textures/settings_screen/", base_path);
    // background left
    char background_left_dir[512];
    SDL_snprintf(background_left_dir, sizeof(background_left_dir), "%sbackground_left.png", target_dir);
    settings_screen->surfaces->left_background_surface = IMG_Load(background_left_dir);
    if (!settings_screen->surfaces->left_background_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        return false;
    }
    // background right
    char background_right_dir[512];
    SDL_snprintf(background_right_dir, sizeof(background_right_dir), "%sbackground_right.png", target_dir);
    settings_screen->surfaces->right_background_surface = IMG_Load(background_right_dir);
    if (!settings_screen->surfaces->right_background_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_DestroySurface(settings_screen->surfaces->left_background_surface);
        settings_screen->surfaces->left_background_surface = NULL;
        return false;
    }
    return true;
}

static bool setSettingsScreenLabels(SettingsScreen* settings_screen, const UserData* user_data) {
    const LabelStyleData style_data = {
        .border_thickness = 10,
        .bevel_radius = 30,
        .border_color = {.r = 255, .g = 255, .b = 255, .a = 150}
    };
    LabelTextData settings_label_text_data;
    LabelTextData fps_label_text_data;
    LabelTextData graphics_quality_label_text_data;
    LabelTextData sensitivity_label_text_data;
    setAllSettingsScreenLabelTextData(user_data, &settings_label_text_data, &fps_label_text_data,
        &graphics_quality_label_text_data, &sensitivity_label_text_data);

    // settings label
    if (!initLabel(&settings_screen->settings_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f, .y = 20.0f, .w = 800.0f, .h = 120.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, settings_label_text_data)) {
        return false;
    }
    // fps label
    if (!initLabel(&settings_screen->fps_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f, .y = 160.0f, .w = 800.0f, .h = 160.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, fps_label_text_data)) {
        destroyLabel(&settings_screen->settings_label);
        return false;
    }
    // graphics quality label
    if (!initLabel(&settings_screen->graphics_quality_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f, .y = 340.0f, .w = 800.0f, .h = 160.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, graphics_quality_label_text_data)) {
        destroyLabel(&settings_screen->settings_label);
        destroyLabel(&settings_screen->fps_label);
        return false;
    }
    // sensitivity label
    if (!initLabel(&settings_screen->sensitivity_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f, .y = 520.0f, .w = 800.0f, .h = 160.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, sensitivity_label_text_data)) {
        destroyLabel(&settings_screen->settings_label);
        destroyLabel(&settings_screen->fps_label);
        destroyLabel(&settings_screen->graphics_quality_label);
        return false;
    }
    return true;
}

static void setAllSettingsScreenLabelTextData(const UserData* user_data, LabelTextData* settings_label_text_data,
        LabelTextData* fps_label_text_data, LabelTextData* graphics_quality_label_text_data,
        LabelTextData* sensitivity_label_text_data) {

    /*
     * consistent data
     */

    const float line_spacing = 0.0f;
    const SDL_Color text_color = {.r = 255, .g = 255, .b = 255, .a = 150};

    /*
     * settings label
     */

    const char* text = "Settings";
    float font_size = 90.0f;
    float vertical_text_margin = 0.0f;
    float horizontal_text_margin = 0.0f;
    int vertical_text_alignment = ALIGN_CENTER;
    int horizontal_text_alignment = ALIGN_CENTER;
    setLabelTextData(settings_label_text_data, text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);

    /*
     * consistent data for all the following labels
     */

    font_size = 40.0f;
    vertical_text_margin = 20.0f;
    horizontal_text_margin = 25.0f;
    vertical_text_alignment = ALIGN_TOP;
    horizontal_text_alignment = ALIGN_LEFT;

    /*
     * fps label
     */

    char fps_label_text[20];
    SDL_snprintf(fps_label_text, sizeof(fps_label_text), "Max Frame Rate: %d", user_data->frame_rate_cap);
    setLabelTextData(fps_label_text_data, fps_label_text, FONT_KLARISSA, font_size, line_spacing,
        vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);

    /*
     * graphics quality label
     */

    switch (user_data->graphics_quality) {
        case GRAPHICS_QUALITY_LOW:
            text = "Floor/Ceiling Texture Resolution: LOW";
            break;
        case GRAPHICS_QUALITY_MEDIUM:
            text = "Floor/Ceiling Texture Resolution: MEDIUM";
            break;
        case GRAPHICS_QUALITY_HIGH:
            text = "Floor/Ceiling Texture Resolution: HIGH";
            break;
        default:
            break;
    }
    setLabelTextData(graphics_quality_label_text_data, text, FONT_KLARISSA, font_size, line_spacing,
        vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);

    /*
     * sensitivity label
     */

    char sensitivity_label_text[17];
    SDL_snprintf(sensitivity_label_text, sizeof(sensitivity_label_text), "Sensitivity: %d",
        user_data->sensitivity);
    setLabelTextData(sensitivity_label_text_data, sensitivity_label_text, FONT_KLARISSA, font_size, line_spacing,
        vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
}

static void resetSettingsScreenText(const SettingsScreen* settings_screen, const UserData* user_data) {
    LabelTextData settings_label_text_data;
    LabelTextData fps_label_text_data;
    LabelTextData graphics_quality_label_text_data;
    LabelTextData sensitivity_label_text_data;
    setAllSettingsScreenLabelTextData(user_data, &settings_label_text_data, &fps_label_text_data,
        &graphics_quality_label_text_data, &sensitivity_label_text_data);
    settings_screen->settings_label->text_data = settings_label_text_data;
    settings_screen->fps_label->text_data = fps_label_text_data;
    settings_screen->graphics_quality_label->text_data = graphics_quality_label_text_data;
    settings_screen->sensitivity_label->text_data = sensitivity_label_text_data;

    LabelTextData text_data;
    const float font_size = 45.0f;
    const float line_spacing = 0.0f;
    const float vertical_text_margin = 0.0f;
    const float horizontal_text_margin = 0.0f;
    const int vertical_text_alignment = ALIGN_CENTER;
    const int horizontal_text_alignment = ALIGN_CENTER;
    const SDL_Color text_color = {.r = 255, .g = 255, .b = 255, .a = 150};
    const char* text;
    if (user_data->fullscreen) {
        text = "Fullscreen: ON";
    } else {
        text = "Fullscreen: OFF";
    }
    setLabelTextData(&text_data, text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    settings_screen->fullscreen_button->label->text_data = text_data;
}

static bool setSettingsScreenButtons(SettingsScreen* settings_screen, const UserData* user_data) {

    /*
     * consistent data
     */

    const LabelStyleData style_data = {
        .border_thickness = 10,
        .bevel_radius = 30,
        .border_color = {.r = 255, .g = 255, .b = 255, .a = 150}
    };
    LabelTextData text_data;
    const float font_size = 45.0f;
    const float line_spacing = 0.0f;
    const float vertical_text_margin = 0.0f;
    const float horizontal_text_margin = 0.0f;
    const int vertical_text_alignment = ALIGN_CENTER;
    const int horizontal_text_alignment = ALIGN_CENTER;
    const SDL_Color text_color = {.r = 255, .g = 255, .b = 255, .a = 150};
    const ButtonColorData color_data = {
        .boarder_click_color = (SDL_Color) {.r = 100, .g = 0, .b = 0, .a = 100},
        .boarder_idle_color = style_data.border_color,
        .text_click_color = (SDL_Color) {.r = 100, .g = 0, .b = 0, .a = 100},
        .text_idle_color = text_color,
        .fill_click_color = (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150},
        .fill_idle_color = (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150},
    };

    /*
     * fullscreen button
     */

    const char* text;
    if (user_data->fullscreen) {
        text = "Fullscreen: ON";
    } else {
        text = "Fullscreen: OFF";
    }
    setLabelTextData(&text_data, text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* fullscreen_label;
    if (!initLabel(&fullscreen_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f, .y = 700.0f, .w = 800.0f, .h = 80.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, text_data)) {
        return false;
    }
    if (!initButton(&settings_screen->fullscreen_button, fullscreen_label, color_data)) {
        destroyLabel(&fullscreen_label);
        return false;
    }

    /*
     * back button
     */

    text = "Back";
    setLabelTextData(&text_data, text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* back_label;
    if (!initLabel(&back_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f, .y = 800.0f, .w = 247, .h = 80.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, text_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        return false;
    }
    if (!initButton(&settings_screen->back_button, back_label, color_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyLabel(&back_label);
        return false;
    }

    /*
     * reset button
     */

    text = "Reset";
    setLabelTextData(&text_data, text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* reset_label;
    if (!initLabel(&reset_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 276.0f, .y = 800.0f, .w = 247, .h = 80.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, text_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        return false;
    }
    if (!initButton(&settings_screen->reset_button, reset_label, color_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyLabel(&reset_label);
        return false;
    }

    /*
     * save button
     */

    text = "Save";
    setLabelTextData(&text_data, text, FONT_KLARISSA, font_size, line_spacing, vertical_text_margin,
        horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment, text_color);
    Label* save_label;
    if (!initLabel(&save_label,
            (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 553.0f, .y = 800.0f, .w = 247, .h = 80.0f},
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 150}, style_data, text_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        return false;
    }
    if (!initButton(&settings_screen->save_button, save_label, color_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyLabel(&save_label);
        return false;
    }

    /*
     * consistent slider button data
     */

    const ButtonColorData slider_color_data = {
        .boarder_click_color = (SDL_Color) {.r = 100, .g = 100, .b = 100, .a = 255},
        .boarder_idle_color = {.r = 100, .g = 100, .b = 100, .a = 255},
        .text_click_color = (SDL_Color) {.r = 0, .g = 0, .b = 0, .a = 0},
        .text_idle_color = (SDL_Color) {.r = 0, .g = 0, .b = 0, .a = 0},
        .fill_click_color = (SDL_Color) {.r = 50, .g = 50, .b = 50, .a = 255},
        .fill_idle_color = (SDL_Color) {.r = 150, .g = 150, .b = 150, .a = 255}
    };
    const LabelStyleData slider_style_data = {
        .border_thickness = 2,
        .bevel_radius = 0,
        .border_color = {.r = 100, .g = 100, .b = 100, .a = 255}
    };
    setDefaultLabelTextData(&text_data);
    SDL_FRect default_slider_rect = {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 25.0f, .y = 235.0f, .w = 20.0f, .h = 60.0f};

    /*
     * fps slider button
     */

    int slider_index = 0;
    if (user_data->frame_rate_cap == 60) {
        slider_index = 1;
    } else if (user_data->frame_rate_cap == 120) {
        slider_index = 2;
    }
    SDL_FRect fps_rect = {
        .x = default_slider_rect.x + (float) slider_index * 365,
        .y = default_slider_rect.y,
        .w = default_slider_rect.w,
        .h = default_slider_rect.h
    };
    Label* fps_label;
    if (!initLabel(&fps_label, fps_rect, (SDL_Color) {.r = 150, .g = 150, .b = 150, .a = 255}, slider_style_data,
            text_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyButton(&settings_screen->save_button);
        return false;
    }
    if (!initButton(&settings_screen->fps_button, fps_label, slider_color_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyButton(&settings_screen->save_button);
        destroyLabel(&fps_label);
        return false;
    }

    /*
     * graphics quality slider button
     */

    slider_index = 0;
    if (user_data->graphics_quality == GRAPHICS_QUALITY_MEDIUM) {
        slider_index = 1;
    } else if (user_data->graphics_quality == GRAPHICS_QUALITY_HIGH) {
        slider_index = 2;
    }
    SDL_FRect graphics_rect = {
        .x = default_slider_rect.x + (float) slider_index * 365.0f,
        .y = default_slider_rect.y + 180.0f,
        .w = default_slider_rect.w,
        .h = default_slider_rect.h
    };
    Label* graphics_label;
    if (!initLabel(&graphics_label, graphics_rect,
            (SDL_Color) {.r = 150, .g = 150, .b = 150, .a = 255}, slider_style_data, text_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyButton(&settings_screen->save_button);
        destroyButton(&settings_screen->fps_button);
        return false;
    }
    if (!initButton(&settings_screen->graphics_quality_button, graphics_label, slider_color_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyButton(&settings_screen->save_button);
        destroyButton(&settings_screen->fps_button);
        destroyLabel(&graphics_label);
        return false;
    }

    /*
     * sensitivity slider button
     */

    float slider_x = 730.0f * ((float) user_data->sensitivity / 100.0f);
    SDL_FRect sensitivity_rect = {
        .x = default_slider_rect.x + slider_x,
        .y = default_slider_rect.y + 360.0f,
        .w = default_slider_rect.w,
        .h = default_slider_rect.h
    };
    Label* sensitivity_label;
    if (!initLabel(&sensitivity_label, sensitivity_rect,
            (SDL_Color) {.r = 150, .g = 150, .b = 150, .a = 255}, slider_style_data, text_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyButton(&settings_screen->save_button);
        destroyButton(&settings_screen->fps_button);
        destroyButton(&settings_screen->graphics_quality_button);
        return false;
    }
    if (!initButton(&settings_screen->sensitivity_button, sensitivity_label, slider_color_data)) {
        destroyButton(&settings_screen->fullscreen_button);
        destroyButton(&settings_screen->back_button);
        destroyButton(&settings_screen->reset_button);
        destroyButton(&settings_screen->save_button);
        destroyButton(&settings_screen->fps_button);
        destroyButton(&settings_screen->graphics_quality_button);
        destroyLabel(&sensitivity_label);
        return false;
    }
    return true;
}

static void setSettingsScreenRects(SettingsScreen* settings_screen) {
    /*
     * fps slider rects
     */

    settings_screen->fps_slider_rects[0] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 40.0f, .y = 260.0f, .w = 355.0f, .h = 10.0f};
    settings_screen->fps_slider_rects[1] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 405.0f, .y = 260.0f, .w = 355.0f, .h = 10.0f};
    settings_screen->fps_slider_rects[2] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f, .y = 240.0f, .w = 10.0f, .h = 50.0f};
    settings_screen->fps_slider_rects[3] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 395.0f, .y = 240.0f, .w = 10.0f, .h = 50.0f};
    settings_screen->fps_slider_rects[4] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 760.0f, .y = 240.0f, .w = 10.0f, .h = 50.0f};

    /*
     * graphics quality slider rects
     */

    settings_screen->graphics_quality_slider_rects[0] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 40.0f, .y = 440.0f, .w = 355.0f, .h = 10.0f};
    settings_screen->graphics_quality_slider_rects[1] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 405.0f, .y = 440.0f, .w = 355.0f, .h = 10.0f};
    settings_screen->graphics_quality_slider_rects[2] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f, .y = 420.0f, .w = 10.0f, .h = 50.0f};
    settings_screen->graphics_quality_slider_rects[3] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 395.0f, .y = 420.0f, .w = 10.0f, .h = 50.0f};
    settings_screen->graphics_quality_slider_rects[4] =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 760.0f, .y = 420.0f, .w = 10.0f, .h = 50.0f};

    /*
     * sensitivity slider rect
     */

    settings_screen->sensitivity_slider_rect =
        (SDL_FRect) {.x = (WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f, .y = 620.0f, .w = 740.0f, .h = 10.0f};

    /*
     * background rects
     */

    settings_screen->left_background_rect = (SDL_FRect) {
        .x = -2.0f * WINDOW_WIDTH / 3,
        .y = 0,
        .w = WINDOW_WIDTH,
        .h = WINDOW_HEIGHT
    };
    settings_screen->right_background_rect = (SDL_FRect) {
        .x = 2.0f * WINDOW_WIDTH / 3,
        .y = 0,
        .w = WINDOW_WIDTH,
        .h = WINDOW_HEIGHT
    };
}