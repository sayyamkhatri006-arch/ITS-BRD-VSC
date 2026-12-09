#ifndef DECODER_H
#define DECODER_H

#include "BMP_types.h"
#include "fileHeader.h"


/**
 * @brief decodiere die BMP-Datei , indem die Farbepalette gelesen wird und auch in 16 bit wert die Farben umgewandelt werden.
 * @param bmh, ist die Adresse der Headers.
 * @retval EOK , wenn alles in Ordnung ist , sonst fehlermeldung.
 */
extern int decoder_decode_image(const BM_Headers *bmh);



#endif