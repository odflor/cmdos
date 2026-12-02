#include <conio.h>
#include "cmdosk-internal.h"

void krnl_tui_reset(void)
{
    revers(0);
    cursor(1);
    bgcolor(KRNL_TUI_BACKGROUND);
    textcolor(KRNL_TUI_TEXT);
    clrscr();
}

void krnl_tui_text_span(unsigned char x, unsigned char y, unsigned char width,
                      unsigned char style, const unsigned char* text)
{
    gotoxy(x, y);
    textcolor(style & 15);
    revers(style >> 7);
    while (width--) {
        cputc(*text ? *text++ : ' ');
    }
    revers(0);
}

/* PETSCII junctions with a branch into the popup. */
#define CH_LEFT_TEE 0xAB
#define CH_RIGHT_TEE 0xB3

void krnl_tui_box(unsigned char x, unsigned char y, unsigned char width,
                unsigned char height, const char* title, const char* keys)
{
    unsigned char row;

    cursor(0);
    textcolor(KRNL_TUI_POPUP);
    revers(0);
    for (row = 0; row < height; ++row) {
        gotoxy(x, y + row);
        if (row == 0 || row == height - 1) {
            cputc(row == 0 ? CH_ULCORNER : CH_LLCORNER);
            chline(width - 2);
            cputc(row == 0 ? CH_URCORNER : CH_LRCORNER);
        } else if (row == 2 || (*keys && row == height - 3)) {
            cputc(CH_LEFT_TEE);
            chline(width - 2);
            cputc(CH_RIGHT_TEE);
        } else {
            cputc(CH_VLINE);
            cclear(width - 2);
            cputc(CH_VLINE);
        }
    }
    krnl_tui_text_span(x + 1, y + 1, width - 2, KRNL_TUI_POPUP | 0x80,
                      (const unsigned char*)title);
    if (*keys) {
        krnl_tui_text_span(x + 1, y + height - 2, width - 2, KRNL_TUI_POPUP,
                          (const unsigned char*)keys);
    }
}
