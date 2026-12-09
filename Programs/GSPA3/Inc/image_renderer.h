#ifndef IMAGE_RENDERER
#define IMAGE_RENDERER
#include <stdint.h>





/**
 * @brief zeichne ein Pixel auf dem Display an der gewünschte Stelle.
 * @param breite, die X-Cordinate 
 * @param hoehe, die Y-Cordinate
 */
extern void renderer_draw_pixel(uint32_t breite , uint32_t hoehe , uint16_t farbe);






#endif