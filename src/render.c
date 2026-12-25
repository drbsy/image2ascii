#include "render.h"
#include "file_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include "stb_image_write.h"

static int utf8_next(const char *text, size_t length, size_t *index)
{
    if (text == NULL || index == NULL || *index >= length)
        return -1;

    unsigned char byte = (unsigned char)text[(*index)++];
    int codepoint;

    if (byte < 0x80)
    {
        codepoint = byte;
    }
    else if ((byte & 0xe0) == 0xc0 && *index < length)
    {
        codepoint = (byte & 0x1f) << 6;
        codepoint |= (unsigned char)text[(*index)++] & 0x3f;
    }
    else if ((byte & 0xf0) == 0xe0 && *index + 1 < length)
    {
        codepoint = (byte & 0x0f) << 12;
        codepoint |= ((unsigned char)text[(*index)++] & 0x3f) << 6;
        codepoint |= (unsigned char)text[(*index)++] & 0x3f;
    }
    else if ((byte & 0xf8) == 0xf0 && *index + 2 < length)
    {
        codepoint = (byte & 0x07) << 18;
        codepoint |= ((unsigned char)text[(*index)++] & 0x3f) << 12;
        codepoint |= ((unsigned char)text[(*index)++] & 0x3f) << 6;
        codepoint |= (unsigned char)text[(*index)++] & 0x3f;
    }
    else
    {
        codepoint = '?';
    }

    return codepoint;
}

int insert_glyph_cell(GlyphArray *array, GlyphCell *cell, size_t row, size_t col)
{
    if (array == NULL || cell == NULL)
        return 1;
    if (row >= array->rows || col >= array->cols)
        return 2;
    size_t index = (row * array->cols) + col;
    array->cells[index] = *cell;
    return 0;
}

int get_glyph_cell(GlyphArray *array, GlyphCell *cell, size_t row, size_t col)
{
    if (array == NULL || array->cells == NULL || cell == NULL)
        return 1;
    if (row >= array->rows || col >= array->cols)
        return 2;
    size_t index = (row * array->cols) + col;
    *cell = array->cells[index];
    return 0;
}

int font_setup(Font *font, size_t font_size, char *font_path)
{
    if (font == NULL || font_path == NULL)
        return 1;
    if (font_size == 0)
        return 2;
    if (is_file_exists(font_path) == false)
        return 3;
    char *font_format = get_file_format(font_path);
    if (font_format == NULL)
        return 4;
    bool valid_format = is_valid_font_format(font_format);
    free(font_format);
    if (valid_format == false)
        return 5;
    free(font->data);
    *font = (Font){.font_path = font_path, .font_size = font_size};
    return 0;
}

int load_font(Font *font)
{
    if (font == NULL)
        return 1;
    if (font->font_path == NULL || font->font_size == 0)
        return 2;

    const char *font_path = font->font_path;
    size_t font_size = font->font_size;
    free(font->data);
    *font = (Font){.font_path = font_path, .font_size = font_size};

    FILE *file = fopen(font->font_path, "rb");
    if (file == NULL)
        return 2;

    long size = -1;
    if (fseek(file, 0, SEEK_END) == 0)
        size = ftell(file);
    rewind(file);

    unsigned char *data = size >= 12 ? malloc(size) : NULL;
    int ok = data && fread(data, 1, size, file) == (size_t)size;
    fclose(file);

    int offset = ok ? stbtt_GetFontOffsetForIndex(data, 0) : -1;
    if (offset < 0 || !stbtt_InitFont(&font->info, data, offset))
    {
        free(data);
        return 2;
    }

    font->data = data;
    font->scale = stbtt_ScaleForPixelHeight(&font->info, (float)font->font_size);
    stbtt_GetFontVMetrics(&font->info, &font->ascent, &font->descent, &font->line_gap);
    return 0;
}

int font_free(Font *font)
{
    if (font == NULL)
        return 1;
    free(font->data);
    *font = (Font){0};
    return 0;
}

int init_glyph_array(GlyphArray *array, size_t rows, size_t cols)
{
    if (array == NULL)
        return 1;
    if (rows == 0 || cols == 0)
        return 2;
    if (rows > SIZE_MAX / cols ||
        rows * cols > SIZE_MAX / sizeof(GlyphCell))
        return 3;
    array->cells = malloc(rows * cols * sizeof(GlyphCell));
    if (array->cells == NULL)
        return 3;
    array->rows = rows;
    array->cols = cols;
    return 0;
}

int rasterize_glyph(const Font *font, int codepoint, unsigned char **bitmap,
                    int *width, int *height, int *x_off, int *y_off)
{
    if (font == NULL || bitmap == NULL || width == NULL || height == NULL || x_off == NULL || y_off == NULL)
        return 1;
    *bitmap = NULL;
    *width = 0;
    *height = 0;
    *x_off = 0;
    *y_off = 0;

    int x0, y0, x1, y1;
    stbtt_GetCodepointBitmapBox(&font->info, codepoint, font->scale, font->scale,
                                &x0, &y0, &x1, &y1);
    *x_off = x0;
    *y_off = y0;
    *width = x1 - x0;
    *height = y1 - y0;

    if (*width <= 0 || *height <= 0)
        return 2;

    size_t glyph_width = (size_t)*width;
    size_t glyph_height = (size_t)*height;
    if (glyph_width > SIZE_MAX / glyph_height)
        return 2;
    size_t buffer_size = glyph_width * glyph_height;
    *bitmap = malloc(buffer_size);
    if (*bitmap == NULL)
        return 2;

    stbtt_MakeCodepointBitmap(&font->info, *bitmap, *width, *height, *width, font->scale, font->scale, codepoint);
    return 0;
}

int init_render_conf(RenderConf *conf, size_t width, size_t height, size_t margin,
                     size_t char_spacing, size_t line_spacing, rgba bg_color,
                     bool transparent_background, Font *font)
{
    if (conf == NULL || font == NULL)
        return 1;
    if (width == 0 || height == 0)
        return 2;

    conf->width = width;
    conf->height = height;
    conf->margin = margin;
    conf->char_spacing = char_spacing;
    conf->line_spacing = line_spacing;
    conf->bg_color = bg_color;
    conf->transparent_background = transparent_background;
    conf->font = *font;

    return 0;
}

int render_text_to_image(const RenderConf *conf, const char *text, RenderedImage *output_image)
{
    if (conf == NULL || text == NULL || output_image == NULL)
        return 1;
    if (conf->width == 0 || conf->height == 0)
        return 2;

    int result = init_rendered_image(output_image, conf->width, conf->height, 4);
    if (result != 0)
        return result;
    result = clear_rendered_image(output_image, conf->transparent_background
                                  ? (rgba){0, 0, 0, 0}
                                  : conf->bg_color);
    if (result != 0)
    {
        free_rendered_image(output_image);
        return result;
    }

    int line_height = (int)((float)(conf->font.ascent - conf->font.descent) * conf->font.scale)
                    + (int)((float)conf->font.line_gap * conf->font.scale)
                    + (int)conf->line_spacing;
    if (line_height <= 0)
        line_height = (int)conf->font.font_size;

    size_t text_length = strlen(text);
    size_t index = 0;
    size_t row = 0;
    int pen_x = (int)conf->margin;
    int baseline = (int)conf->margin + (int)((float)conf->font.ascent * conf->font.scale);

    while (index < text_length)
    {
        int codepoint = utf8_next(text, text_length, &index);
        if (codepoint < 0)
            break;
        if (codepoint == '\n')
        {
            row++;
            pen_x = (int)conf->margin;
            baseline = (int)conf->margin
                     + (int)((float)conf->font.ascent * conf->font.scale)
                     + (int)row * line_height;
            continue;
        }

        int glyph = stbtt_FindGlyphIndex(&conf->font.info, codepoint);
        int advance_width = 0;
        int left_side_bearing = 0;
        stbtt_GetGlyphHMetrics(&conf->font.info, glyph,
                               &advance_width, &left_side_bearing);

        unsigned char *bitmap = NULL;
        int bitmap_width = 0;
        int bitmap_height = 0;
        int x_offset = 0;
        int y_offset = 0;
        int raster_result = rasterize_glyph(&conf->font, codepoint, &bitmap,
                                            &bitmap_width, &bitmap_height,
                                            &x_offset, &y_offset);
        if (raster_result == 0 && bitmap != NULL)
        {
            int destination_x = pen_x + x_offset;
            int destination_y = baseline + y_offset;

            for (int glyph_y = 0; glyph_y < bitmap_height; glyph_y++)
            {
                int image_y = destination_y + glyph_y;
                if (image_y < 0 || (size_t)image_y >= output_image->height)
                    continue;

                for (int glyph_x = 0; glyph_x < bitmap_width; glyph_x++)
                {
                    int image_x = destination_x + glyph_x;
                    if (image_x < 0 || (size_t)image_x >= output_image->width)
                        continue;

                    unsigned char coverage = bitmap[(size_t)glyph_y * bitmap_width + glyph_x];
                    if (coverage == 0)
                        continue;

                    size_t pixel_index = ((size_t)image_y * output_image->width
                                          + (size_t)image_x) * 4;
                    rgba foreground = {255, 255, 255, 255};

                    if (conf->transparent_background)
                    {
                        output_image->pixels[pixel_index + 0] = foreground.red;
                        output_image->pixels[pixel_index + 1] = foreground.green;
                        output_image->pixels[pixel_index + 2] = foreground.blue;
                        output_image->pixels[pixel_index + 3] = coverage;
                    }
                    else
                    {
                        rgba background = conf->bg_color;
                        unsigned int inverse = 255 - coverage;
                        output_image->pixels[pixel_index + 0] =
                            (uint8_t)((foreground.red * coverage + background.red * inverse) / 255);
                        output_image->pixels[pixel_index + 1] =
                            (uint8_t)((foreground.green * coverage + background.green * inverse) / 255);
                        output_image->pixels[pixel_index + 2] =
                            (uint8_t)((foreground.blue * coverage + background.blue * inverse) / 255);
                        output_image->pixels[pixel_index + 3] = 255;
                    }
                }
            }
            free(bitmap);
        }

        pen_x += (int)((float)advance_width * conf->font.scale)
               + (int)conf->char_spacing;
    }

    return 0;
}

int render_text_to_image_colored(const RenderConf *conf, const char *text,
                                 const unsigned char *source_pixels,
                                 int source_width, int source_height,
                                 int source_channels,
                                 RenderedImage *output_image)
{
    return render_text_to_image_styled(conf, text, source_pixels,
                                       source_width, source_height,
                                       source_channels, true, false,
                                       (rgba){255, 255, 255, 255},
                                       false, conf ? conf->bg_color : (rgba){0,0,0,255},
                                       output_image);
}

int render_text_to_image_styled(const RenderConf *conf, const char *text,
                                const unsigned char *source_pixels,
                                int source_width, int source_height,
                                int source_channels, bool use_truecolor,
                                bool use_foreground, rgba foreground,
                                bool use_background, rgba background,
                                RenderedImage *output_image)
{
    if (conf == NULL || text == NULL || source_pixels == NULL ||
        source_width <= 0 || source_height <= 0 || source_channels <= 0 ||
        output_image == NULL)
        return 1;

    rgba final_background = use_background ? background : conf->bg_color;
    int result = init_rendered_image(output_image, conf->width, conf->height, 4);
    if (result != 0)
        return result;
    result = clear_rendered_image(output_image, conf->transparent_background
                                  ? (rgba){0, 0, 0, 0}
                                  : final_background);
    if (result != 0)
    {
        free_rendered_image(output_image);
        return result;
    }

    int line_height = (int)((float)(conf->font.ascent - conf->font.descent) * conf->font.scale)
                    + (int)((float)conf->font.line_gap * conf->font.scale)
                    + (int)conf->line_spacing;
    if (line_height <= 0)
        line_height = (int)conf->font.font_size;

    size_t text_length = strlen(text);
    size_t index = 0;
    size_t text_row = 0;
    size_t text_column = 0;
    int pen_x = (int)conf->margin;
    int baseline = (int)conf->margin + (int)((float)conf->font.ascent * conf->font.scale);

    while (index < text_length)
    {
        int codepoint = utf8_next(text, text_length, &index);
        if (codepoint < 0)
            break;
        if (codepoint == '\n')
        {
            text_row++;
            text_column = 0;
            pen_x = (int)conf->margin;
            baseline = (int)conf->margin
                     + (int)((float)conf->font.ascent * conf->font.scale)
                     + (int)text_row * line_height;
            continue;
        }

        rgba glyph_foreground = use_foreground ? foreground : (rgba){255,255,255,255};
        size_t source_x = text_column;
        size_t source_y = text_row;
        if (use_truecolor &&
            source_x < (size_t)source_width && source_y < (size_t)source_height)
        {
            size_t source_index = (source_y * (size_t)source_width + source_x)
                                * (size_t)source_channels;
            glyph_foreground.red = source_pixels[source_index];
            glyph_foreground.green = source_channels >= 2
                ? source_pixels[source_index + 1] : glyph_foreground.red;
            glyph_foreground.blue = source_channels >= 3
                ? source_pixels[source_index + 2] : glyph_foreground.red;
            glyph_foreground.alpha = 255;
        }

        int glyph = stbtt_FindGlyphIndex(&conf->font.info, codepoint);
        int advance_width = 0;
        int left_side_bearing = 0;
        stbtt_GetGlyphHMetrics(&conf->font.info, glyph,
                               &advance_width, &left_side_bearing);

        unsigned char *bitmap = NULL;
        int bitmap_width = 0;
        int bitmap_height = 0;
        int x_offset = 0;
        int y_offset = 0;
        if (rasterize_glyph(&conf->font, codepoint, &bitmap,
                            &bitmap_width, &bitmap_height,
                            &x_offset, &y_offset) == 0 && bitmap != NULL)
        {
            int destination_x = pen_x + x_offset;
            int destination_y = baseline + y_offset;

            for (int glyph_y = 0; glyph_y < bitmap_height; glyph_y++)
            {
                int image_y = destination_y + glyph_y;
                if (image_y < 0 || (size_t)image_y >= output_image->height)
                    continue;
                for (int glyph_x = 0; glyph_x < bitmap_width; glyph_x++)
                {
                    int image_x = destination_x + glyph_x;
                    if (image_x < 0 || (size_t)image_x >= output_image->width)
                        continue;

                    unsigned char coverage =
                        bitmap[(size_t)glyph_y * bitmap_width + glyph_x];
                    if (coverage == 0)
                        continue;

                    size_t pixel_index =
                        ((size_t)image_y * output_image->width + (size_t)image_x) * 4;
                    unsigned int inverse = 255 - coverage;
                    if (conf->transparent_background)
                    {
                        output_image->pixels[pixel_index] = glyph_foreground.red;
                        output_image->pixels[pixel_index + 1] = glyph_foreground.green;
                        output_image->pixels[pixel_index + 2] = glyph_foreground.blue;
                        output_image->pixels[pixel_index + 3] = coverage;
                    }
                    else
                    {
                        output_image->pixels[pixel_index] =
                            (uint8_t)((glyph_foreground.red * coverage +
                                       final_background.red * inverse) / 255);
                        output_image->pixels[pixel_index + 1] =
                            (uint8_t)((glyph_foreground.green * coverage +
                                       final_background.green * inverse) / 255);
                        output_image->pixels[pixel_index + 2] =
                            (uint8_t)((glyph_foreground.blue * coverage +
                                       final_background.blue * inverse) / 255);
                        output_image->pixels[pixel_index + 3] = 255;
                    }
                }
            }
            free(bitmap);
        }

        pen_x += (int)((float)advance_width * conf->font.scale)
               + (int)conf->char_spacing;
        text_column++;
    }

    return 0;
}

uint8_t *get_pixel(const RenderedImage *image, size_t x, size_t y, size_t channel)
{
    if (image == NULL || x >= image->width || y >= image->height || channel >= image->channels)
        return NULL;
    return &image->pixels[(y * image->width + x) * image->channels + channel];
}

int clear_rendered_image(RenderedImage *image, rgba color)
{
    if (image == NULL || image->pixels == NULL)
        return 1;

    size_t pixel_count = image->width * image->height;
    for (size_t i = 0; i < pixel_count; i++)
    {
        size_t index = i * image->channels;
        if (image->channels >= 1)
            image->pixels[index] = color.red;
        if (image->channels >= 2)
            image->pixels[index + 1] = color.green;
        if (image->channels >= 3)
            image->pixels[index + 2] = color.blue;
        if (image->channels >= 4)
            image->pixels[index + 3] = color.alpha;
    }
    return 0;
}

int export_rendered_png(const RenderedImage *image, const char *path)
{
    if (image == NULL || image->pixels == NULL || path == NULL || path[0] == '\0')
        return 1;
    if (image->width == 0 || image->height == 0)
        return 2;
    if (image->width > (size_t)INT_MAX || image->height > (size_t)INT_MAX)
        return 2;
    if (image->channels != 3 && image->channels != 4)
        return 2;
    if (image->width > (size_t)INT_MAX / image->channels)
        return 2;

    int width = (int)image->width;
    int height = (int)image->height;
    int stride = (int)(image->width * image->channels);
    if (stbi_write_png(path, width, height, (int)image->channels,
                       image->pixels, stride) == 0)
        return 3;
    return 0;
}

int free_glyph_array(GlyphArray *array)
{
    if (array == NULL)
        return 1;
    free(array->cells);
    array->cells = NULL;
    array->rows = 0;
    array->cols = 0;
    return 0;
}

int free_render_conf(RenderConf *conf)
{
    if (conf == NULL)
        return 1;
    font_free(&conf->font);
    return 0;
}
int free_rendered_image(RenderedImage *image)
{
    if (image == NULL)
        return 1;
    free(image->pixels);
    image->pixels = NULL;
    image->width = 0;
    image->height = 0;
    image->channels = 0;
    return 0;
}
int init_rendered_image(RenderedImage *image, size_t width, size_t height, size_t channels)
{
    if (image == NULL)
        return 1;
    if (width == 0 || height == 0 || channels == 0)
        return 2;
    if (width > SIZE_MAX / height ||
        width * height > SIZE_MAX / channels)
        return 2;

    size_t buffer_size = width * height * channels;
    if (image->pixels != NULL)
        free(image->pixels);
    image->pixels = malloc(buffer_size);
    if (image->pixels == NULL)
    {
        image->width = 0;
        image->height = 0;
        image->channels = 0;
        return 3;
    }
    image->width = width;
    image->height = height;
    image->channels = channels;
    return 0;
}
