#ifndef CMDOS_BRANDING_H
#define CMDOS_BRANDING_H

#include <c128.h>

#define CMDOS_VERSION "0.7.0"
#define CMDOS_LOGO_PIXEL 0xA2
#define CMDOS_LOGO_WIDTH 40

/* Horizontal PETSCII strokes follow the shapes of the six letters. */
static const char* const cmdos_logo[] = {
    " #####  #   #  ####          ###    #####",
    "#       ## ##  #   #        #   #  #     ",
    "#       # # #  #   #        #   #  #     ",
    "#       #   #  #   #  ###   #   #   ### ",
    "#       #   #  #   #        #   #      # ",
    "#       #   #  #   #        #   #      # ",
    " #####  #   #  ####          ###   ##### "
};

static const unsigned char cmdos_colors[] = {
    COLOR_WHITE, COLOR_GRAY3, COLOR_GRAY2, COLOR_LIGHTBLUE,
    COLOR_BLUE, COLOR_LIGHTRED, COLOR_RED, COLOR_YELLOW
};

#endif
