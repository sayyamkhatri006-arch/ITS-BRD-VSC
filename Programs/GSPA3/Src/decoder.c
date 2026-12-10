#include "decoder.h"
#include "colour_converter.h"
#include "errorhandler.h"
#include "input.h"
#include "image_renderer.h"
#include <stdio.h>

#define MAX_ANZAHL_FARBEN 256
#define MAX_BREITE 480
#define MAX_HOEHE 320
#define MAX_PIX_HOEHE 1600
#define MAX_PIX_BREITE 2400

/**
 * @brief decodiere die RLE8 pixel daten und gebe auf dem Display aus
 * @param header_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *header_file);

/**
 * @brief wenn in absolut Fall die Zeile zu ende ist.
 * @param hoehe_display_zeiger , die Adresse des Zeigers, die gerade auf dem Dispaly in Y-Achse zeigt.
 * @param breite_display_zeiger , die Adresse des Zeigers, die gerade auf dem Display in X-Achse zeigt.
 * @retval EOK , ob alles richitg war , sonst die fehlermeldung
 */
static int zeile_ende(uint16_t *laufer_y , uint16_t *laufer_x, uint16_t *bild_hoehe);

static int springe_zu(uint16_t *laufer_y, uint16_t *laufer_x);

static uint16_t bild_zeile[MAX_BREITE];

static int anzahl_p;

static uint16_t hoehe_zeiger;


/**
 * @brief decodiere die BMP-Datei , indem die Farbepalette gelesen wird und auch in 16 bit wert die Farben umgewandelt werden.
 * @param bmh, ist die Adresse der Headers.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
int decoder_decode_image(const BM_Headers *bmh)
{
    CHECK_OR_RETURN(bmh->info_hdr.biCompression == BI_RLE8, FORMAT_ERR); // das Bild nicht komprimiert ist, dann ist es ein Unsupported Format
    CHECK_OR_RETURN(bmh->info_hdr.biBitCount == 8, FORMAT_ERR);  // Wieder Formal checking.
    
    RETURN_ON_ERROR(colour_read_palette(&bmh->info_hdr));  // erst mal wird die Farb-Palette gelesen.
                                                                     // Wenn nicht geklappt hat , wird dann die Fehlermeldung ausgegeben und auf S5 gewartet. 

    uint32_t anzahl_farben = bmh->info_hdr.biClrUsed == 0 ?  MAX_ANZAHL_FARBEN : bmh->info_hdr.biClrUsed;  // die Anzahl farben bei 0 Fall auch berücksichtgt werden.                                                        
    
    uint32_t gelesene_bytes = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + (anzahl_farben * 4); // bis jetzt gelesene Anzahl an  Bytes 
                                                                                                    // (header_file = 14 bytes , info_file = 40 bytes , Platte = anzahl_farben * 4)

    CHECK_OR_RETURN((bmh->file_hdr.bfOffBits >= gelesene_bytes),INDEX_ERR); // wenn wir mehr bytes gelesen haben und nicht vor dem Pixel Daten stehen , es ist ein Index error.

    int difference = (int)(bmh->file_hdr.bfOffBits - gelesene_bytes); // wenn der Difference 0 ist , stehen wir auf der richtige position, sonst müssen wir weiter gehen.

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
    RETURN_ON_ERROR(decode_rle8_und_display_pixel(&bmh->info_hdr)); 


    return EOK;
}


/**
 * @brief decodiere die RLE8 pixel daten und gebe auf dem Display aus
 * @param header_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *header_file)
{
    CHECK_OR_RETURN((header_file->biHeight <= MAX_PIX_HOEHE && header_file->biWidth <= MAX_BREITE),IMG_SIZE_ERR); // wenn die Bilder größer als die Max pixel höhe/breite ist dann IMG_SIZ_ERR
    

    uint16_t bild_hoehe = (header_file->biHeight >= MAX_HOEHE) ? MAX_HOEHE  : header_file->biHeight; // wenn die Bild höhe größer als Dispaly höhe ist, nehmen wir als Bild max höhe ist die Dispaly Max höhe.
    uint16_t bild_breite = (header_file->biWidth >= MAX_BREITE) ? MAX_BREITE : header_file->biWidth; // wenn die Bild breite größer als Display breite ist, nehmen wir als Bild max breite ist die Dispalay Max breite.

    uint16_t laufer_y = 0;       // laufer für Y Achse auf dem Display
    uint16_t laufer_x = 0;       // laufer für X Achse auf dem Display
 
    while(!eof())               // solange wir die Datei Ende nicht erreicht haben lesen wir weiter.
    {
        int anzahl_pixel = nxt_chr();   
        int farbe_index = nxt_chr();

        hoehe_zeiger = bild_hoehe - laufer_y - 1;     // da der BMP datei umgekehrt gespeichert ist, beginnen wir ganz unten links an.
    
        if(anzahl_pixel == 0)   // sonderfälle
        {
            switch(farbe_index)
            {
                case 0 : RETURN_ON_ERROR(zeile_ende(&laufer_y,&laufer_x,&bild_hoehe));
                        break; // wenn die Zeile zu ende ist wir erhöhen unser Y-Display-Zeiger und setzen unser X-Display-Zeiger auf 0.

                case 1 : renderer_draw_line(bild_zeile,hoehe_zeiger,laufer_x); return EOK; // Bilddatei Ende.

                case 2 : RETURN_ON_ERROR(springe_zu(&laufer_y,&laufer_x));
                        break; // wir addieren die X Menge an Sprünge dazu an und die Y Menge an Sprünge auch.

                default :  // Absolut Fall.
                {
                        int counter = 0;

                        bool gerade = (farbe_index % 2 == 0) ? true : false;

                        while(counter < farbe_index)
                        {
                            uint16_t farbe = 0;
                            RETURN_ON_ERROR(colour_get(nxt_chr(),&farbe));      //die Farbe ermittlen
                            if((laufer_x + 1) > bild_breite)
                            {
                                laufer_x = 0;
                                if((laufer_y + 1 ) > bild_hoehe)
                                {
                                    ++laufer_y;
                                    hoehe_zeiger = bild_hoehe - laufer_y;                       // hoehe_zeiger wird aktuallisiert
                                }   
                            }
                            bild_zeile[laufer_x++] = farbe;
                            ++anzahl_p;
                            //renderer_draw_pixel(laufer_x++, hoehe_zeiger, farbe); // die Pixel ausgeben und die Läufer erhöhnen
                            ++counter;
                        }
                        if(!gerade)
                        {
                            CHECK_OR_RETURN(nxt_chr() != EOF,FORMAT_ERR );  // padding byte gelesen und geprüft, ob wir am Ende sind oder nicht.
                        }
                        break;
                }
            }
        }
        else        // bei Normalen Fall werden einfach die Anzahl pixel und mit der Farbe index einfach die Farbe ausgegeben.
        {
            int counter = 0;
            uint16_t farbe = 0;
            RETURN_ON_ERROR(colour_get(farbe_index,  &farbe));

            while(counter < anzahl_pixel)
            {   
                if((laufer_x + 1) > bild_breite)
                {
                    laufer_x = 0;

                    if((laufer_y + 1)  > bild_hoehe)
                    {
                        ++laufer_y;
                        hoehe_zeiger = bild_hoehe - laufer_y;                             // hoehe_zeiger wird aktuallisiert
                    }
                }
                bild_zeile[laufer_x++] = farbe;
                ++anzahl_p;
                //renderer_draw_pixel(laufer_x++, hoehe_zeiger, farbe);
                ++counter;
            }
        }

    }

    return EOK;
}


static int zeile_ende(uint16_t *laufer_y, uint16_t *laufer_x, uint16_t *bild_hoehe) //NOLINT
{
    if((*laufer_y + 1 ) >  *bild_hoehe)
    {
       return EOK; 
    }

    renderer_draw_line(bild_zeile,hoehe_zeiger,*laufer_x);       // bevor wir die Zeile überspringen wird es einfach auf dem Display ausgegeben.

    *laufer_y += 1 ;            // der Zeiger wird ja einfach erhöht, weder die Höhe des Display noch die Höhe des Bildes.
    *laufer_x = 0 ;            // der Zeiger wird auf 0 gesetzt.
    return EOK;
}

 
static int springe_zu(uint16_t *laufer_y , uint16_t *laufer_x) //NOLINT
{
    int x_achse = nxt_chr(); // die Anzahl X Sprunge.
    int y_achse = nxt_chr(); // die Anzahl Y Sprunge.

    if((*laufer_y + y_achse) > MAX_HOEHE )
    {
        return EOK;
    }
    //was passiert wenn x überlauft kommt, wird x auf 0 gesetzt und danach werden die restlichen bytes addiert.
    if((*laufer_x + x_achse ) > MAX_BREITE )
    {
        *laufer_x = (*laufer_x + x_achse) - MAX_BREITE;
        *laufer_y += y_achse; 
    }
    else
    {
        *laufer_x += x_achse;
    }

    if(*laufer_y + 1 > MAX_HOEHE - 1)
    {
        renderer_draw_line(bild_zeile, hoehe_zeiger, *laufer_x); // wenn wir bei Sprung in der nächste Zeile kommen , sollte wir erst die letzte Zeile ausgeben und danach 
        *laufer_y += 1;                                                                               // Anzahl_pixel = 0 und die y achse erhöhen.
        *laufer_x = 0;
    } 
    
    return EOK;
}