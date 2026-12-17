#ifndef EYE_IMAGES_H
#define EYE_IMAGES_H

#include <stdint.h>

#define EYE_IMAGE_WIDTH  320U
#define EYE_IMAGE_HEIGHT 192U

typedef struct
{
    const uint16_t *pixels;
    const char *name;
} eye_image_descriptor_t;

/* 桌宠眼睛表情图片，RGB565 逻辑颜色数组，高字节由 LCD 驱动统一处理。 */
extern const uint16_t g_eye_normal_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_half_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_closed_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_happy_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_surprised_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_angry_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_sleepy_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];
extern const uint16_t g_eye_heart_rgb565[EYE_IMAGE_WIDTH * EYE_IMAGE_HEIGHT];

extern const eye_image_descriptor_t g_eye_images[];
extern const uint32_t g_eye_image_count;

#endif /* EYE_IMAGES_H */
