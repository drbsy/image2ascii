#include "utils.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

int get_pixel_brightness(int red, int green, int blue);
char pixel_to_ascii(int red, int green, int blue);
int saliency_dedector(unsigned char *saliency_image , const unsigned char *gray_image,const int width,const int height, int threshold);
unsigned char *image_2_gray(const unsigned char *image,const int width,const int height,const int num_channel);

char pixel_to_ascii(int red, int green, int blue)
{
    const char *chars = " .:-=+#%@";
    char chars_num = strlen(chars);
    int pixel_brightness = get_pixel_brightness(red, green, blue);
    int index = pixel_brightness * (chars_num -1) / 255;
    return chars[index];
}

int get_pixel_brightness(int red, int green, int blue)
{
    //return (int)floor((red + green + blue) / 3.0);
    return (int)floor(0.299 * red + 0.587 * green + 0.114 * blue);
}

char *image_2_ascii(const unsigned char *image,const int width,const int height,const int num_channel, int saliency_threshold)
{
    if (image == NULL || width <= 0 || height <= 0 || num_channel <= 0)
    {
        return NULL;
    }

    size_t row_size = (size_t)width + 1;
    if (row_size > SIZE_MAX / (size_t)height)
        return NULL;
    size_t ascii_return_size = row_size * (size_t)height + 1;
    if ((size_t)width > SIZE_MAX / (size_t)height)
        return NULL;
    char *ascii_return = malloc(ascii_return_size);
    unsigned char *gray_image = image_2_gray(image, width, height, num_channel);
    unsigned char *saliency_image = malloc((size_t)width * height);
    if (ascii_return == NULL || gray_image == NULL || saliency_image == NULL)
    {
        free(ascii_return);
        free(gray_image);
        free(saliency_image);
        return NULL;
    }

    if (saliency_threshold >= 0)
    {
        if (saliency_dedector(saliency_image, gray_image, width, height, saliency_threshold) != 0)
        {
            free(ascii_return);
            free(gray_image);
            free(saliency_image);
            return NULL;
        }
    }
    else
    {
        memcpy(saliency_image, gray_image, (size_t)width * height);
    }

    size_t j = 0;
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            unsigned char saliency = saliency_image[(size_t)y * width + x];
            ascii_return[j++] = pixel_to_ascii(saliency, saliency, saliency);
        }
        ascii_return[j++] = '\n';
    }
    ascii_return[j] = '\0';

    free(gray_image);
    free(saliency_image);
    return ascii_return;
}

char *image_2_ascii_edge(const unsigned char *image, int width, int height,
                         int num_channel, int threshold)
{
    if (image == NULL || width <= 0 || height <= 0 || num_channel <= 0)
        return NULL;
    if (threshold < 0)
        threshold = 64;
    if (threshold > 255)
        threshold = 255;

    if ((size_t)width > SIZE_MAX / (size_t)height)
        return NULL;
    size_t pixel_count = (size_t)width * (size_t)height;
    size_t row_size = (size_t)width + 1;
    if (row_size > SIZE_MAX / (size_t)height)
        return NULL;

    unsigned char *gray = image_2_gray(image, width, height, num_channel);
    if (gray == NULL)
        return NULL;

    unsigned char *edges = malloc(pixel_count);
    char *ascii_return = malloc(row_size * (size_t)height + 1);
    if (edges == NULL || ascii_return == NULL)
    {
        free(gray);
        free(edges);
        free(ascii_return);
        return NULL;
    }

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            int left = x > 0 ? gray[(size_t)y * width + x - 1] : gray[(size_t)y * width + x];
            int right = x + 1 < width ? gray[(size_t)y * width + x + 1] : gray[(size_t)y * width + x];
            int top = y > 0 ? gray[(size_t)(y - 1) * width + x] : gray[(size_t)y * width + x];
            int bottom = y + 1 < height ? gray[(size_t)(y + 1) * width + x] : gray[(size_t)y * width + x];
            int gx = right - left;
            int gy = bottom - top;
            int magnitude = (int)sqrt((double)(gx * gx + gy * gy));
            if (magnitude > 255)
                magnitude = 255;
            edges[(size_t)y * width + x] = magnitude >= threshold
                ? (unsigned char)magnitude
                : 0;
        }
    }

    size_t index = 0;
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            unsigned char edge = edges[(size_t)y * width + x];
            ascii_return[index++] = edge == 0 ? ' ' : pixel_to_ascii(edge, edge, edge);
        }
        ascii_return[index++] = '\n';
    }
    ascii_return[index] = '\0';

    free(edges);
    free(gray);
    return ascii_return;
}

char *image_2_ascii_colored(const unsigned char *image, int width, int height,
                            int num_channel)
{
    if (image == NULL || width <= 0 || height <= 0 || num_channel <= 0)
        return NULL;

    if ((size_t)width > SIZE_MAX / (size_t)height)
        return NULL;
    size_t pixel_count = (size_t)width * (size_t)height;
    if (pixel_count > (SIZE_MAX - 1) / 24)
        return NULL;
    if ((size_t)height > SIZE_MAX / 16)
        return NULL;
    size_t row_capacity = (size_t)height * 16;
    if (row_capacity > SIZE_MAX - pixel_count * 24 - 1)
        return NULL;
    size_t capacity = pixel_count * 24 + row_capacity + 1;
    char *output = malloc(capacity);
    if (output == NULL)
        return NULL;

    size_t index = 0;
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            size_t pixel = (size_t)(y * width + x) * num_channel;
            int red = image[pixel];
            int green = num_channel >= 2 ? image[pixel + 1] : red;
            int blue = num_channel >= 3 ? image[pixel + 2] : red;
            char ch = pixel_to_ascii(red, green, blue);
            int written = snprintf(output + index, capacity - index,
                                   "\x1b[38;2;%d;%d;%dm%c",
                                   red, green, blue, ch);
            if (written < 0 || (size_t)written >= capacity - index)
            {
                free(output);
                return NULL;
            }
            index += (size_t)written;
        }
        int written = snprintf(output + index, capacity - index, "\x1b[0m\n");
        if (written < 0 || (size_t)written >= capacity - index)
        {
            free(output);
            return NULL;
        }
        index += (size_t)written;
    }
    output[index] = '\0';
    return output;
}

char *image_2_ascii_styled(const unsigned char *image, int width, int height,
                           int num_channel, bool use_truecolor,
                           bool use_foreground, int foreground_red,
                           int foreground_green, int foreground_blue,
                           bool use_background, int background_red,
                           int background_green, int background_blue)
{
    if (image == NULL || width <= 0 || height <= 0 || num_channel <= 0)
        return NULL;

    if ((size_t)width > SIZE_MAX / (size_t)height)
        return NULL;
    size_t pixel_count = (size_t)width * (size_t)height;
    if (pixel_count > (SIZE_MAX - 1) / 48)
        return NULL;
    if ((size_t)height > SIZE_MAX / 16)
        return NULL;
    size_t row_capacity = (size_t)height * 16;
    if (row_capacity > SIZE_MAX - pixel_count * 48 - 1)
        return NULL;
    size_t capacity = pixel_count * 48 + row_capacity + 1;
    char *output = malloc(capacity);
    if (output == NULL)
        return NULL;

    size_t index = 0;
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            size_t pixel = (size_t)(y * width + x) * num_channel;
            int red = image[pixel];
            int green = num_channel >= 2 ? image[pixel + 1] : red;
            int blue = num_channel >= 3 ? image[pixel + 2] : red;
            char ch = pixel_to_ascii(red, green, blue);

            int fg_red = use_foreground ? foreground_red : red;
            int fg_green = use_foreground ? foreground_green : green;
            int fg_blue = use_foreground ? foreground_blue : blue;
            int bg_red = use_background ? background_red : 0;
            int bg_green = use_background ? background_green : 0;
            int bg_blue = use_background ? background_blue : 0;

            if (use_truecolor)
            {
                fg_red = red;
                fg_green = green;
                fg_blue = blue;
            }

            int written;
            if (use_foreground || use_truecolor)
            {
                if (use_background)
                {
                    written = snprintf(output + index, capacity - index,
                                       "\x1b[38;2;%d;%d;%dm\x1b[48;2;%d;%d;%dm%c",
                                       fg_red, fg_green, fg_blue,
                                       bg_red, bg_green, bg_blue, ch);
                }
                else
                {
                    written = snprintf(output + index, capacity - index,
                                       "\x1b[38;2;%d;%d;%dm%c",
                                       fg_red, fg_green, fg_blue, ch);
                }
            }
            else if (use_background)
            {
                written = snprintf(output + index, capacity - index,
                                   "\x1b[48;2;%d;%d;%dm%c",
                                   bg_red, bg_green, bg_blue, ch);
            }
            else
            {
                written = snprintf(output + index, capacity - index, "%c", ch);
            }

            if (written < 0 || (size_t)written >= capacity - index)
            {
                free(output);
                return NULL;
            }
            index += (size_t)written;
        }
        int written = snprintf(output + index, capacity - index, "\x1b[0m\n");
        if (written < 0 || (size_t)written >= capacity - index)
        {
            free(output);
            return NULL;
        }
        index += (size_t)written;
    }
    output[index] = '\0';
    return output;
}

float get_llen_scale(size_t width, size_t llen)
{
    if (llen == 0)
    {
        return 0;
    }
    float scale = (float)(width)/(float)(llen);
    return scale;
}

int saliency_dedector(unsigned char *saliency_image , const unsigned char *gray_image,const int width,const int height, int threshold)
{
    if (!saliency_image || !gray_image || width <= 0 || height <= 0)
    {
        return -1;
    }

    size_t total_pixels = height * width;

    int hist[256] = {0};
    int sal_table[256] = {0};

    for (size_t i = 0; i < total_pixels; i++)
    {
        hist[gray_image[i]]++;
    }
    
    int max_score = 0;
    for (int i = 0; i < 256; i++)
    {
        long long score = 0;
        for (int j = 0; j < 256; j++)
        {
            score += hist[j] * abs(i - j);
        }
        sal_table[i] = (int)(score / total_pixels);
        if (sal_table[i] > max_score)
        {
            max_score = sal_table[i];
        }
    }

    for (size_t i = 0; i <total_pixels; i++)
    {
        unsigned char gray_val = gray_image[i];

        if (max_score > 0)
        {
            int val = (sal_table[gray_val] * 255) / max_score;

            if (val < threshold) 
            {
                saliency_image[i] = 0;
            } 
            else 
            {
                saliency_image[i] = (unsigned char)val;
            }
        }
        else
        {
            saliency_image[i] = 0;
        }
    }

    return 0; 
}

unsigned char *image_2_gray(const unsigned char *image,const int width,const int height,const int num_channel)
{
    if (!image || width <= 0 || height <= 0 || num_channel <= 0)
    {
        return NULL;
    }

    size_t total_pixels = height * width;

    unsigned char *gray_image = (unsigned char *)malloc(total_pixels);
    if (!gray_image)
    {
        return NULL;
    }

    for (size_t i = 0; i < total_pixels; i++)
    {
        size_t index = i * num_channel;
        int red   = image[index + 0];
        int green = (num_channel >= 2) ? image[index + 1] : red;
        int blue  = (num_channel >= 3) ? image[index + 2] : red;

        gray_image[i] = get_pixel_brightness(red , green, blue);
    }

    return gray_image;
}