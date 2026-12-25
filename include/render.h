#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "stb_truetype.h"

typedef struct
{
    uint8_t red, green,blue,alpha;
}rgba;

typedef struct
{
    const char *font_path;
    size_t font_size;
    unsigned char *data;
    stbtt_fontinfo info;
    float scale;
    int ascent, descent, line_gap;
} Font;

typedef struct
{
    char ch;
    rgba fg_color;
    rgba bg_color;
}GlyphCell;

typedef struct
{
    GlyphCell *cells;
    size_t cols, rows;
}GlyphArray;

typedef enum
{
    COLOR_GRAYSCALE,
    COLOR_FG,
    COLOR_BG,
}ColorMode;

typedef struct
{
    size_t width, height, margin, char_spacing, line_spacing;
    rgba bg_color;
    bool transparent_background;
    Font font;
}RenderConf;

typedef struct 
{
    uint8_t *pixels;
    size_t width, height, channels;
}RenderedImage;

int font_setup(Font *font, size_t font_size, char *font_path);
int load_font(Font *font);
int font_free(Font *font);
int init_glyph_array(GlyphArray *array, size_t rows, size_t cols);
int free_glyph_array(GlyphArray *array);
int insert_glyph_cell(GlyphArray *array, GlyphCell *cell, size_t row, size_t col);
int get_glyph_cell(GlyphArray *array, GlyphCell *cell, size_t row, size_t col);
int rasterize_glyph(const Font *font, int codepoint, unsigned char **bitmap,
                    int *width, int *height, int *x_off, int *y_off);
int init_render_conf(RenderConf *conf, size_t width, size_t height, size_t margin,
                     size_t char_spacing, size_t line_spacing, rgba bg_color,
                     bool transparent_background, Font *font);
int free_render_conf(RenderConf *conf);
int init_rendered_image(RenderedImage *image, size_t width, size_t height, size_t channels);
int clear_rendered_image(RenderedImage *image, rgba color);
int free_rendered_image(RenderedImage *image);
uint8_t *get_pixel(const RenderedImage *image, size_t x, size_t y, size_t channel);
int render_text_to_image(const RenderConf *conf, const char *text, RenderedImage *output_image);
int render_text_to_image_colored(const RenderConf *conf, const char *text,
                                 const unsigned char *source_pixels,
                                 int source_width, int source_height,
                                 int source_channels,
                                 RenderedImage *output_image);
int render_text_to_image_styled(const RenderConf *conf, const char *text,
                                const unsigned char *source_pixels,
                                int source_width, int source_height,
                                int source_channels, bool use_truecolor,
                                bool use_foreground, rgba foreground,
                                bool use_background, rgba background,
                                RenderedImage *output_image);
int export_rendered_png(const RenderedImage *image, const char *path);

#endif 