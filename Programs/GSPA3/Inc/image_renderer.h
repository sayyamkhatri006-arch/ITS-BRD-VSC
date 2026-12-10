#ifndef IMAGE_RENDERER
#define IMAGE_RENDERER
#include "BMP_types.h"
#include <stdint.h>





/**
 * @brief zeichne ein Pixel auf dem Display an der gewünschte Stelle.
 * @param breite, die X-Cordinate 
 * @param hoehe, die Y-Cordinate
 */
extern void renderer_draw_pixel(uint32_t breite , uint32_t hoehe , uint16_t farbe);



/**
 * @brief zeichne eine komplette Zeile von Pixel auf dem Display auf einmal
 * @param 
 */
extern void renderer_draw_line(uint16_t farbezeile[],uint32_t hoehe, uint16_t anzahl_pixel);


#endif