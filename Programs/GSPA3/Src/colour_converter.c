#include "colour_converter.h"
#include "errorhandler.h"
#include "input.h"

#define MAX_ANZAHL_FARBEN 256
#define POS_11 11
#define POS_5 5

/**
 * @brief die gelesene Palette 4 Byte groß ( 3 bytes für RGB und 1 Reseviert)
 */
static RGBQUAD palette888[MAX_ANZAHL_FARBEN];

/**
 * @brief die aus 3 Bytes zu 2 Bytes Convertierte Platte ( 2 bytes für RGB ( R = 5 , G = 5 , B = 5))
 */
static uint16_t palette565[MAX_ANZAHL_FARBEN];

/**
 * @brief convertiert einfach die 3 RGB Bytes zu einem 2 Byte palette.
 * @param None
 */
static void rgb_to_565_converter(void);


/**
 * @brief Lese die Farben aus dem BMP Datei und speichere die in einem 4 Byte große Platte.
 * @param info_header , die Headerdatei wo die Anzahl der Farben stehen.
 * @retval EOK wenn alles in Ordnung war , wenn weniger Elemete 
 */
int colour_read_palette(const BITMAPINFOHEADER *info_header)
{
    int gegebene_elemente = (info_header->biClrUsed) == 0 ? MAX_ANZAHL_FARBEN : (int)info_header->biClrUsed;      // anzahl der Farben aus der Datei genommen für die Überprüfung,
                                                                                                        // wie viel farben wir in unsere Palette speichern müssen.
    
    int gelesene_elemente = read_file((char *)palette888, sizeof(palette888[0]), (uint32_t)gegebene_elemente); // die eigentliche gelesene Elemente.

    CHECK_OR_RETURN(gegebene_elemente == gelesene_elemente,READ_ERR); // wenn es true ist , heißt es , dass alle Farben gelesen wurden, sonst nicht (READ_ERROR).

    rgb_to_565_converter();  //danach wird hier einfach die RGB ( 888 ) = 3 Byte groß zu einem = 2 byte großer Wert (565) umgewandelt. 

    return EOK;
}

/**
 * @brief convertiert einfach die 3 RGB Bytes zu einem 2 Byte palette.
 * @param None
 */
static void rgb_to_565_converter(void)
{
    int length = (sizeof(palette888)/sizeof(palette888[0]));   // die länge der Palette

    for(int i = 0 ; i < length; ++i)
    {
        palette565[i] = ((palette888[i].rgbRed >> 3) << POS_11)|        // rot schneiden 3 bit und schieben 11 stelle nach links
                        ((palette888[i].rgbGreen >> 2) << POS_5)|       // grün schneiden 2 bit und schieben 5 stelle nach links
                        ((palette888[i].rgbBlue >> 3));                 // blau schneiden 3 bit und schieben .
    }
}

/**
 * @brief gib die Farbe der index aus der Palette 565.
 * @param index , die index, wo dir farbe sich befindet.
 * @param farbe , die adresse , wo die Farbe gespeichert werden soll
 * @param EOK , wenn alles geklappt hat sonst fehlermeldung.
 */
int colour_get(uint16_t index, uint16_t *farbe)
{   
    CHECK_OR_RETURN(index >= 0 && index <= 255,INDEX_ERR);
    *farbe = palette565[index];
    return EOK;
}



extern RGBQUAD get_palette888(int index)
{
    return palette888[index];
}