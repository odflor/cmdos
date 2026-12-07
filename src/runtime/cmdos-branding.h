#ifndef CMDOS_BRANDING_H
#define CMDOS_BRANDING_H

#include <c128.h>
#include "cmdos-progress.h"

#define CMDOS_VERSION "0.7.0"
#define CMDOS_LOGO_PIXEL 0xA2
#define CMDOS_LOGO_WIDTH 41

/* Horizontal PETSCII strokes follow the shapes of the six letters. */
static const char* const cmdos_logo[] = {
    " #####  #   #  ####          ###    #### ",
    "#       ## ##  #   #        #   #  #    #",
    "#       # # #  #   #        #   #  #     ",
    "#       #   #  #   #  ####  #   #   #### ",
    "#       #   #  #   #        #   #       #",
    "#       #   #  #   #        #   #  #    #",
    " #####  #   #  ####          ###    #### "
};

#endif
