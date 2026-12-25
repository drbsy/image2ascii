#include "file_utils.h"
#include "stb_impl.h"
#include "utils.h"
#include "render.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdbool.h>
#include <libgen.h>
#include <sys/stat.h>
#include <limits.h>

typedef struct 
{
    const char* name;
    const char* flag;
    int scale;
} SizeOption;

int get_size_index(const char *size_flag, const SizeOption *sizes, int sizes_len);
static void find_png_font(char *font_path, size_t font_path_size);
static char *resolve_png_output_path(const char *path);
static bool parse_rgb_color(const char *text, rgba *color);
static bool parse_threshold(const char *text, int *value);

int main(int argc, char *argv[])
{
    char *executable_name = basename(argv[0]);
    char *output_path = NULL;
    char *font_path = NULL;
    char *file_path = NULL;
    char *size_flag = NULL;
    char *line_len_text = NULL;
    bool help_requested = false;

    int saliency_threshold = -1;
    int edge_threshold = -1;
    bool edge_enabled = false;
    bool color_enabled = false;
    bool truecolor_enabled = false;
    bool foreground_enabled = false;
    bool background_enabled = false;
    rgba foreground_color = {255, 255, 255, 255};
    rgba background_color = {0, 0, 0, 255};


    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "-help") == 0)
        {
            help_requested = true;
        }
        else if (strcmp(argv[i], "-salience") == 0 || strcmp(argv[i], "-sal") == 0)
        {
            if (i + 1 < argc &&
                parse_threshold(argv[i + 1], &saliency_threshold))
            {
                i++;
            }
            else
            {
                saliency_threshold = 128;
            }
        }
        else if (strcmp(argv[i], "-edge") == 0)
        {
            edge_enabled = true;
            if (i + 1 < argc &&
                parse_threshold(argv[i + 1], &edge_threshold))
            {
                i++;
            }
            else
            {
                edge_threshold = 64;
            }
        }
        else if (strcmp(argv[i], "-color") == 0 ||
                 strcmp(argv[i], "-colour") == 0)
        {
            color_enabled = true;
            truecolor_enabled = true;
        }
        else if (strcmp(argv[i], "-truecolor") == 0 ||
                 strcmp(argv[i], "-true-color") == 0)
        {
            color_enabled = true;
            truecolor_enabled = true;
        }
        else if (strcmp(argv[i], "-fg") == 0 || strcmp(argv[i], "-foreground") == 0)
        {
            if (i + 1 >= argc || !parse_rgb_color(argv[i + 1], &foreground_color))
            {
                printf("Usage error: -fg requires R,G,B or #RRGGBB.\n");
                return 1;
            }
            foreground_enabled = true;
            i++;
        }
        else if (strcmp(argv[i], "-bg") == 0 || strcmp(argv[i], "-background") == 0)
        {
            if (i + 1 >= argc || !parse_rgb_color(argv[i + 1], &background_color))
            {
                printf("Usage error: -bg requires R,G,B or #RRGGBB.\n");
                return 1;
            }
            background_enabled = true;
            i++;
        }
        else if (strcmp(argv[i], "-o") == 0)
        {
            if (i + 1 < argc && argv[i + 1][0] != '-')
            {
                output_path = argv[i + 1];
                i++;
            }
            else
            {
                printf("Usage error: -o requires an output path.\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "-font") == 0)
        {
            if (i + 1 < argc && argv[i + 1][0] != '-')
            {
                font_path = argv[i + 1];
                i++;
            }
            else
            {
                printf("Usage error: -font requires a font path.\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "-s") == 0 ||
                 strcmp(argv[i], "-m") == 0 ||
                 strcmp(argv[i], "-l") == 0 ||
                 strcmp(argv[i], "-xl") == 0 ||
                 strcmp(argv[i], "-xxl") == 0)
        {
            if (size_flag != NULL)
            {
                printf("Usage error: Specify only one size option.\n");
                return 1;
            }
            size_flag = argv[i];
        }
        else if (strcmp(argv[i], "-llen") == 0)
        {
            if (i + 1 >= argc)
            {
                printf("Usage error: -llen requires a positive line length.\n");
                return 1;
            }
            if (size_flag != NULL)
            {
                printf("Usage error: Specify only one size option.\n");
                return 1;
            }
            size_flag = "-llen";
            line_len_text = argv[++i];
        }
        else if (argv[i][0] == '-')
        {
            printf("Usage error: Unknown option \"%s\".\n", argv[i]);
            return 1;
        }
        else
        {
            if (file_path == NULL)
            {
                file_path = argv[i];
            }
            else
            {
                printf("Usage error: Unexpected argument \"%s\".\n", argv[i]);
                return 1;
            }
        }
    }
    if (help_requested)
    {
       printf( "Usage:\n"
                "       help        : %s -h or %s -help.\n"
                "       img2ascii   : %s \"Image_Path\" -(size) [options]\n"
                "       sizes       : small             = -s    || 1/24.\n"
                "                     medium            = -m    || 1/12.\n"
                "                     large             = -l    || 1/6 .\n"
                "                     extra large       = -xl   || 1/3 .\n"
                "                     extra extra large = -xxl  || 1/1 .\n"
                "                     custom line length = -llen || custom line length.\n"
                "       options     : -salience [val]   = -sal  || Apply saliency threshold (e.g., -sal 140).\n"
                "                     arguments        = May be specified in any order.\n"
                "                     -o <path>        = Export the rendered ASCII art as PNG.\n"
                "                     -font <path>     = Use a custom TTF, TTC, or OTF font.\n"
                "                     -edge [val]      = Detect edges (default threshold: 64).\n"
                "                     -color           = Print colored ASCII (ANSI terminal or PNG).\n"
                "                     -truecolor       = Use original source colors as foreground colors.\n"
                "                     -fg R,G,B        = Use a fixed foreground color (#RRGGBB also accepted).\n"
                "                     -bg R,G,B        = Use a fixed background color (#RRGGBB also accepted).\n"
            , executable_name, executable_name, executable_name);
        return 0;
    }
    
    SizeOption sizes[6] = {
            {"small"             , "-s"   , 24   },   
            {"medium"            , "-m"   , 12   },
            {"large"             , "-l"   , 6    },
            {"extra large"       , "-xl"  , 3    },
            {"extra extra large ", "-xxl" , 1    },
            {"costom line length", "-llen", -2   }
    };

    int sizes_len = sizeof(sizes) / sizeof(sizes[0]);

    if (file_path == NULL)
    {
        printf("Usage error: Missing image path.\n");
        return 1;
    }
    if (size_flag == NULL)
    {
        printf("Usage error: Missing size option.\n");
        return 1;
    }

    char *file_format = get_file_format(file_path);

    if (is_file_exists(file_path) == false)
    {
        printf("Path error: Invalid file path \"%s\" .\n", file_path);
        free(file_format);
        return 2;
    }

    if (is_valid_image_format(file_format) == false)
    {
        printf("Invalid file format\n");
        free(file_format);
        return 3;
    }
    
    int width, height, num_channels;
    unsigned char *image = load_image(file_path, &width, &height, &num_channels);
    if (image == NULL)
    {
        printf("Error: Failed to load image.\n");
        free(file_format);
        return 4;
    }
    if (width <= 0 || height <= 0 || num_channels <= 0)
    {
        printf("Error: Invalid image dimensions or corrupted file.\n");
        image_free(image);
        free(file_format);
        return 5;
    }

    int size_index = get_size_index(size_flag, sizes, sizes_len);

    float scale = 0;
    if (size_index == -1)
    {
        printf( "Input Error: Invalid size flag.\n"
                "help       : %s -h or %s -help.\n"
                ,  executable_name, executable_name);
        image_free(image);
        free(file_format);
        return 6;
    }
    else if (sizes[size_index].scale == -2)
    {
        char *end = NULL;
        long parsed_line_len = strtol(line_len_text, &end, 10);
        if (line_len_text == NULL || end == line_len_text ||
            *end != '\0' || parsed_line_len <= 0)
        {
            printf("Input Error: -llen requires a positive line length.\n");
            image_free(image);
            free(file_format);
            return 6;
        }
        size_t line_len = (size_t)parsed_line_len;
        scale =  get_llen_scale(width, line_len); 
    }
    else
    {
        scale = sizes[size_index].scale;
    }
    
    int final_width =   (int)((float)width  / scale);
    int final_height =  (int)(((float)height / scale)/ 2.0);
    if (scale <= 0.0f || final_width <= 0 || final_height <= 0 ||
        final_width > INT_MAX || final_height > INT_MAX)
    {
        printf("Input Error: Invalid output dimensions.\n");
        image_free(image);
        free(file_format);
        return 6;
    }
    
    unsigned char *resized_image = resize_image(image, width, height, 0,
                                                final_width, final_height, 0,
                                                num_channels, num_channels);

    if (resized_image == NULL)
    {
        printf("Error: Failed to resize image.\n");
        image_free(image);
        free(file_format);
        return 8;
    }

    char *ascii_art;
    if (edge_enabled)
    {
        ascii_art = image_2_ascii_edge(resized_image, final_width, final_height,
                                       num_channels, edge_threshold);
    }
    else
    {
        ascii_art = image_2_ascii(resized_image, final_width, final_height,
                                  num_channels, saliency_threshold);
    }
    if (ascii_art == NULL) 
    {
        printf("Error: Failed to transform image into ascii.\n");
        free(resized_image);
        image_free(image);
        free(file_format);
        return 9;
    }

    char *terminal_art = NULL;
    if ((color_enabled || truecolor_enabled || foreground_enabled ||
         background_enabled) && !edge_enabled)
    {
        terminal_art = image_2_ascii_styled(
            resized_image, final_width, final_height, num_channels,
            truecolor_enabled, foreground_enabled,
            foreground_color.red, foreground_color.green, foreground_color.blue,
            background_enabled,
            background_color.red, background_color.green, background_color.blue);
        if (terminal_art == NULL)
        {
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 9;
        }
        printf("%s", terminal_art);
    }
    else
    {
        printf("%s", ascii_art);
    }

    if (output_path != NULL)
    {
        char default_font[512];
        find_png_font(default_font, sizeof(default_font));

        const char *selected_font = font_path != NULL ? font_path : default_font;
        if (selected_font[0] == '\0')
        {
            printf("Error: No supported font found. Use -font <path>.\n");
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 10;
        }

        Font font = {0};
        if (font_setup(&font, 24, (char *)selected_font) != 0 ||
            load_font(&font) != 0)
        {
            printf("Error: Failed to load font \"%s\".\n", selected_font);
            font_free(&font);
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 11;
        }

        size_t max_columns = 0;
        size_t columns = 0;
        size_t rows = 1;
        for (const char *cursor = ascii_art; *cursor != '\0'; cursor++)
        {
            if (*cursor == '\n')
            {
                if (columns > max_columns)
                    max_columns = columns;
                columns = 0;
                rows++;
            }
            else
            {
                columns++;
            }
        }
        if (columns > max_columns)
            max_columns = columns;
        if (rows > 1 && ascii_art[strlen(ascii_art) - 1] == '\n')
            rows--;

        int advance_width = (int)((float)font.ascent * font.scale);
        int left_side_bearing = 0;
        stbtt_GetGlyphHMetrics(&font.info, stbtt_FindGlyphIndex(&font.info, 'M'),
                               &advance_width, &left_side_bearing);
        advance_width = (int)((float)advance_width * font.scale);
        if (advance_width <= 0)
            advance_width = 15;

        int line_height = (int)((float)(font.ascent - font.descent) * font.scale)
                        + (int)((float)font.line_gap * font.scale);
        if (line_height <= 0)
            line_height = 24;

        const size_t margin = 16;
        const size_t char_spacing = 1;
        const size_t line_spacing = 2;
        if (max_columns > (SIZE_MAX - margin * 2) / ((size_t)advance_width + char_spacing) ||
            rows > (SIZE_MAX - margin * 2) / ((size_t)line_height + line_spacing))
        {
            printf("Error: Render dimensions are too large.\n");
            font_free(&font);
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 12;
        }
        size_t image_width = margin * 2 + max_columns * ((size_t)advance_width + char_spacing);
        size_t image_height = margin * 2 + rows * ((size_t)line_height + line_spacing);

        RenderConf conf;
        if (init_render_conf(&conf, image_width, image_height, margin,
                             char_spacing, line_spacing,
                             background_enabled ? background_color : (rgba){0, 0, 0, 255},
                             false, &font) != 0)
        {
            printf("Error: Failed to initialize PNG render configuration.\n");
            font_free(&font);
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 12;
        }

        RenderedImage rendered = {0};
        int render_result;
        if (truecolor_enabled || foreground_enabled || background_enabled)
        {
            render_result = render_text_to_image_styled(
                &conf, ascii_art, resized_image, final_width, final_height,
                num_channels, truecolor_enabled,
                foreground_enabled, foreground_color,
                background_enabled, background_color,
                &rendered);
        }
        else
        {
            render_result = render_text_to_image(&conf, ascii_art, &rendered);
        }
        if (render_result != 0)
        {
            printf("Error: Failed to render ASCII art.\n");
            free_render_conf(&conf);
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 13;
        }

        char *resolved_output_path = resolve_png_output_path(output_path);
        if (resolved_output_path == NULL)
        {
            printf("Error: Invalid PNG output path \"%s\".\n", output_path);
            free_rendered_image(&rendered);
            free_render_conf(&conf);
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 14;
        }

        if (export_rendered_png(&rendered, resolved_output_path) != 0)
        {
            printf("Error: Failed to export PNG \"%s\".\n", resolved_output_path);
            free(resolved_output_path);
            free_rendered_image(&rendered);
            free_render_conf(&conf);
            free(terminal_art);
            free(ascii_art);
            image_free(resized_image);
            image_free(image);
            free(file_format);
            return 14;
        }

        printf("PNG exported to %s\n", resolved_output_path);
        free(resolved_output_path);
        free_rendered_image(&rendered);
        free_render_conf(&conf);
    }

    free(terminal_art);
    free(ascii_art);
    image_free(resized_image);
    image_free(image);
    free(file_format);
    return 0;
}

static bool parse_threshold(const char *text, int *value)
{
    if (text == NULL || value == NULL)
        return false;

    char *end = NULL;
    long parsed = strtol(text, &end, 10);
    if (end == text || *end != '\0' || parsed < 0 || parsed > 255)
        return false;

    *value = (int)parsed;
    return true;
}

static bool parse_rgb_color(const char *text, rgba *color)
{
    if (text == NULL || color == NULL)
        return false;

    if (text[0] == '#')
    {
        if (strlen(text) != 7)
            return false;
        char *end = NULL;
        unsigned long value = strtoul(text + 1, &end, 16);
        if (end == NULL || *end != '\0')
            return false;
        color->red = (uint8_t)((value >> 16) & 0xff);
        color->green = (uint8_t)((value >> 8) & 0xff);
        color->blue = (uint8_t)(value & 0xff);
        color->alpha = 255;
        return true;
    }

    int red, green, blue;
    char extra;
    if (sscanf(text, "%d,%d,%d%c", &red, &green, &blue, &extra) != 3)
        return false;
    if (red < 0 || red > 255 || green < 0 || green > 255 ||
        blue < 0 || blue > 255)
        return false;

    color->red = (uint8_t)red;
    color->green = (uint8_t)green;
    color->blue = (uint8_t)blue;
    color->alpha = 255;
    return true;
}

static void find_png_font(char *font_path, size_t font_path_size)
{
    if (font_path == NULL || font_path_size == 0)
        return;
    font_path[0] = '\0';

    const char *candidates[] = {
        "assets/fonts/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
    };

    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++)
    {
        if (is_file_exists((char *)candidates[i]))
        {
            snprintf(font_path, font_path_size, "%s", candidates[i]);
            return;
        }
    }
}

static char *resolve_png_output_path(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return NULL;

    struct stat path_stat;
    if (stat(path, &path_stat) == 0 && S_ISDIR(path_stat.st_mode))
    {
        size_t path_length = strlen(path);
        bool needs_separator = path_length > 0 && path[path_length - 1] != '/';
        size_t result_length = path_length + (needs_separator ? 1 : 0) + strlen("ascii-art.png") + 1;
        char *result = malloc(result_length);
        if (result == NULL)
            return NULL;

        snprintf(result, result_length, "%s%sascii-art.png",
                 path, needs_separator ? "/" : "");
        return result;
    }

    size_t result_length = strlen(path) + 1;
    char *result = malloc(result_length);
    if (result == NULL)
        return NULL;
    memcpy(result, path, result_length);
    return result;
}

int get_size_index(const char *size_flag, const SizeOption *sizes, int sizes_len)
{
    if (size_flag == NULL || *size_flag == '\0')
    {
        return 1; 
    }
    else
    {
        for (int i = 0; i < sizes_len ; i++)
        {
            if (strcasecmp(size_flag, sizes[i].flag) == 0)
            {
                return i;
            }
        }
    }
    return -1;   
}
