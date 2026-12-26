#include "../locale/locale.h"
#include "../kernel/cmdosk-abi.h"
#include "../runtime/cmdos-branding.h"
#include <conio.h>
#include <stdlib.h>

static void call(unsigned char op)
{
    KRNL_REQUEST.operation = op;
    ((void (*)(void))0x0E00)();
}

static void print_size(unsigned int size)
{
    char digits[6];
    cputs(utoa(size,digits,10));
}

int main(void)
{
    static const char* const details[] = {
        "CMD-OS " CMDOS_VERSION,
        "-------------------",
        TXT_VER_HOST,
        "CPU: MOS 8502 @ 2 MHz",
        TXT_VER_VIDEO,
        "M: ",
        TXT_VER_DRIVE
    };
    unsigned char row, column, vram, reu, drive;
    const char* pixels;

    call(KRNL_ARGS);
    drive = KRNL_REQUEST.y;
    vram = KRNL_REQUEST.count;
    call(KRNL_REU_STATUS);
    reu = KRNL_REQUEST.result;
    cputs("\r\n");
    for (row = 0; row < sizeof(details) / sizeof(details[0]); ++row) {
        KRNL_REQUEST.style = 0;
        call(KRNL_CONSOLE_POSITION);
        KRNL_REQUEST.x = 0;
        KRNL_REQUEST.count = CMDOS_LOGO_WIDTH;
        KRNL_REQUEST.style = KRNL_TUI_ACCENT;
        pixels = cmdos_logo[row];
        for (column = 0; column < CMDOS_LOGO_WIDTH; ++column) {
            KRNL_REQUEST.data[column] = *pixels == '#' ? CMDOS_LOGO_PIXEL : ' ';
            if (*pixels) ++pixels;
        }
        call(KRNL_CONSOLE_DRAW);
        cputs("   ");
        cputs(details[row]);
        if (row == 4) {
            print_size(vram);
            cputs(" KiB VRAM");
        } else if (row == 5) {
            if (!reu) cputs(TXT_VER_NO_REU);
            else {
                print_size(reu == KRNL_REU_16MIB ? 16384u : (unsigned int)reu << 6);
                cputs(" KiB");
            }
        } else if (row == 6) {
            cputc(drive ? 'A' + drive - 8 : 'M');
            cputc(':');
        }
        cputs("\r\n");
    }
    KRNL_REQUEST.style = 0;
    call(KRNL_CONSOLE_POSITION);
    for (column = 0; column < sizeof(cmdos_colors); ++column) {
        KRNL_REQUEST.x = CMDOS_LOGO_WIDTH + 3 + column * 3;
        KRNL_REQUEST.count = 3;
        KRNL_REQUEST.data[0] = 0;
        KRNL_REQUEST.style = cmdos_colors[column] | 0x80;
        call(KRNL_CONSOLE_DRAW);
    }
    /* A zero-width span restores the console color without drawing a cell. */
    KRNL_REQUEST.x = 0;
    KRNL_REQUEST.count = 0;
    KRNL_REQUEST.style = KRNL_TUI_TEXT;
    call(KRNL_CONSOLE_DRAW);
    cputs("\r\n\r\n");
    return 0;
}
