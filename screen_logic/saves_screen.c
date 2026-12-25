#include "saves_screen.h"

#include <stdlib.h>
#include <SDL3_image/SDL_image.h>
#include "../constants.h"
#include "../file_handling/save_handling.h"

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Helper Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool setSavesScreenSurfaces(const SavesScreen* saves_screen);

static bool setSavesScreenLabels(SavesScreen* saves_screen);

static bool setSavesScreenButtons(SavesScreen* saves_screen);

static void setSavesScreenRects(SavesScreen* saves_screen);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initSavesScreen(SavesScreen** saves_screen) {
    if (saves_screen == NULL) {
        SDL_Log("Failed to initialize SavesScreen: SavesScreen is NULL");
        return false;
    }

    *saves_screen = malloc(sizeof(SavesScreen));
    if (*saves_screen == NULL) {
        SDL_Log("Failed to allocate SavesScreen.");
        SDL_Log("Failed to initialize SavesScreen.");
        return false;
    }

    (*saves_screen)->left_panel_label = NULL;
    (*saves_screen)->right_panel_label = NULL;
    (*saves_screen)->select_save_label = NULL;
    (*saves_screen)->saves_label = NULL;

    (*saves_screen)->back_button = NULL;
    (*saves_screen)->play_button = NULL;
    for (int i = 0; i < 3; i++) (*saves_screen)->save_buttons[i] = NULL;
    (*saves_screen)->delete_save_button = NULL;

    (*saves_screen)->surfaces = malloc(sizeof(SavesScreenSurfaces));
    if ((*saves_screen)->surfaces == NULL) {
        SDL_Log("Failed to allocate SavesScreenSurfaces.");
        SDL_Log("Failed to initialize SavesScreen.");
        free(*saves_screen);
        *saves_screen = NULL;
        return false;
    }
    (*saves_screen)->surfaces->background_surface = NULL;
    (*saves_screen)->surfaces->delete_save_surface = NULL;
    (*saves_screen)->surfaces->left_panel_surface = NULL;
    (*saves_screen)->surfaces->right_panel_surface = NULL;

    (*saves_screen)->textures = malloc(sizeof(SavesScreenTextures));
    if ((*saves_screen)->textures == NULL) {
        SDL_Log("Failed to allocate SavesScreenTextures.");
        SDL_Log("Failed to initialize SavesScreen.");
        free((*saves_screen)->surfaces);
        free(*saves_screen);
        *saves_screen = NULL;
        return false;
    }
    (*saves_screen)->textures->background_texture = NULL;
    (*saves_screen)->textures->delete_save_texture = NULL;
    (*saves_screen)->textures->left_panel_texture = NULL;
    (*saves_screen)->textures->right_panel_texture = NULL;

    if (!setSavesScreenSurfaces(*saves_screen)) {
        SDL_Log("Failed to initialize SavesScreen.");
        destroySavesScreen(saves_screen);
        return false;
    }

    if (!setSavesScreenLabels(*saves_screen)) {
        SDL_Log("Failed to initialize SavesScreen.");
        destroySavesScreen(saves_screen);
        return false;
    }

    if (!setSavesScreenButtons(*saves_screen)) {
        SDL_Log("Failed to initialize SavesScreen.");
        destroySavesScreen(saves_screen);
        return false;
    }

    setSavesScreenRects(*saves_screen);
    return true;
}

bool setSavesScreenTextures(const SavesScreen* saves_screen, SDL_Renderer* renderer) {
    saves_screen->textures->background_texture =
        SDL_CreateTextureFromSurface(renderer, saves_screen->surfaces->background_surface);
    SDL_DestroySurface(saves_screen->surfaces->background_surface);
    saves_screen->surfaces->background_surface = NULL;
    if (!saves_screen->textures->background_texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroySurface(saves_screen->surfaces->left_panel_surface);
        saves_screen->surfaces->left_panel_surface = NULL;
        SDL_DestroySurface(saves_screen->surfaces->right_panel_surface);
        saves_screen->surfaces->right_panel_surface = NULL;
        SDL_DestroySurface(saves_screen->surfaces->delete_save_surface);
        saves_screen->surfaces->delete_save_surface = NULL;
        return false;
    }

    saves_screen->textures->left_panel_texture =
        SDL_CreateTextureFromSurface(renderer, saves_screen->surfaces->left_panel_surface);
    SDL_DestroySurface(saves_screen->surfaces->left_panel_surface);
    saves_screen->surfaces->left_panel_surface = NULL;
    if (!saves_screen->textures->left_panel_texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroySurface(saves_screen->surfaces->right_panel_surface);
        saves_screen->surfaces->right_panel_surface = NULL;
        SDL_DestroySurface(saves_screen->surfaces->delete_save_surface);
        saves_screen->surfaces->delete_save_surface = NULL;
        SDL_DestroyTexture(saves_screen->textures->background_texture);
        saves_screen->textures->background_texture = NULL;
        return false;
    }

    saves_screen->textures->right_panel_texture =
        SDL_CreateTextureFromSurface(renderer, saves_screen->surfaces->right_panel_surface);
    SDL_DestroySurface(saves_screen->surfaces->right_panel_surface);
    saves_screen->surfaces->right_panel_surface = NULL;
    if (!saves_screen->textures->right_panel_texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroySurface(saves_screen->surfaces->delete_save_surface);
        saves_screen->surfaces->delete_save_surface = NULL;
        SDL_DestroyTexture(saves_screen->textures->background_texture);
        saves_screen->textures->background_texture = NULL;
        SDL_DestroyTexture(saves_screen->textures->left_panel_texture);
        saves_screen->textures->left_panel_texture = NULL;
        return false;
    }

    saves_screen->textures->delete_save_texture =
        SDL_CreateTextureFromSurface(renderer, saves_screen->surfaces->delete_save_surface);
    SDL_DestroySurface(saves_screen->surfaces->delete_save_surface);
    saves_screen->surfaces->delete_save_surface = NULL;
    if (!saves_screen->textures->delete_save_texture) {
        SDL_Log("Failed to create texture: %s", SDL_GetError());
        SDL_DestroyTexture(saves_screen->textures->background_texture);
        saves_screen->textures->background_texture = NULL;
        SDL_DestroyTexture(saves_screen->textures->left_panel_texture);
        saves_screen->textures->left_panel_texture = NULL;
        SDL_DestroyTexture(saves_screen->textures->right_panel_texture);
        saves_screen->textures->right_panel_texture = NULL;
        return false;
    }

    SDL_SetTextureBlendMode(saves_screen->textures->delete_save_texture, SDL_BLENDMODE_BLEND);
    return true;
}

void destroySavesScreen(SavesScreen** saves_screen) {
    if (saves_screen == NULL || *saves_screen == NULL) return;
    destroyLabel(&(*saves_screen)->saves_label);
    destroyLabel(&(*saves_screen)->left_panel_label);
    destroyLabel(&(*saves_screen)->right_panel_label);
    destroyLabel(&(*saves_screen)->select_save_label);
    destroyButton(&(*saves_screen)->back_button);
    destroyButton(&(*saves_screen)->play_button);
    for (int i = 0; i < 3; i++) {
        destroyButton(&(*saves_screen)->save_buttons[i]);
    }
    destroyButton(&(*saves_screen)->delete_save_button);

    if ((*saves_screen)->surfaces != NULL) {
        if ((*saves_screen)->surfaces->background_surface != NULL) {
            SDL_DestroySurface((*saves_screen)->surfaces->background_surface);
        }
        if ((*saves_screen)->surfaces->left_panel_surface != NULL) {
            SDL_DestroySurface((*saves_screen)->surfaces->left_panel_surface);
        }
        if ((*saves_screen)->surfaces->right_panel_surface != NULL) {
            SDL_DestroySurface((*saves_screen)->surfaces->right_panel_surface);
        }
        if ((*saves_screen)->surfaces->delete_save_surface != NULL) {
            SDL_DestroySurface((*saves_screen)->surfaces->delete_save_surface);
        }
        free((*saves_screen)->surfaces);
    }

    if ((*saves_screen)->textures != NULL) {
        if ((*saves_screen)->textures->background_texture != NULL) {
            SDL_DestroyTexture((*saves_screen)->textures->background_texture);
        }
        if ((*saves_screen)->textures->left_panel_texture != NULL) {
            SDL_DestroyTexture((*saves_screen)->textures->left_panel_texture);
        }
        if ((*saves_screen)->textures->right_panel_texture != NULL) {
            SDL_DestroyTexture((*saves_screen)->textures->right_panel_texture);
        }
        if ((*saves_screen)->textures->delete_save_texture != NULL) {
            SDL_DestroyTexture((*saves_screen)->textures->delete_save_texture);
        }
        free((*saves_screen)->textures);
    }

    free(*saves_screen);
    *saves_screen = NULL;
}

ScreenChange paintSavesScreen(const SavesScreen* saves_screen, SDL_Renderer* renderer) {
    SDL_RenderTexture(renderer, saves_screen->textures->left_panel_texture, NULL,
        &saves_screen->left_panel_rect);
    SDL_RenderTexture(renderer, saves_screen->textures->right_panel_texture, NULL,
        &saves_screen->right_panel_rect);
    paintLabel(renderer, saves_screen->left_panel_label);
    paintLabel(renderer, saves_screen->right_panel_label);
    const SDL_FRect background_rect = {
        .x = (float) (WINDOW_WIDTH - WINDOW_HEIGHT) / 2.0f,
        .y = 0.0f,
        .w = WINDOW_HEIGHT,
        .h = WINDOW_HEIGHT
    };
    SDL_RenderTexture(renderer, saves_screen->textures->background_texture, NULL, &background_rect);
    paintLabel(renderer, saves_screen->select_save_label);
    paintLabel(renderer, saves_screen->saves_label);
    paintLabel(renderer, saves_screen->back_button->label);
    paintLabel(renderer, saves_screen->play_button->label);
    bool paint_delete_save_button = false;
    for (int i = 0; i < 3; i++) {
        paintLabel(renderer, saves_screen->save_buttons[i]->label);
        if (saves_screen->save_buttons[i]->is_on &&
                saves_screen->save_buttons[i]->label->text_data.horizontal_text_alignment == ALIGN_LEFT) {
            paint_delete_save_button = true;
        }
    }
    if (paint_delete_save_button) {
        paintLabel(renderer, saves_screen->delete_save_button->label);
        if (saves_screen->delete_save_button->is_on) {
            SDL_SetTextureAlphaMod(saves_screen->textures->delete_save_texture, 255);
        } else {
            SDL_SetTextureAlphaMod(saves_screen->textures->delete_save_texture, 100);
        }
        SDL_RenderTexture(renderer, saves_screen->textures->delete_save_texture, NULL,
            &saves_screen->delete_save_button->label->rect);
    }
    return NO_CHANGE;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void savesScreenMousePressed(const SavesScreen* saves_screen, const SDL_FPoint mouse_pos) {
    bool save_selected = false;
    for (int i = 0; i < 3; i++) {
        if (saves_screen->save_buttons[i]->is_on) {
            save_selected = true;
            break;
        }
    }
    if (save_selected && buttonPressCheck(saves_screen->delete_save_button, mouse_pos)) return;

    bool button_released = false;
    const int clicked_save_button_index = buttonGroupPressCheck(3, saves_screen->save_buttons, mouse_pos);
    if (clicked_save_button_index != -1) {
        button_released = true;
        switch (clicked_save_button_index) {
            case 0:
                saves_screen->delete_save_button->label->rect.y = 255;
                break;
            case 1:
                saves_screen->delete_save_button->label->rect.y = 405;
                break;
            case 2:
                saves_screen->delete_save_button->label->rect.y = 555;
                break;
            default:
                break;
        }
    }

    if (buttonPressCheck(saves_screen->back_button, mouse_pos))
        button_released = true;
    if (buttonPressCheck(saves_screen->play_button, mouse_pos))
        button_released = true;
    if (!button_released) {
        for (int i = 0; i < 3; i++) {
            saves_screen->save_buttons[i]->is_selected = false;
        }
    }
}

ScreenChange savesScreenMouseReleased(SavesScreen* saves_screen, const SDL_FPoint mouse_pos, GameData* game_data,
        bool* program_running) {
    bool button_released = false;
    for (int i = 0; i < 3; i++) {
        if (saves_screen->save_buttons[i]->is_selected) {
            game_data->save_index = i;
            button_released = true;
            break;
        }
    }

    ScreenChange screen_change = NO_CHANGE;
    if (buttonReleaseCheck(saves_screen->back_button, mouse_pos)) {
        for (int i = 0; i < 3; i++) {
            saves_screen->save_buttons[i]->is_selected = false;
            turnOffButton(saves_screen->save_buttons[i]);
        }
        screen_change = START_SCREEN;
        button_released = true;
    } else if (buttonReleaseCheck(saves_screen->play_button, mouse_pos)) {
        for (int i = 0; i < 3; i++) {
            saves_screen->save_buttons[i]->is_selected = false;
            turnOffButton(saves_screen->save_buttons[i]);
        }
        if (button_released) {
            screen_change = GAME_SCREEN;
        } else {
            button_released = true;
        }
    } else if (buttonReleaseCheck(saves_screen->delete_save_button, mouse_pos)) {
        deleteSave(game_data->save_index);
        destroyButton(&saves_screen->back_button);
        destroyButton(&saves_screen->play_button);
        for (int i = 0; i < 3; i++) {
            destroyButton(&saves_screen->save_buttons[i]);
        }
        destroyButton(&saves_screen->delete_save_button);
        if (!setSavesScreenButtons(saves_screen)) {
            *program_running = false;
            return NO_CHANGE;
        }
    }

    if (!button_released) {
        for (int i = 0; i < 3; i++) {
            turnOffButton(saves_screen->save_buttons[i]);
        }
    }
    return screen_change;
}

void savesScreenMouseDragged(const SavesScreen* saves_screen, const SDL_FPoint mouse_pos) {
    buttonMouseDragCheck(saves_screen->back_button, mouse_pos);
    buttonMouseDragCheck(saves_screen->play_button, mouse_pos);
    buttonMouseDragCheck(saves_screen->delete_save_button, mouse_pos);
}

void savesScreenMouseMoved(const SavesScreen* saves_screen, SDL_FPoint mouse_pos) {

}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Helper functions
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool setSavesScreenSurfaces(const SavesScreen* saves_screen) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        SDL_Log("Failed to set SavesScreen Surfaces.");
        return false;
    }
    char target_dir[512];
    SDL_snprintf(target_dir, sizeof(target_dir), "%sgame_data/textures/saves_screen/", base_path);
    // background
    char background_dir[512];
    SDL_snprintf(background_dir, sizeof(background_dir), "%sbackground.png", target_dir);
    saves_screen->surfaces->background_surface = IMG_Load(background_dir);
    if (!saves_screen->surfaces->background_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_Log("Failed to set SavesScreen Surfaces.");
        return false;
    }
    // left panel
    char left_panel_dir[512];
    SDL_snprintf(left_panel_dir, sizeof(left_panel_dir), "%sleft_panel.png", target_dir);
    saves_screen->surfaces->left_panel_surface = IMG_Load(left_panel_dir);
    if (!saves_screen->surfaces->left_panel_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_Log("Failed to set SavesScreen Surfaces.");
        SDL_DestroySurface(saves_screen->surfaces->background_surface);
        saves_screen->surfaces->background_surface = NULL;
        return false;
    }
    // right panel
    char right_panel_dir[512];
    SDL_snprintf(right_panel_dir, sizeof(right_panel_dir), "%sright_panel.png", target_dir);
    saves_screen->surfaces->right_panel_surface = IMG_Load(right_panel_dir);
    if (!saves_screen->surfaces->right_panel_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_Log("Failed to set SavesScreen Surfaces.");
        SDL_DestroySurface(saves_screen->surfaces->background_surface);
        saves_screen->surfaces->background_surface = NULL;
        SDL_DestroySurface(saves_screen->surfaces->left_panel_surface);
        saves_screen->surfaces->left_panel_surface = NULL;
        return false;
    }
    // delete save
    char delete_save_dir[512];
    SDL_snprintf(delete_save_dir, sizeof(delete_save_dir), "%strash_can.png", target_dir);
    saves_screen->surfaces->delete_save_surface = IMG_Load(delete_save_dir);
    if (!saves_screen->surfaces->delete_save_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_Log("Failed to set SavesScreen Surfaces.");
        SDL_DestroySurface(saves_screen->surfaces->background_surface);
        saves_screen->surfaces->background_surface = NULL;
        SDL_DestroySurface(saves_screen->surfaces->left_panel_surface);
        saves_screen->surfaces->left_panel_surface = NULL;
        SDL_DestroySurface(saves_screen->surfaces->right_panel_surface);
        saves_screen->surfaces->right_panel_surface = NULL;
        return false;
    }
    return true;
}

static bool setSavesScreenLabels(SavesScreen* saves_screen) {
    /*
     * Panel labels
     */

    const SDL_FRect left_label_rect = {
        .x = 0.0f,
        .y = 0.0f,
        .w = (float) (WINDOW_WIDTH - WINDOW_HEIGHT) / 2.0f,
        .h = (float) WINDOW_HEIGHT
    };
    const SDL_FRect right_label_rect = {
        .x = (float) (WINDOW_WIDTH - WINDOW_HEIGHT) / 2.0f + (float) WINDOW_HEIGHT,
        .y = 0.0f,
        .w = (float) (WINDOW_WIDTH - WINDOW_HEIGHT) / 2.0f,
        .h = (float) WINDOW_HEIGHT
    };
    const LabelStyleData style_data = {
        .border_thickness = 10.0f,
        .bevel_radius = 0.0f,
        .border_color = {.r = 0, .g = 0, .b = 0, .a = 100}
    };
    LabelTextData text_data;
    setDefaultLabelTextData(&text_data);
    if (!initLabel(&saves_screen->left_panel_label, left_label_rect, (SDL_Color) {.r = 255, .g = 255, .b = 255, .a = 0},
            style_data, text_data)) {
        SDL_Log("Failed to set SavesScreen Labels.");
        return false;
    }
    if (!initLabel(&saves_screen->right_panel_label, right_label_rect,
            (SDL_Color) {.r = 255, .g = 255, .b = 255, .a = 0}, style_data, text_data)) {
        SDL_Log("Failed to set SavesScreen Labels.");
        destroyLabel(&saves_screen->left_panel_label);
        return false;
    }

    /*
     * select save label
     */

    const LabelStyleData select_save_style_data = {
        .border_thickness = 10,
        .bevel_radius = 30,
        .border_color = {.r = 255, .g = 255, .b = 255, .a = 100}
    };
    LabelTextData select_save_text_data;
    const char* text = "Select Save:";
    const float font_size = 90.0f;
    const float line_spacing = 0.0f;
    const float vertical_text_margin = 0.0f;
    const float horizontal_text_margin = 0.0f;
    const int vertical_text_alignment = ALIGN_CENTER;
    const int horizontal_text_alignment = ALIGN_CENTER;
    const SDL_Color text_color = {.r = 255, .g = 255, .b = 255, .a = 100};
    if (!setLabelTextData(&select_save_text_data, text, FONT_KLARISSA, font_size, line_spacing,
            vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment,
            text_color)) {
        SDL_Log("Failed to set SavesScreen Labels.");
        destroyLabel(&saves_screen->left_panel_label);
        destroyLabel(&saves_screen->right_panel_label);
        return false;
    }
    const SDL_FRect select_save_rect = (SDL_FRect) {
        .x = (WINDOW_WIDTH - 800.0f) / 2.0f,
        .y = (WINDOW_HEIGHT - 480.0f) / 2.0f - 150.0f,
        .w = 800.0f,
        .h = 120.0f
    };
    if (!initLabel(&saves_screen->select_save_label, select_save_rect,
            (SDL_Color) {.r = 75, .g = 50, .b = 50, .a = 100}, select_save_style_data, select_save_text_data)) {
        SDL_Log("Failed to set SavesScreen Labels.");
        destroyLabel(&saves_screen->left_panel_label);
        destroyLabel(&saves_screen->right_panel_label);
        return false;
    }

    /*
     * saves label
     */

    const LabelStyleData saves_style_data = {
        .border_thickness = 10,
        .bevel_radius = 30,
        .border_color = {.r = 100, .g = 100, .b = 100, .a = 100}
    };
    LabelTextData saves_text_data;
    setDefaultLabelTextData(&saves_text_data);
    const SDL_FRect saves_rect = (SDL_FRect) {
        .x = (WINDOW_WIDTH - 800.0f) / 2.0f,
        .y = (WINDOW_HEIGHT - 480.0f) / 2.0f,
        .w = 800.0f,
        .h = 480.0f
    };
    if (!initLabel(&saves_screen->saves_label, saves_rect, (SDL_Color) {.r = 200, .g = 200, .b = 200, .a = 100},
            saves_style_data, saves_text_data)) {
        SDL_Log("Failed to set SavesScreen Labels.");
        destroyLabel(&saves_screen->left_panel_label);
        destroyLabel(&saves_screen->right_panel_label);
        destroyLabel(&saves_screen->select_save_label);
        return false;
    }
    return true;
}

static bool setSavesScreenButtons(SavesScreen* saves_screen) {
    /*
     * consistent data
     */

    const SDL_Color fill_color = {.r = 75, .g = 50, .b = 50, .a = 100};
    const LabelStyleData style_data = {
        .border_thickness = 10,
        .bevel_radius = 30,
        .border_color = {.r = 255, .g = 255, .b = 255, .a = 100}
    };
    const float font_size = 60.0f;
    const float line_spacing = 0.0f;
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

    /*
     * back button
     */

    float vertical_text_margin = 0.0f; float horizontal_text_margin = 0.0f;
    int vertical_text_alignment = ALIGN_CENTER; int horizontal_text_alignment = ALIGN_CENTER;
    const float back_button_x = (WINDOW_WIDTH - 800.0f) / 2.0f;
    const float back_button_y = (WINDOW_HEIGHT - 480.0f) / 2.0f + 510.0f;
    const float back_button_width = 385.0f;
    const float back_button_height = 120.0f;
    LabelTextData back_button_text_data;
    const char* back_button_label_text = "Back";
    if (!setLabelTextData(&back_button_text_data, back_button_label_text, FONT_KLARISSA, font_size, line_spacing,
            vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment,
            text_color)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        return false;
    }
    SDL_FRect back_button_rect = {
        .x = back_button_x,
        .y = back_button_y,
        .w = back_button_width,
        .h = back_button_height
    };
    Label* back_button_label = NULL;
    if (!initLabel(&back_button_label, back_button_rect, fill_color, style_data, back_button_text_data)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        return false;
    }
    if (!initButton(&saves_screen->back_button, back_button_label, color_data)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        destroyLabel(&back_button_label);
        return false;
    }

    /*
     * play button
     */

    const float play_button_x = (WINDOW_WIDTH - 800.0f) / 2.0f + 415.0f;
    const float play_button_y = (WINDOW_HEIGHT - 480.0f) / 2.0f + 510.0f;
    const float play_button_width = 385.0f;
    const float play_button_height = 120.0f;
    LabelTextData play_button_text_data;
    const char* play_button_label_text = "Play";
    if (!setLabelTextData(&play_button_text_data, play_button_label_text, FONT_KLARISSA, font_size, line_spacing,
            vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment,
            text_color)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        destroyButton(&saves_screen->back_button);
        return false;
    }
    SDL_FRect play_button_rect = {
        .x = play_button_x,
        .y = play_button_y,
        .w = play_button_width,
        .h = play_button_height
    };
    Label* play_button_label = NULL;
    if (!initLabel(&play_button_label, play_button_rect, fill_color, style_data, play_button_text_data)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        destroyButton(&saves_screen->back_button);
        return false;
    }
    if (!initButton(&saves_screen->play_button, play_button_label, color_data)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        destroyButton(&saves_screen->back_button);
        destroyLabel(&play_button_label);
        return false;
    }

    /*
     * save buttons
     */

    const float x = (WINDOW_WIDTH - 800.0f) / 2.0f + 30.0f;
    const float y = (WINDOW_HEIGHT - 480.0f) / 2.0f + 30.0f;
    const float width = 740.0f;
    const float height = 120.0f;
    // save buttons
    for (int i = 0; i < 3; i++) {
        const float spacing = 30.0f;
        LabelTextData save_text_data;
        char save_label_text[100];
        setSaveText(save_label_text, sizeof(save_label_text), i);
        if (strcmp(save_label_text, "EMPTY") == 0) {
            horizontal_text_alignment = ALIGN_CENTER;
            horizontal_text_margin = 0.0f;
        } else {
            horizontal_text_alignment = ALIGN_LEFT;
            horizontal_text_margin = 30.0f;
        }
        if (!setLabelTextData(&save_text_data, save_label_text, FONT_KLARISSA, font_size, line_spacing,
                vertical_text_margin, horizontal_text_margin, vertical_text_alignment, horizontal_text_alignment,
                text_color)) {
            SDL_Log("Failed to set SavesScreen Buttons.");
            destroyButton(&saves_screen->back_button);
            destroyButton(&saves_screen->play_button);
            for (int j = 0; j < i; j++) destroyButton(&saves_screen->save_buttons[j]);
            return false;
        }
        Label* save_label = NULL;
        SDL_FRect save_label_rect = {.x = x, .y = y + (height + spacing) * (float) i, .w = width, .h = height};
        if (!initLabel(&save_label, save_label_rect, fill_color, style_data, save_text_data)) {
            SDL_Log("Failed to set SavesScreen Buttons.");
            destroyButton(&saves_screen->back_button);
            destroyButton(&saves_screen->play_button);
            for (int j = 0; j < i; j++) destroyButton(&saves_screen->save_buttons[j]);
            return false;
        }
        if (!initButton(&saves_screen->save_buttons[i], save_label, color_data)) {
            SDL_Log("Failed to set SavesScreen Buttons.");
            destroyButton(&saves_screen->back_button);
            destroyButton(&saves_screen->play_button);
            for (int j = 0; j < i; j++) destroyButton(&saves_screen->save_buttons[j]);
            destroyLabel(&save_label);
            return false;
        }
    }

    /*
     * delete save button
     */

    const LabelStyleData delete_save_style_data = {
        .border_thickness = 5,
        .bevel_radius = 20,
        .border_color = {.r = 0, .g = 0, .b = 0, .a = 100}
    };
    SDL_Color delete_save_fill_color = {.r = 100, .g = 100, .b = 100, .a = 100};
    LabelTextData delete_save_text_data;
    setDefaultLabelTextData(&delete_save_text_data);
    Label* delete_save_label = NULL;
    SDL_FRect delete_save_label_rect = {
        .x = x + width - height + 15,
        .y = 255,
        .w = height - 30,
        .h = height - 30
    };
    if (!initLabel(&delete_save_label, delete_save_label_rect, delete_save_fill_color, delete_save_style_data,
            delete_save_text_data)) {
        destroyButton(&saves_screen->back_button);
        destroyButton(&saves_screen->play_button);
        for (int i = 0; i < 3; i++) destroyButton(&saves_screen->save_buttons[i]);
        return false;
    }
    ButtonColorData delete_save_color_data = {
        .fill_idle_color = delete_save_fill_color,
        .fill_click_color = {.r = 100, .g = 100, .b = 100, .a = 255},
        .boarder_idle_color = {.r = 0, .g = 0, .b = 0, .a = 100},
        .boarder_click_color = {.r = 0, .g = 0, .b = 0, .a = 255},
        .text_idle_color = {.r = 0, .g = 0, .b = 0, .a = 0},
        .text_click_color = {.r = 0, .g = 0, .b = 0, .a = 0}
    };
    if (!initButton(&saves_screen->delete_save_button, delete_save_label, delete_save_color_data)) {
        SDL_Log("Failed to set SavesScreen Buttons.");
        destroyButton(&saves_screen->back_button);
        destroyButton(&saves_screen->play_button);
        for (int i = 0; i < 3; i++) destroyButton(&saves_screen->save_buttons[i]);
        destroyLabel(&delete_save_label);
        return false;
    }
    return true;
}

static void setSavesScreenRects(SavesScreen* saves_screen) {
    saves_screen->left_panel_rect = (SDL_FRect) {
        .x = ((float) (WINDOW_WIDTH - WINDOW_HEIGHT) / 2.0f - (float) WINDOW_HEIGHT) / 2.0f,
        .y = 0.0f,
        .w = (float) WINDOW_HEIGHT,
        .h = (float) WINDOW_HEIGHT
    };
    saves_screen->right_panel_rect = (SDL_FRect) {
        .x = (3.0f * (float) WINDOW_WIDTH - (float) WINDOW_HEIGHT) / 4.0f,
        .y = 0.0f,
        .w = (float) WINDOW_HEIGHT,
        .h = (float) WINDOW_HEIGHT
    };
}