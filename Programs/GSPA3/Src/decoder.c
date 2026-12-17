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
#define POS_11 11
#define POS_5 5

/**
 * @brief decodiere die RLE8 pixel daten und gebe auf dem Display aus
 * @param info_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *info_file);

typedef struct
{
    uint32_t rgb_red;
    uint32_t rgb_green;
    uint32_t rgb_blue;
} RGBTRIPLE32;

/**
 * @brief Die farben RGB wird hier für ein Pixel bis zur Scale verkleinerungsfaktor gesammelt.
 */
static RGBTRIPLE32 rgb_summe[LCD_WIDTH]; 



/**
 * @brief wenn in absolut Fall die Zeile zu ende ist.
 * @param hoehe_display_zeiger , die Adresse des Zeigers, die gerade auf dem Dispaly in Y-Achse zeigt.
 * @param breite_display_zeiger , die Adresse des Zeigers, die gerade auf dem Display in X-Achse zeigt.
 * @retval EOK , ob alles richitg war , sonst die fehlermeldung
 */

static int springe_zu(uint16_t *y_pos, uint16_t *x_pos);

static int zeile_ausgeben(void);

static void verkleinere_x(RGBQUAD colour);

static uint16_t ausgabe_zeile[LCD_WIDTH];

static uint16_t x_count = 0;
static uint16_t y_count = 0;

static uint16_t bild_x = 0;
static uint16_t bild_y = 0;

static uint16_t scale;

/**
 * @brief decodiere die BMP-Datei , indem die Farbepalette gelesen wird und auch in 16 bit wert die Farben umgewandelt werden.
 * @param bmh, ist die Adresse der Headers.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
int decoder_decode_image(const BM_Headers *bmh)
{
    CHECK_OR_RETURN(bmh->info_hdr.biCompression == BI_RLE8, FORMAT_ERR); // das Bild nicht komprimiert ist, dann ist es ein Unsupported Format
    CHECK_OR_RETURN(bmh->info_hdr.biBitCount == 8, FORMAT_ERR);          // Wieder Formal checking.
    
    RETURN_ON_ERROR(colour_read_palette(&bmh->info_hdr));    // erst mal wird die Farb-Palette gelesen.
                                                                         // Wenn nicht geklappt hat , wird dann die Fehlermeldung ausgegeben und auf S5 gewartet. 

    uint32_t anzahl_farben = bmh->info_hdr.biClrUsed == 0 ?  MAX_ANZAHL_FARBEN : bmh->info_hdr.biClrUsed;  // die Anzahl farben bei 0 Fall auch berücksichtgt werden.                                                        
    
    // NOLINTBEGIN(bugprone-implicit-widening-of-multiplication-result)
    uint32_t gelesene_bytes = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + (anzahl_farben * 4); // bis jetzt gelesene Anzahl an  Bytes 
                                                                                                    // (header_file = 14 bytes , info_file = 40 bytes , Platte = anzahl_farben * 4)
    // NOLINTEND(bugprone-implicit-widening-of-multiplication-result)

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
 * @param info_file, ist die Adresse der Headers_file.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static int decode_rle8_und_display_pixel(const BITMAPINFOHEADER *info_file)
{
    //rbg_summe alten werten löschen, damit nicht die Vorherigen Werte zusammen aufsummiert werden.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memset(rgb_summe, 0, sizeof(rgb_summe)); 

    uint16_t bild_h = info_file->biHeight;  
    uint16_t bild_w = info_file->biWidth;

    //ratios sagen uns, wie größ das Bild ist als unser LCD
    double h_ratio = (double)bild_h/LCD_HEIGHT;
    double w_ratio = (double)bild_w/LCD_WIDTH;

    //scale unser faktor, um den wir das Bild verkleineren.
    //fmax nimmt den größten von den Beiden wert,das brauchen wir damit nach Verkleinerung das Bild in beide Dimensionen passt.
    //ceil rundet auf.
    scale = ceil(fmax(h_ratio, w_ratio)); 

    uint16_t y_pos = 0;       // Die Y Pos auf dem Display.
    uint16_t x_pos = 0;       // Die X Pos auf dem Display.

    bild_x = 0;        // X-Pos des verkleinertes Bildes.
    bild_y = 0;        // Y-POs des verkleinertes Bildes.

    x_count = 0;       // X-Achse Counter für Pixel zur Scale.
    y_count = 0;       // Y-Achse Counter für Pixel zur Scale.

    while(!eof())      // solange wir die Datei Ende nicht erreicht haben lesen wir weiter.
    {
        int anzahl_pixel = nxt_chr();   
        int farbe_index = nxt_chr();

        if(anzahl_pixel == 0)   // sonderfälle
        {
            switch(farbe_index)
            {
                case 0 : // wenn die Zeile zu ende ist, wir geben schon bis jetzt gelesen Teil auf dem Display aus.
                    RETURN_ON_ERROR(zeile_ausgeben());
                    break; 

                case 1 : // Bilddatei Ende. 
                    RETURN_ON_ERROR(zeile_ausgeben());
                    return EOK; 

                case 2 : // wir addieren die X Menge an Sprünge dazu an und die Y Menge an Sprünge auch.
                    RETURN_ON_ERROR(springe_zu(&y_pos,&x_pos));
                    break; 

                default :  // Absolut Fall >= 3 , Dann Farbe_index N anzahl an einzelnen Farben.
                {
                    for(int i = 0; i < farbe_index; ++i)
                    {
                        RGBQUAD colour = get_palette888(nxt_chr()); //nächste Farbe aus der Palette888 geholt.
                        verkleinere_x(colour); //und das verkleinert.
                    }
                    if(farbe_index % 2 != 0) // wenn die Anzahl an Farben ungerade sind , müssen wir am Ende ein Padding byte lesen.
                    {
                        CHECK_OR_RETURN(nxt_chr() != EOF,FORMAT_ERR );  // padding byte gelesen und geprüft, ob wir am Ende sind oder nicht.
                    }
                    break;
                }
            }
        }
        else        // bei Normalen Fall wird die selbe Farbe N-mal (anzahl_pixel) verkleinert.
        {   
            RGBQUAD colour = get_palette888(farbe_index); 
            for(int i = 0; i < anzahl_pixel; ++i)
            {
                verkleinere_x(colour);
            }
        }
    }

    return EOK;
}



/**
 * @brief zu der Position springen und dort weiter die Pixel zeigen.
 * @param y_pos , die Y achse des Display
 * @param x_pos , die X achse des Display
 * @retval EOK , wenn alles in Ordnung war , sondern Format_ERR
 */
static int springe_zu(uint16_t *y_pos, uint16_t *x_pos) //NOLINT
{
    int x_achse = nxt_chr();
    int y_achse = nxt_chr();
    CHECK_OR_RETURN((x_achse != EOF) && (y_achse != EOF), FORMAT_ERR);

    *x_pos += (uint16_t)x_achse;
    *y_pos += (uint16_t)y_achse;
    return EOK;
}

/**
 * @brief Gib die verkleinerte Pixelzeile auf dem Display
 */
static int zeile_ausgeben(void) 
{
    y_count++;     //++eine bildzeile fertig.
    if(y_count == scale)                        // wenn die Y-menge an Zeile genau bis zur scale fertig sind, verkleineren wir Y-zeilen und geben aus.
    {
        for(int i = 0; i < bild_x; ++i)         
        {
            RGBTRIPLE32 *cur = &rgb_summe[i];

            cur->rgb_red /= scale * scale; // alle Summen der Pixel bis zur scale / anzahl der summierte Pixel
            cur->rgb_blue /= scale * scale;
            cur->rgb_green /= scale * scale;

            ausgabe_zeile[i] = ((cur->rgb_red >> 3) << POS_11)|        // rot schneiden 3 bit und schieben 11 stelle nach links
                               ((cur->rgb_green >> 2) << POS_5)|       // grün schneiden 2 bit und schieben 5 stelle nach links
                               ((cur->rgb_blue >> 3));             // blau schneiden 3 bit und schieben .
        
            cur->rgb_red = 0;
            cur->rgb_blue = 0;
            cur->rgb_green = 0;
        }

        if(bild_y < LCD_HEIGHT) // es muss immer im gültigen Bereich gezeichnet werden.
        {
            uint16_t hight = LCD_HEIGHT - bild_y - 1;                   // das BMP bilder sind Bottom UP. -1 wegen die Letzte Index nicht erreichbar.
            renderer_draw_line(ausgabe_zeile, hight, bild_x);
            //die Counter wird auf 0 gesetzt,damit wir für die nächste Verkleinerung , die nochmals verwerden können.
            y_count = 0;                     
            x_count = 0;
            bild_y++; 
        }
       
    }

    bild_x = 0; 
    return EOK;
}

/**
 * @brief X-achse Pixel werden bis zum Verkleinerungsfaktor zu einem Pixel gewandelt. 
 * @param colour, die Pixel Farbe des Bildes.
 */
static void verkleinere_x(RGBQUAD colour)
{
    RGBTRIPLE32 *sum = &rgb_summe[bild_x];
    //Wir addieren alle Farben bis wir die Scale erreicht haben, unsere Verkleinierungsfaktor und danach wird das Bild_Pixel_x erhöht für andere Bildpixel.
    sum->rgb_red += colour.rgbRed;        
    sum->rgb_blue += colour.rgbBlue;
    sum->rgb_green += colour.rgbGreen;

    x_count++;              //x_count wird immer erhöht, damit wir wissen, wann wir zur Scale erreicht haben.                      
    if(x_count == scale)    // wenn wir auf der Scale sind wird aus mehreren pixel 1 verkleinertes Bild Pixel fertig und kann für das nächste Bildpixel weitermachen.
    {
        x_count = 0;
        bild_x++;           //für nächste Bildpixel.
    }
}
