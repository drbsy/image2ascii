#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <webp/decode.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

static bool is_webp_file(const char *filename)
{
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        return false;
    }

    unsigned char header[12];
    size_t nread = fread(header, 1, sizeof(header), fp);
    fclose(fp);

    return nread == sizeof(header) &&
           memcmp(header, "RIFF", 4) == 0 &&
           memcmp(header + 8, "WEBP", 4) == 0;
}

static unsigned char *load_webp_image(const char *filename, int *width, int *height, int *num_channel)
{
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        return NULL;
    }

    if (fseek(fp, 0, SEEK_END) != 0)
    {
        fclose(fp);
        return NULL;
    }

    long file_size = ftell(fp);
    if (file_size <= 0)
    {
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_SET) != 0)
    {
        fclose(fp);
        return NULL;
    }

    uint8_t *file_data = (uint8_t *)malloc((size_t)file_size);
    if (file_data == NULL)
    {
        fclose(fp);
        return NULL;
    }

    size_t nread = fread(file_data, 1, (size_t)file_size, fp);
    fclose(fp);
    if (nread != (size_t)file_size)
    {
        free(file_data);
        return NULL;
    }

    WebPBitstreamFeatures features;
    if (WebPGetFeatures(file_data, (size_t)file_size, &features) != VP8_STATUS_OK)
    {
        free(file_data);
        return NULL;
    }

    if (features.has_animation)
    {
        fprintf(stderr, "Error : Animated WebP is not supported.\n");
        free(file_data);
        return NULL;
    }

    if (features.width <= 0 || features.height <= 0)
    {
        free(file_data);
        return NULL;
    }

    int channels = features.has_alpha ? 4 : 3;
    size_t stride = (size_t)features.width * (size_t)channels;
    if (stride > (size_t)INT_MAX || (size_t)features.height > SIZE_MAX / stride)
    {
        free(file_data);
        return NULL;
    }

    size_t output_size = stride * (size_t)features.height;
    unsigned char *pixels = (unsigned char *)malloc(output_size);
    if (pixels == NULL)
    {
        free(file_data);
        return NULL;
    }

    uint8_t *decoded = (channels == 4)
        ? WebPDecodeRGBAInto(file_data, (size_t)file_size, pixels, output_size, (int)stride)
        : WebPDecodeRGBInto(file_data, (size_t)file_size, pixels, output_size, (int)stride);

    free(file_data);

    if (decoded == NULL)
    {
        free(pixels);
        return NULL;
    }

    *width = features.width;
    *height = features.height;
    *num_channel = channels;
    return pixels;
}

unsigned char *load_image(const char *filename, int *width, int *height, int *num_channel)
{
    unsigned char *data = NULL;
    if (is_webp_file(filename))
    {
        data = load_webp_image(filename, width, height, num_channel);
    }
    else
    {
        data = stbi_load(filename, width, height, num_channel, 0);
    }
    
    if (data == NULL)
    {
        printf("Error: Failed to load the file.\n");
        return NULL;
    }

    return data;
}

unsigned char *resize_image(
    const unsigned char *input_pixels, const int input_w, const int input_h, const int input_stride_in_bytes,
    const int output_w, const int output_h, const int output_stride_in_bytes,
    int channels, stbir_pixel_layout pixel_layout
)
{
    if (input_pixels == NULL || input_w <= 0 || input_h <= 0 ||
        output_w <= 0 || output_h <= 0 || channels <= 0)
    {
        return NULL;
    }

    size_t pixel_count = (size_t)output_w * (size_t)output_h;
    if ((size_t)output_w > SIZE_MAX / (size_t)output_h ||
        pixel_count > SIZE_MAX / (size_t)channels)
        return NULL;

    unsigned char *output_pixels =
        (unsigned char *)malloc(pixel_count * (size_t)channels);
    if (output_pixels == NULL)
    {
        return NULL;
    }
    stbir_resize_uint8_srgb(input_pixels,  input_w,  input_h,  input_stride_in_bytes,
                            output_pixels, output_w, output_h, output_stride_in_bytes,
                            pixel_layout);

    return output_pixels;
}   

void image_free(void *image)
{
    stbi_image_free(image);
}
