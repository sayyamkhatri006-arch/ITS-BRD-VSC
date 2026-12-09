#include "decoder.h"
#include "colour_converter.h"
#include "errorhandler.h"
#include "input.h"

#define MAX_ANZAHL_FARBEN
#define MAX_BREITE 480
#define MAX_HOEHE 320

/**
 * @brief decodiere die RLE8 pixel daten und gebe auf dem Display aus
 * @param header_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *header_file);


/**
 * @brief decodiere die BMP-Datei , indem die Farbepalette gelesen wird und auch in 16 bit wert die Farben umgewandelt werden.
 * @param bmh, ist die Adresse der Headers.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
int decoder_decode_image(const BM_Headers *bmh)
{
    RETURN_ON_ERROR(colour_read_palette(&bmh->info_hdr));  // erst mal wird die Farb-Palette gelesen.
                                                                     // Wenn nicht geklappt hat , wird dann die Fehlermeldung ausgegeben und auf S5 gewartet. 

    uint32_t anzahl_farben = bmh->info_hdr.biClrUsed == 0 ?  MAX_ANZAHL_FARBEN : bmh->info_hdr.biClrUsed;  // die Anzahl farben bei 0 Fall auch berücksichtgt werden.                                                        
    
    uint32_t gelesene_bytes = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + (anzahl_farben * 4); // bis jetzt gelesene Anzahl an  Bytes 
                                                                                                    // (header_file = 14 bytes , info_file = 40 bytes , Platte = anzahl_farben * 4)
 
    int difference = (int)(bmh->file_hdr.bfOffBits - gelesene_bytes); // wenn der Difference 0 ist , stehen wir auf der richtige position, sonst müssen wir weiter gehen.

    CHECK_OR_RETURN((bmh->file_hdr.bfOffBits >= gelesene_bytes),INDEX_ERR); // wenn wir mehr bytes gelesen haben und nicht vor dem Pixel Daten stehen , es ist ein Index error.
   
    int counter = 0; // ein Counter , der hilft, bis zur Stelle gehen , wo die Pixel Daten anfangen.


    while(counter < difference) //ansonsten gehen wir einfach zu der Stelle von dem die eingeltliche Pixel anfangen ,damit wir die lesen können.
    {
        if(!eof())  // wenn die Datei nicht zu ende ist , lesen wir weiter
        {
            nxt_chr();
            ++counter;
        }
        else        // wenn die Datei zu ende ist , ist es ein FORMAT_ERR.
        {
            return FORMAT_ERR;
        }
    }
    // ab hier stehen wir vor dem Pixel Daten
    decode_rle8_und_display_pixel(&bmh->info_hdr); 


    return EOK;
}


/**
 * @brief decodiere die RLE8 pixel daten und gebe auf dem Display aus
 * @param header_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *header_file)
{
    uint16_t bild_hoehe = (header_file->biHeight >= MAX_HOEHE) ? MAX_HOEHE - 1 : header_file->biHeight; // wenn die Bild höhe größer als Dispaly höhe ist, nehmen wir als Bild max höhe ist die Dispaly Max höhe.
    uint16_t bild_breite = (header_file->biWidth >= MAX_BREITE) ? MAX_BREITE - 1 : header_file->biWidth; // wenn die Bild breite größer als Display breite ist, nehmen wir als Bild max breite ist die Dispalay Max breite.

    int length = bild_breite * bild_hoehe; // die Anzahl der Pixel, die wir auf dem Display zeigen müssen.

    

    return EOK;
}
