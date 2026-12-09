#include "image_renderer.h"
#include "LCD_GUI.h"
#include "LCD_general.h"




static Coordinate point;



void renderer_init(void) //NOLINT
{
    GUI_clear(BLACK);

}

void renderer_draw_pixel(uint32_t breite , uint32_t hoehe , uint16_t farbe) //NOLINT
{
    point.x = breite;
    point.y = hoehe;
    GUI_drawPoint(point, farbe , DOT_PIXEL_1X1, DOT_FILL_AROUND);
}
