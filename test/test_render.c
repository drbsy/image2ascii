#include "render.h"
#include "file_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(void)
{
    Font font = {0};
    if (font_setup(&font, 24, "assets/fonts/AdwaitaMonoNerdFont-Bold.ttf") != 0)
        return 1;
    if (load_font(&font) != 0)
        return 2;

    unsigned char *bitmap = NULL;
    int width = 0;
    int height = 0;
    int x_offset = 0;
    int y_offset = 0;
    if (rasterize_glyph(&font, '@', &bitmap, &width, &height,
                        &x_offset, &y_offset) != 0)
    {
        font_free(&font);
        return 3;
    }

    int bright_pixels = 0;
    for (int i = 0; i < width * height; i++)
    {
        if (bitmap[i] > 128)
            bright_pixels++;
    }
    free(bitmap);
    if (width <= 0 || height <= 0 || bright_pixels == 0)
    {
        font_free(&font);
        return 4;
    }

    RenderConf conf;
    if (init_render_conf(&conf, 344, 557, 16, 1, 2,
                         (rgba){0, 0, 0, 255}, false, &font) != 0)
    {
        font_free(&font);
        return 5;
    }

    RenderedImage image = {0};
    FILE *text_file = fopen("/tmp/ascii3.txt", "rb");
    char text[4096] = "@#.=+";
    if (text_file != NULL)
    {
        size_t text_size = fread(text, 1, sizeof(text) - 1, text_file);
        text[text_size] = '\0';
        fclose(text_file);
        char *png_status = strstr(text, "\nPNG exported");
        if (png_status != NULL)
            *png_status = '\0';
    }

    if (render_text_to_image(&conf, text, &image) != 0)
    {
        font_free(&font);
        return 6;
    }

    int non_black_pixels = 0;
    for (size_t y = 0; y < image.height; y++)
    {
        for (size_t x = 0; x < image.width; x++)
        {
            size_t index = (y * image.width + x) * 4;
            if (image.pixels[index] != 0 ||
                image.pixels[index + 1] != 0 ||
                image.pixels[index + 2] != 0)
                non_black_pixels++;
        }
    }

    if (export_rendered_png(&image, "/tmp/test_render_output.png") != 0)
    {
        free_rendered_image(&image);
        free_render_conf(&conf);
        return 8;
    }

    if (access("/tmp/test_render_output.png", F_OK) != 0)
    {
        free_rendered_image(&image);
        free_render_conf(&conf);
        return 9;
    }

    free_rendered_image(&image);
    free_render_conf(&conf);
    if (non_black_pixels == 0)
        return 7;

    return 0;
}
