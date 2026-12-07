#include <conio.h>
#include <string.h>
#include "../kernel/cmdosk-abi.h"
#include "../locale/locale.h"
#include "../runtime/cmdos-progress.h"
#include "file-progress.h"

#define BOX_Y 9
#define BAR_Y (BOX_Y + 3)
#define BOX_WIDTH (CMDOS_PROGRESS_WIDTH + 2)
#define BOX_X ((KRNL_TUI_WIDTH - BOX_WIDTH) / 2)
#define BAR_X (BOX_X + 1)

static unsigned char phase;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static void draw_bar(unsigned char x, unsigned char width,
                     unsigned char style, const char* text)
{
    strcpy((char*)KRNL_REQUEST.data, text);
    KRNL_REQUEST.x = x;
    KRNL_REQUEST.y = BAR_Y;
    KRNL_REQUEST.count = width;
    KRNL_REQUEST.style = style;
    call(KRNL_TUI_DRAW);
}

static unsigned char next_drive(unsigned char device)
{
    unsigned char candidate = device;

    do {
        candidate = candidate == 11 ? 0 : candidate ? candidate + 1 : 8;
        if (candidate == device) break;
        KRNL_REQUEST.y = candidate;
        call(KRNL_DIR_OPEN);
        if (!KRNL_REQUEST.result) {
            call(KRNL_DIR_CLOSE);
            return candidate;
        }
    } while (1);
    return device;
}

unsigned char file_name_input(char* name, unsigned char* device)
{
    char drive[] = "M:";
    unsigned char size = strlen(name), key;
    unsigned char suggested = device ? size : 0, limit = device ? 16 : 40;
    unsigned char left = device ? 21 : 17;

    for (;;) {
        if (device) {
            drive[0] = *device ? 'A' + *device - 8 : 'M';
            draw_bar(17, 2, KRNL_TUI_POPUP | 0x80, drive);
        }
        draw_bar(left, limit + 1, KRNL_TUI_POPUP | 0x80, name);
        KRNL_REQUEST.x = left + size;
        KRNL_REQUEST.y = BAR_Y;
        call(KRNL_TUI_CURSOR);
        call(KRNL_KEY_READ);
        key = KRNL_REQUEST.result;
        if (key == CH_ESC) return 0;
        if (key == (device ? CH_F1 : CH_F2)) return 2;
        if (key == CH_ENTER || key == 10) return 1;
        if (device && key == CH_F2) {
            *device = next_drive(*device);
        } else if (key == CH_DEL && size) {
            name[--size] = 0;
            suggested = 0;
        } else if (((key >= 32 && key < 127) || key >= 160) && (size < limit || suggested)) {
            if (suggested) size = 0;
            name[size++] = key;
            name[size] = 0;
            suggested = 0;
        }
    }
}

void file_progress_tick(void)
{
    unsigned char i, width, style, x = phase;

    draw_bar(BAR_X + (x ? x - 1 : CMDOS_PROGRESS_WIDTH - 1), 1, COLOR_GRAY2, "\xC0");
    for (i = 0; i < sizeof(cmdos_colors); ++i) {
        style = cmdos_colors[i] | 0x80;
        width = CMDOS_PROGRESS_WIDTH - x;
        if (width > CMDOS_PROGRESS_STRIPE) width = CMDOS_PROGRESS_STRIPE;
        draw_bar(BAR_X + x, width, style, "   ");
        x += CMDOS_PROGRESS_STRIPE;
        if (x >= CMDOS_PROGRESS_WIDTH) {
            x -= CMDOS_PROGRESS_WIDTH;
            if (x) draw_bar(BAR_X, x, style, "   ");
        }
    }
    if (++phase == CMDOS_PROGRESS_WIDTH) phase = 0;
}

void file_progress_start(const char* name, unsigned char saving)
{
#ifdef CMDOS_BASIC_EDITOR
#if CMDOS_LANGUAGE_ID == 2
    const char* title = saving == 2 ? " Compilando BASIC" :
                        saving == 3 ? " Generando archivo PRG" :
#else
    const char* title = saving == 2 ? " Compiling BASIC" :
                        saving == 3 ? " Writing PRG file" :
#endif
                        saving ? TXT_FILE_SAVING : TXT_FILE_OPENING;
#endif
    KRNL_REQUEST.x = BOX_X;
    KRNL_REQUEST.y = BOX_Y;
    KRNL_REQUEST.count = BOX_WIDTH;
    KRNL_REQUEST.data[0] = 6;
#ifdef CMDOS_BASIC_EDITOR
    strcpy((char*)KRNL_REQUEST.data + 1, title);
#else
    strcpy((char*)KRNL_REQUEST.data + 1, saving ? TXT_FILE_SAVING : TXT_FILE_OPENING);
#endif
    KRNL_REQUEST.data[61] = 0;
    call(KRNL_TUI_BOX);

    KRNL_REQUEST.x = BAR_X + 1;
    KRNL_REQUEST.y = BOX_Y + 2;
    KRNL_REQUEST.count = strlen(name);
    KRNL_REQUEST.style = KRNL_TUI_POPUP;
    strcpy((char*)KRNL_REQUEST.data, name);
    call(KRNL_TUI_DRAW);

    KRNL_REQUEST.x = BAR_X;
    KRNL_REQUEST.y = BAR_Y;
    KRNL_REQUEST.count = CMDOS_PROGRESS_WIDTH;
    KRNL_REQUEST.style = COLOR_GRAY2;
    memset(KRNL_REQUEST.data, 0xC0, CMDOS_PROGRESS_WIDTH);
    call(KRNL_TUI_DRAW);
    phase = 0;
    file_progress_tick();
}
