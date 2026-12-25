#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct
{
    uint8_t red, green,blue,alpha;
}rgba;

typedef struct
{
    const char *font_path;
    size_t font_size;
}Font;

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


#endif 