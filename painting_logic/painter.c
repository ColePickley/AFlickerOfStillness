#define STB_TRUETYPE_IMPLEMENTATION

#include "painter.h"
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

uint8_t* g_font_buffer_klarissa;
stbtt_fontinfo g_font_klarissa;
uint8_t* g_font_buffer_pixeloid;
stbtt_fontinfo g_font_pixeloid;

bool initPainter(void) {
    // get directory
    const char* base_path = SDL_GetBasePath();
    if (!base_path) {
        SDL_Log("Could not determine base path: %s", SDL_GetError());
        return false;
    }

    /*
     * Klarissa
     */

    char font_path_1[512];
    SDL_snprintf(font_path_1, sizeof(font_path_1), "%sfonts/fonts/klarissa.regular.ttf", base_path);
    SDL_IOStream* font_file_1 = SDL_IOFromFile(font_path_1, "rb");
    if (!font_file_1) {
        SDL_Log("Failed to open g_font file: %s", font_path_1);
        return false;
    }

    if (SDL_SeekIO(font_file_1, 0, SDL_IO_SEEK_END) < 0) {
        SDL_Log("Failed to seek to end of font file: %s", SDL_GetError());
        SDL_CloseIO(font_file_1);
        return false;
    }
    const Sint64 size_1 = SDL_TellIO(font_file_1);
    if (size_1 < 0) {
        SDL_Log("Failed to determine font file size: %s", SDL_GetError());
        SDL_CloseIO(font_file_1);
        return false;
    }
    if (SDL_SeekIO(font_file_1, 0, SDL_IO_SEEK_SET) < 0) {
        SDL_Log("Failed to rewind font file: %s", SDL_GetError());
        SDL_CloseIO(font_file_1);
        return false;
    }

    g_font_buffer_klarissa = malloc(size_1);
    if (!g_font_buffer_klarissa) {
        SDL_CloseIO(font_file_1);
        return false;
    }

    if (SDL_ReadIO(font_file_1, g_font_buffer_klarissa, (size_t) size_1) != (size_t) size_1) {
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        SDL_CloseIO(font_file_1);
        return false;
    }
    SDL_CloseIO(font_file_1);

    if (!stbtt_InitFont(&g_font_klarissa, g_font_buffer_klarissa,
            stbtt_GetFontOffsetForIndex(g_font_buffer_klarissa, 0))) {
        SDL_Log("Failed to initialize standard g_font structure.");
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        return false;
    }

    /*
     * Cariopixel
     */

    char font_path_2[512];
    SDL_snprintf(font_path_2, sizeof(font_path_2), "%sfonts/pixeloid.sans-bold.ttf", base_path);
    SDL_IOStream* font_file_2 = SDL_IOFromFile(font_path_2, "rb");
    if (!font_file_2) {
        SDL_Log("Failed to open g_font file: %s", font_path_2);
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        return false;
    }

    if (SDL_SeekIO(font_file_2, 0, SDL_IO_SEEK_END) < 0) {
        SDL_Log("Failed to seek to end of font file: %s", SDL_GetError());
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        SDL_CloseIO(font_file_2);
        return false;
    }
    const Sint64 size_2 = SDL_TellIO(font_file_2);
    if (size_2 < 0) {
        SDL_Log("Failed to determine font file size: %s", SDL_GetError());
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        SDL_CloseIO(font_file_2);
        return false;
    }
    if (SDL_SeekIO(font_file_2, 0, SDL_IO_SEEK_SET) < 0) {
        SDL_Log("Failed to rewind font file: %s", SDL_GetError());
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        SDL_CloseIO(font_file_2);
        return false;
    }

    g_font_buffer_pixeloid = malloc(size_2);
    if (!g_font_buffer_pixeloid) {
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        SDL_CloseIO(font_file_2);
        return false;
    }

    if (SDL_ReadIO(font_file_2, g_font_buffer_pixeloid, (size_t) size_2) != (size_t) size_2) {
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        free(g_font_buffer_pixeloid);
        g_font_buffer_pixeloid = NULL;
        SDL_CloseIO(font_file_2);
        return false;
    }
    SDL_CloseIO(font_file_2);

    if (!stbtt_InitFont(&g_font_pixeloid, g_font_buffer_pixeloid,
            stbtt_GetFontOffsetForIndex(g_font_buffer_pixeloid, 0))) {
        SDL_Log("Failed to initialize standard g_font structure.");
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
        free(g_font_buffer_pixeloid);
        g_font_buffer_pixeloid = NULL;
        return false;
    }

    return true;
}

void destroyPainter(void) {
    if (g_font_buffer_klarissa) {
        free(g_font_buffer_klarissa);
        g_font_buffer_klarissa = NULL;
    }
    if (g_font_buffer_pixeloid) {
        free(g_font_buffer_pixeloid);
        g_font_buffer_pixeloid = NULL;
    }
}

void paintPolygon(SDL_Renderer* renderer, const int num_pts, const SDL_FPoint points[num_pts], const SDL_Color color) {
    if (renderer == NULL) {
        SDL_Log("Failed to paint polygon: renderer is NULL");
        return;
    }
    if (points == NULL) {
        SDL_Log("Failed to paint polygon: points is NULL");
        return;
    }
    if (num_pts < 3) {
        SDL_Log("Failed to paint polygon: num_pts is less than 3");
        return;
    }

    SDL_Vertex pts[num_pts];
    for (int i = 0; i < num_pts; i++) {
        pts[i].position = points[i];
        pts[i].color = (SDL_FColor) {
            .r = (float) color.r / 255.0f,
            .g = (float) color.g / 255.0f,
            .b = (float) color.b / 255.0f,
            .a = (float) color.a / 255.0f
        };
        pts[i].tex_coord = (SDL_FPoint) {.x = 0.0f, .y = 0.0f};
    }
    SDL_RenderGeometry(renderer, NULL, pts, num_pts, NULL, 0);
}

void paintCircle(SDL_Renderer* renderer, const Circle* circle, const SDL_Color color) {
    if (renderer == NULL) {
        SDL_Log("Failed to paint circle: renderer is NULL");
        return;
    }
    if (circle == NULL) {
        SDL_Log("Failed to paint circle: circle is NULL");
        return;
    }
    if (circle->num_segments <= 0 || circle->num_segments > MAX_ARC_SEGMENTS) {
        SDL_Log("Failed to paint circle: circle->num_segments is invalid");
        return;
    }

    //convert SDL_Color to SDL_FColor
    const SDL_FColor fcolor = {
        .r = (float) color.r / 255.0f,
        .g = (float) color.g / 255.0f,
        .b = (float) color.b / 255.0f,
        .a = (float) color.a / 255.0f
    };
    //Create vertex and index arrays
    SDL_Vertex vertices[(MAX_ARC_SEGMENTS + 1) * 2];
    int indices[MAX_ARC_SEGMENTS * 6];
    const float angle_step = (circle->end_angle - circle->start_angle) / (float) circle->num_segments;
    for (int i = 0; i <= circle->num_segments; i++) {\
        const float angle = (float) ((circle->start_angle + (double) i * angle_step) * (PI / 180.0));
        const float cos_angle = cosf(angle);
        const float sin_angle = sinf(angle);
        const int v = i * 2;
        vertices[v].position = (SDL_FPoint) {
            .x = circle->x + cos_angle * circle->outer_radius,
            .y = circle->y + sin_angle * circle->outer_radius
        };
        vertices[v + 1].position = (SDL_FPoint) {
            .x = circle->x + cos_angle * circle->inner_radius,
            .y = circle->y + sin_angle * circle->inner_radius
        };
        vertices[v].color = fcolor;
        vertices[v + 1].color = fcolor;
        vertices[v].tex_coord = (SDL_FPoint) {.x = 0, .y = 0};
        vertices[v + 1].tex_coord = (SDL_FPoint) {.x = 0, .y = 0};
        if (i < circle->num_segments) {
            const int idx = i * 6;
            indices[idx] = v;
            indices[idx + 1] = v + 1;
            indices[idx + 2] = v + 2;
            indices[idx + 3] = v + 2;
            indices[idx + 4] = v + 1;
            indices[idx + 5] = v + 3;
        }
    }
    SDL_RenderGeometry(renderer, NULL, vertices, (circle->num_segments + 1) * 2,
        indices, circle->num_segments * 6);
}

void paintGradientCircle(SDL_Renderer* renderer, const Circle* circle, const SDL_Color start_color,
        const SDL_Color end_color) {
    if (renderer == NULL) {
        SDL_Log("Failed to paint circle: renderer is NULL");
        return;
    }
    if (circle == NULL) {
        SDL_Log("Failed to paint circle: circle is NULL");
        return;
    }
    if (circle->num_segments <= 0 || circle->num_segments > MAX_ARC_SEGMENTS) {
        SDL_Log("Failed to paint circle: circle->num_segments is invalid");
        return;
    }

    //convert SDL_Color to SDL_FColor
    const SDL_FColor start_fcolor = {
        .r = (float) start_color.r / 255.0f,
        .g = (float) start_color.g / 255.0f,
        .b = (float) start_color.b / 255.0f,
        .a = (float) start_color.a / 255.0f
    };
    const SDL_FColor end_fcolor = {
        .r = (float) end_color.r / 255.0f,
        .g = (float) end_color.g / 255.0f,
        .b = (float) end_color.b / 255.0f,
        .a = (float) end_color.a / 255.0f
    };
    const SDL_FColor step_fcolor = {
        .r = (end_fcolor.r - start_fcolor.r) / (float) circle->num_segments,
        .g = (end_fcolor.g - start_fcolor.g) / (float) circle->num_segments,
        .b = (end_fcolor.b - start_fcolor.b) / (float) circle->num_segments,
        .a = (end_fcolor.a - start_fcolor.a) / (float) circle->num_segments
    };
    //Create vertex and index arrays
    SDL_Vertex vertices[(MAX_ARC_SEGMENTS + 1) * 2];
    int indices[MAX_ARC_SEGMENTS * 6];
    const float angle_step = (circle->end_angle - circle->start_angle) / (float) circle->num_segments;
    for (int i = 0; i <= circle->num_segments; i++) {\
        const float angle = (float) ((circle->start_angle + (double) i * angle_step) * (PI / 180.0));
        const float cos_angle = cosf(angle);
        const float sin_angle = sinf(angle);
        const int v = i * 2;
        vertices[v].position = (SDL_FPoint) {
            .x = circle->x + cos_angle * circle->outer_radius,
            .y = circle->y + sin_angle * circle->outer_radius
        };
        vertices[v + 1].position = (SDL_FPoint) {
            .x = circle->x + cos_angle * circle->inner_radius,
            .y = circle->y + sin_angle * circle->inner_radius
        };
        const SDL_FColor new_fcolor = {
            .r = start_fcolor.r + step_fcolor.r * (float) i,
            .g = start_fcolor.g + step_fcolor.g * (float) i,
            .b = start_fcolor.b + step_fcolor.b * (float) i,
            .a = start_fcolor.a + step_fcolor.a * (float) i
        };
        vertices[v].color = new_fcolor;
        vertices[v + 1].color = new_fcolor;
        vertices[v].tex_coord = (SDL_FPoint) {.x = 0, .y = 0};
        vertices[v + 1].tex_coord = (SDL_FPoint) {.x = 0, .y = 0};
        if (i < circle->num_segments) {
            const int idx = i * 6;
            indices[idx] = v;
            indices[idx + 1] = v + 1;
            indices[idx + 2] = v + 2;
            indices[idx + 3] = v + 2;
            indices[idx + 4] = v + 1;
            indices[idx + 5] = v + 3;
        }
    }
    SDL_RenderGeometry(renderer, NULL, vertices, (circle->num_segments + 1) * 2,
        indices, circle->num_segments * 6);
}

void paintText(SDL_Renderer* renderer, const char* text, const SDL_FPoint p, const float font_size,
        const SDL_Color color, const int font) {
    if (renderer == NULL) {
        SDL_Log("Failed to paint text: renderer is NULL");
        return;
    }
    if (text == NULL) {
        SDL_Log("Failed to paint text: text is NULL");
        return;
    }
    if (font_size <= 0.0f) {
        SDL_Log("Failed to paint text: font size is <= 0.0f");
        return;
    }
    if (font == FONT_KLARISSA && !g_font_buffer_klarissa || font == FONT_PIXELOID && !g_font_buffer_pixeloid) {
        SDL_Log("Failed to paint text: font buffer is invalid");
        return;
    }
    if (font != FONT_KLARISSA && font != FONT_PIXELOID) {
        SDL_Log("Failed to paint text: font type is invalid");
        return;
    }
    // get vertical g_font metrics
    float scale;
    if (font == FONT_KLARISSA) {
        scale = stbtt_ScaleForPixelHeight(&g_font_klarissa, font_size);
    } else {
        scale = stbtt_ScaleForPixelHeight(&g_font_pixeloid, font_size);
    }
    int ascent, descent, line_gap;
    if (font == FONT_KLARISSA) {
        stbtt_GetFontVMetrics(&g_font_klarissa, &ascent, &descent, &line_gap);
    } else {
        stbtt_GetFontVMetrics(&g_font_pixeloid, &ascent, &descent, &line_gap);
    }
    const int base_line = (int) p.y + (int) ((float) ascent * scale);
    // paint individual characters
    float current_x = p.x;
    for (int i = 0; text[i] != '\0'; ++i) {
        int advance, lsb;
        int c_x1, c_y1, c_x2, c_y2;
        if (font == FONT_KLARISSA) {
            stbtt_GetCodepointHMetrics(&g_font_klarissa, text[i], &advance, &lsb);
            stbtt_GetCodepointBitmapBox(&g_font_klarissa, text[i], scale, scale, &c_x1, &c_y1,
                &c_x2, &c_y2);
        } else {
            stbtt_GetCodepointHMetrics(&g_font_pixeloid, text[i], &advance, &lsb);
            stbtt_GetCodepointBitmapBox(&g_font_pixeloid, text[i], scale, scale, &c_x1, &c_y1,
                &c_x2, &c_y2);
        }
        const int glyph_w = c_x2 - c_x1;
        const int glyph_h = c_y2 - c_y1;
        if (glyph_w > 0 && glyph_h > 0) {
            uint8_t* bitmap = malloc(glyph_w * glyph_h);
            if (bitmap == NULL) {
                SDL_Log("Failed to paint text: Failed to allocate memory for bitmap");
                return;
            }
            if (font == FONT_KLARISSA) {
                stbtt_MakeCodepointBitmap(&g_font_klarissa, bitmap, glyph_w, glyph_h, glyph_w, scale,
                    scale, text[i]);
            } else {
                stbtt_MakeCodepointBitmap(&g_font_pixeloid, bitmap, glyph_w, glyph_h, glyph_w, scale,
                    scale, text[i]);
            }
            for (int gy = 0; gy < glyph_h; ++gy) {
                for (int gx = 0; gx < glyph_w; ++gx) {
                    const uint8_t alpha = (int) ((float) bitmap[gy * glyph_w + gx] * (float) color.a / 255.0f);
                    const int screen_x = (int)current_x + c_x1 + gx;
                    const int screen_y = base_line + c_y1 + gy;
                    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);
                    SDL_RenderPoint(renderer, (float) screen_x, (float) screen_y);
                }
            }
            free(bitmap);
        }
        current_x += (float) advance * scale;
        if (text[i + 1] != '\0') {
            if (font == FONT_KLARISSA) {
                current_x += (float) stbtt_GetCodepointKernAdvance(&g_font_klarissa, text[i], text[i + 1]) *
                    scale;
            } else {
                current_x += (float) stbtt_GetCodepointKernAdvance(&g_font_pixeloid, text[i], text[i + 1]) *
                    scale;
            }
        }
    }
}
