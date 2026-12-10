#include "image_renderer.h"
#include "LCD_GUI.h"
#include "LCD_general.h"



/**
 * @brief Die Cordinate für Dispaly.
 */
static Coordinate point;


/**
 * @brief zeichne ein Pixel auf dem Display an der gewünschte Stelle.
 * @param breite, die X-Cordinate 
 * @param hoehe, die Y-Cordinate
 */
void renderer_draw_pixel(uint32_t breite , uint32_t hoehe , uint16_t farbe) //NOLINT
{
    point.x = breite;
    point.y = hoehe;
    GUI_drawPoint(point, farbe , DOT_PIXEL_1X1, DOT_FILL_AROUND);
}


/**
 * @brief zeichne eine komplette Zeile von Pixel auf dem Display auf einmal
 * @param 
 */
void renderer_draw_line(uint16_t farbezeile[], uint32_t hoehe, uint16_t anzahl_pixel) //NOLINT
{
    point.x = 0;
    point.y = hoehe;
    
    if(anzahl_pixel > LCD_WIDTH)
    {
        anzahl_pixel = LCD_WIDTH;
    }

    GUI_WriteLine(point, anzahl_pixel , farbezeile);
}


