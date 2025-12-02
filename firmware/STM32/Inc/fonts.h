#ifndef __FONTS_H__
#define __FONTS_H__

#include <stdint.h>   // <-- REQUIRED for uint8_t

typedef struct {
    uint8_t FontWidth;
    uint8_t FontHeight;
} FontDef;

extern const FontDef Font_7x10;

#endif