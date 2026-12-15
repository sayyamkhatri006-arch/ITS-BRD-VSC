
#ifndef COLOUR_CONVERTER
#define COLOUR_CONVERTER
#include "BMP_types.h"


/**
 * @brief Lese die Farben aus dem BMP Datei und speichere die in einem 4 Byte große Platte.
 * @param info_header , die Headerdatei wo die Anzahl der Farben stehen.
 * @retval EOK wenn alles in Ordnung war , wenn weniger Elemete 
 */
extern int colour_read_palette(const BITMAPINFOHEADER *info_header);

/**
 * @brief gib die Farbe der index aus der Palette 565.
 * @param index , die index, wo dir farbe sich befindet.
 * @param farbe , die adresse , wo die Farbe gespeichert werden soll
 */
extern int colour_get(uint16_t index, uint16_t *farbe);

/**
 * @brief Gibt die Platte888 zurück
 * @param index, die Index für die Farbe in palette888
 * @retval RGBQUAD , die Farbe aus der Palette888
 */
extern RGBQUAD get_palette888(int index);

#endif