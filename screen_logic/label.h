#ifndef AFLICKEROFSTILLNESS_LABEL_H
#define AFLICKEROFSTILLNESS_LABEL_H
#include <SDL3/SDL.h>

#define MAX_NUM_LINES 100
#define MAX_NUM_CHARS_PER_LINE 150

enum {
    ALIGN_LEFT = 0, ALIGN_TOP = 0, ALIGN_CENTER = 1, ALIGN_RIGHT = 2, ALIGN_BOTTOM = 2
};

typedef struct {
    float border_thickness;
    float bevel_radius;
    SDL_Color border_color;
}LabelStyleData;

typedef struct {
    int num_lines;
    int font;
    float font_size;
    float line_spacing;
    char text[MAX_NUM_LINES][MAX_NUM_CHARS_PER_LINE];
    float line_widths[MAX_NUM_LINES];
    float line_height;
    float vertical_text_margin, horizontal_text_margin;
    int vertical_text_alignment, horizontal_text_alignment;
    SDL_Color text_color;
}LabelTextData;

typedef struct {
    SDL_FRect rect;
    SDL_Color fill_color;
    LabelStyleData style_data;
    LabelTextData text_data;
}Label;

bool initLabel(Label** label, SDL_FRect rect, SDL_Color fill_color, LabelStyleData style_data, LabelTextData text_data);

void setDefaultLabelTextData(LabelTextData* text_data);

void setLabelTextData(LabelTextData* text_data, const char* text, int font, float font_size, float line_spacing,
    float vertical_text_margin, float horizontal_text_margin, int vertical_text_alignment,
    int horizontal_text_alignment, SDL_Color text_color);

void destroyLabel(Label** label);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Painting
 *----------------------------------------------------------------------------------------------------------------------
 */

void paintLabel(SDL_Renderer* renderer, const Label* label);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Text Metrics
 *----------------------------------------------------------------------------------------------------------------------
 */

int getNumLines(const char* text);

void setLineHeight(float* line_height, float font_size, float line_spacing, int font);

#endif //AFLICKEROFSTILLNESS_LABEL_H
