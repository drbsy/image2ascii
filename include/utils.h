#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdbool.h>

char *image_2_ascii(const unsigned char *image,const int width,const int height,const int num_channel, int use_saliency);
char *image_2_ascii_edge(const unsigned char *image, int width, int height,
                         int num_channel, int threshold);
char *image_2_ascii_colored(const unsigned char *image, int width, int height,
                            int num_channel);
char *image_2_ascii_styled(const unsigned char *image, int width, int height,
                           int num_channel, bool use_truecolor,
                           bool use_foreground, int foreground_red,
                           int foreground_green, int foreground_blue,
                           bool use_background, int background_red,
                           int background_green, int background_blue);
float get_llen_scale(size_t width, size_t llen);

#endif
