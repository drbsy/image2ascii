#include "file_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <ctype.h>

bool is_file_exists(char *fname)
{
    struct stat buffer;
    return (stat(fname, &buffer) == 0);
}

bool is_valid_format(char *f_format, const char *formats[], size_t formats_len)
{
    if (f_format == NULL)
    {
        return false;
    }

    for (int j = 0; f_format[j] != '\0'; j++)
        f_format[j] = tolower((unsigned char)f_format[j]);

    for (size_t i = 0; i < formats_len; i++)
    {
        if (strcasecmp(formats[i], f_format) == 0)
        {
            return true;
        }
    }
    return false;
}

bool is_valid_image_format(char *f_format)
{
    const char *formats[] = {"jpg", "jpeg", "png", "bmp", "tga", "psd", "hdr", "pic", "ppm", "pgm", "webp"};
    size_t len = sizeof(formats) / sizeof(formats[0]);
    return is_valid_format(f_format, formats, len);
}

bool is_valid_font_format(char *f_format)
{
    const char *formats[] = {"ttf", "ttc", "otf"};
    size_t len = sizeof(formats) / sizeof(formats[0]);
    return is_valid_format(f_format, formats, len);
}

char *get_file_format(char *fname)
{
    size_t fname_len = strlen(fname);
    char *buffer = malloc(BUFFER_SIZE);
    if (buffer == NULL)
    {
        return NULL;
    }
    size_t current_size = BUFFER_SIZE;
    size_t current_len = 0;
    for (size_t i = fname_len; i > 0; i--)
    {
        if (i - 1 == 0 && fname[i - 1] != '.')
        {
            free(buffer);
            return NULL;
        }
        if (fname[i - 1] == '.')
        {
            break;
        }
        if (current_size - current_len <= 1)
        {
            current_size += BUFFER_SIZE;
            char *tmp = realloc(buffer, current_size);
            if (tmp == NULL)
            {
                free(buffer);
                return NULL;
            }
            buffer = tmp;
        }
        buffer[current_len++] = fname[i - 1];
    }
    buffer[current_len] = '\0';

    rev_string(buffer);
    return buffer;
}

void rev_string(char *string)
{
    if (string == NULL)
        return;

    size_t len = strlen(string);
    if (len == 0)
        return;

    size_t left = 0;
    size_t right = len - 1;
    char tmp;

    while (left < right)
    {
        tmp = string[left];
        string[left] = string[right];
        string[right] = tmp;
        left++;
        right--;
    }
}
