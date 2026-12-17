#include "colour_converter.h"
#include "LCD_general.h"
#include "errorhandler.h"
#include "input.h"

#define MAX_ANZAHL_FARBEN 256U
#define POS_11 11U
#define POS_5 5U

/**
 * @brief die gelesene Palette 4 Byte groß ( 3 bytes für RGB und 1 Reseviert)
 */
static RGBQUAD palette888[MAX_ANZAHL_FARBEN];

/**
 * @brief die aus 3 Bytes zu 2 Bytes Convertierte Platte ( 2 bytes für RGB ( R = 5 , G = 5 , B = 5))
 */
static COLOR palette565[MAX_ANZAHL_FARBEN];

/**
 * @brief convertiert einfach die 3 RGB Bytes zu einem 2 Byte palette.
 * @param None
 */
static void rgb_to_565_converter(void);


static int gegebene_elemente;


/**
 * @brief Lese die Farben aus dem BMP Datei und speichere die in einem 4 Byte große Platte.
 * @param info_header , die Headerdatei wo die Anzahl der Farben stehen.
 * @retval EOK wenn alles in Ordnung war , wenn weniger Elemete 
 */
int colour_read_palette(const BITMAPINFOHEADER *info_header)
{
    //Anzahl der Farben, die wir lesen und in unsere Palette888 speichern.
    gegebene_elemente = info_header->biClrUsed == 0 ? MAX_ANZAHL_FARBEN : (int)info_header->biClrUsed;   
    
    // die eigentliche gelesene Elemente.
    int gelesene_elemente = read_file((char *)palette888, sizeof(palette888[0]), (uint32_t)gegebene_elemente); 

    CHECK_OR_RETURN(gegebene_elemente == gelesene_elemente,READ_ERR); //true heißt, dass alle Farben gelesen wurden, sonst(READ_ERROR).

    //danach wird hier einfach die RGB( 888 ) = 3 Byte groß zu einem = 2 byte großer Wert (565) umgewandelt.
    rgb_to_565_converter();   

    return EOK;
}

/**
 * @brief convertiert einfach die 3 RGB Bytes zu einem 2 Byte palette.
 * @param None
 */
static void rgb_to_565_converter(void)
{
    int length = gegebene_elemente;                                     // die Länge der Palette.

    for(int i = 0 ; i < length; ++i)
    {
        palette565[i] = ((palette888[i].rgbRed >> 3U) << POS_11)|        // rot schneiden 3 bit und schieben 11 stelle nach links
                        ((palette888[i].rgbGreen >> 2U) << POS_5)|       // grün schneiden 2 bit und schieben 5 stelle nach links
                        (palette888[i].rgbBlue >> 3U);                 // blau schneiden 3 bit und schieben .
    }
}

/**
 * @brief gib die Farbe der index aus der Palette 565.
 * @param index , die index, wo dir farbe sich befindet.
 * @param farbe , die adresse , wo die Farbe gespeichert werden soll
 * @param EOK , wenn alles geklappt hat sonst fehlermeldung.
 */
int colour_get(uint16_t index, COLOR *farbe)
{   
    CHECK_OR_RETURN(index >= 0 && index <= 255,INDEX_ERR);
    *farbe = palette565[index];
    return EOK;
}


/**
 * @brief Gibt die Platte888 zurück
 * @param index, die Index für die Farbe in palette888
 * @retval RGBQUAD , die Farbe aus der Palette888
 */
RGBQUAD get_palette888(int index)
{
    return palette888[index];
}