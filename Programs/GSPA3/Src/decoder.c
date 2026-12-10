#include "decoder.h"
#include "LCD_general.h"
#include "colour_converter.h"
#include "errorhandler.h"
#include "input.h"
#include "image_renderer.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_ANZAHL_FARBEN 256
#define MAX_BREITE 6000
#define MAX_HOEHE 320
#define MAX_PIX_HOEHE 1600
#define MAX_PIX_BREITE 2400

/**
 * @brief decodiere die RLE8 pixel daten und gebe auf dem Display aus
 * @param header_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *header_file);

typedef struct
{
    uint32_t rgbRed;
    uint32_t rgbGreen;
    uint32_t rgbBlue;
} RGBTRIPLE32;

static RGBTRIPLE32 bild_avg[LCD_WIDTH]; 



/**
 * @brief wenn in absolut Fall die Zeile zu ende ist.
 * @param hoehe_display_zeiger , die Adresse des Zeigers, die gerade auf dem Dispaly in Y-Achse zeigt.
 * @param breite_display_zeiger , die Adresse des Zeigers, die gerade auf dem Display in X-Achse zeigt.
 * @retval EOK , ob alles richitg war , sonst die fehlermeldung
 */
static int zeile_ende(void);

static int springe_zu(uint16_t *laufer_y, uint16_t *laufer_x , uint16_t *bild_hoehe);

static void zeile_ausgeben(void);

static void verkleinere_x(RGBQUAD colour);

static uint16_t bild_zeile[LCD_WIDTH];


static uint16_t laufer_sx = 0;
static uint16_t laufer_bx = 0;

static uint16_t laufer_sy = 0;
static uint16_t laufer_by = 0;

static uint16_t scale;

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
    //CHECK_OR_RETURN((header_file->biHeight <= MAX_PIX_HOEHE && header_file->biWidth <= MAX_PIX_BREITE),IMG_SIZE_ERR); // wenn die Bilder größer als die Max pixel höhe/breite ist dann IMG_SIZ_ERR

    uint16_t bild_height = header_file->biHeight;
    uint16_t bild_width = header_file->biWidth;


    double height_ratio = (double)bild_height/LCD_HEIGHT;
    double width_ratio = (double)bild_width/LCD_WIDTH;

    scale = ceil(fmax(height_ratio, width_ratio));

    memset(bild_avg, 0, sizeof(bild_avg));

    uint16_t bild_hoehe = LCD_HEIGHT;
    uint16_t laufer_y = 0;       // laufer für Y Achse auf dem Display
    uint16_t laufer_x = 0;       // laufer für X Achse auf dem Display

    laufer_bx = 0;
    laufer_by = 0;
    laufer_sx = 0;
    laufer_sy = 0;

    while(!eof())               // solange wir die Datei Ende nicht erreicht haben lesen wir weiter.
    {
        int anzahl_pixel = nxt_chr();   
        int farbe_index = nxt_chr();

        if(anzahl_pixel == 0)   // sonderfälle
        {
            switch(farbe_index)
            {
                case 0 :
                    RETURN_ON_ERROR(zeile_ende());
                    break; // wenn die Zeile zu ende ist wir erhöhen unser Y-Display-Zeiger und setzen unser X-Display-Zeiger auf 0.

                case 1 :
                    RETURN_ON_ERROR(zeile_ende());
                    return EOK; // Bilddatei Ende.

                case 2 :
                    RETURN_ON_ERROR(springe_zu(&laufer_y,&laufer_x,&bild_hoehe));
                    break; // wir addieren die X Menge an Sprünge dazu an und die Y Menge an Sprünge auch.

                default :  // Absolut Fall.
                {
                    for(int counter = 0; counter < farbe_index; ++counter)
                    {
                        RGBQUAD colour = get_palette888(nxt_chr());
                        verkleinere_x(colour);
                    }
                    if(farbe_index % 2 != 0)
                    {
                        CHECK_OR_RETURN(nxt_chr() != EOF,FORMAT_ERR );  // padding byte gelesen und geprüft, ob wir am Ende sind oder nicht.
                    }
                    break;
                }
            }
        }
        else        // bei Normalen Fall werden einfach die Anzahl pixel und mit der Farbe index einfach die Farbe ausgegeben.
        {   
            RGBQUAD colour = get_palette888(farbe_index); 
            for(int counter = 0; counter < anzahl_pixel; ++counter)
            {
                verkleinere_x(colour);
            }
        }
    }

    return EOK;
}


static int zeile_ende(void) //NOLINT
{
    zeile_ausgeben();
    return EOK;
}

 
static int springe_zu(uint16_t *laufer_y, uint16_t *laufer_x, uint16_t *bild_hoehe) //NOLINT
{
    int x_achse = nxt_chr();
    int y_achse = nxt_chr();
    CHECK_OR_RETURN((x_achse != EOF) && (y_achse != EOF), FORMAT_ERR);

    if(y_achse > 0)                                  // neue Zeile -> alte erst ausgeben
    {
        //zeile_ausgeben(*laufer_y, *laufer_x, *bild_hoehe);
    }
    *laufer_x += (uint16_t)x_achse;
    *laufer_y += (uint16_t)y_achse;
    return EOK;
}

static void zeile_ausgeben(void) //NOLINT
{
    laufer_sy++;
    if(laufer_sy == scale)
    {
        laufer_sy = 0;
        laufer_sx = 0;
        for(int i = 0; i < laufer_bx; ++i)
        {
            RGBTRIPLE32 *cur = &bild_avg[i];
            cur->rgbRed /= scale * scale;
            cur->rgbBlue /= scale * scale;
            cur->rgbGreen /= scale * scale;

            bild_zeile[i] = ((cur->rgbRed >> 3) << 11)|        // rot schneiden 3 bit und schieben 11 stelle nach links
                            ((cur->rgbGreen >> 2) << 5)|       // grün schneiden 2 bit und schieben 5 stelle nach links
                            ((cur->rgbBlue >> 3));             // blau schneiden 3 bit und schieben .
        
            cur->rgbRed = 0;
            cur->rgbBlue = 0;
            cur->rgbGreen = 0;
        }

        uint16_t hoehe_zeiger = LCD_HEIGHT - laufer_by - 1;
        renderer_draw_line(bild_zeile, hoehe_zeiger, laufer_bx);

        laufer_by++;
    }

    laufer_bx = 0;
}

static void verkleinere_x(RGBQUAD colour)
{
    RGBTRIPLE32 *cur = &bild_avg[laufer_bx];

    cur->rgbRed += colour.rgbRed;
    cur->rgbBlue += colour.rgbBlue;
    cur->rgbGreen += colour.rgbGreen;

    laufer_sx++;
    if(laufer_sx == scale)
    {
        laufer_sx = 0;
        laufer_bx++;
    }
}
