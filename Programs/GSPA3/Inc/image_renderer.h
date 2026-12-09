#ifndef IMAGE_RENDERER
#define IMAGE_RENDERER
#include <stdint.h>




extern void renderer_init(void);

extern void renderer_draw_pixel(uint32_t breite , uint32_t hoehe , uint16_t farbe);






#endif