#include <c128.h>
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "cmdos-boot.h"
#include "cmdos-branding.h"
#include "../kernel/cmdosk-abi.h"
#include "../kernel/cmdosk-memory.h"
#include "../locale/locale.h"

#define BOOT_LFN 3
#define BOOT_CHUNK 256u
#define BAR_X ((KRNL_TUI_WIDTH - BAR_WIDTH) / 2)
#define BAR_Y 21
#define BAR_WIDTH CMDOS_PROGRESS_WIDTH
#define BAR_COLOR_WIDTH CMDOS_PROGRESS_STRIPE
#define KERNAL_IO_STATUS (*(volatile unsigned char*)0x90)

static unsigned char phase;
void boot_bind_keys(void);

static void splash(void)
{
    unsigned char row, column;

    videomode(VIDEOMODE_80COL);
    (*(volatile unsigned char*)0xD011) &= 0x6f;
    (*(volatile unsigned char*)0xD030) |= 1;
    bgcolor(COLOR_BLACK);
    bordercolor(COLOR_BLACK);
    cursor(0);
    clrscr();
    textcolor(COLOR_CYAN);
    for (row = 0; row < sizeof(cmdos_logo) / sizeof(cmdos_logo[0]); ++row) {
        gotoxy(19, 9 + row);
        for (column = 0; cmdos_logo[row][column]; ++column) {
            cputc(cmdos_logo[row][column] == '#' ? CMDOS_LOGO_PIXEL : ' ');
        }
    }
    textcolor(COLOR_GRAY2);
    cputcxy(BAR_X - 1, BAR_Y, '[');
    chline(BAR_WIDTH);
    cputc(']');
    phase = 0;
}

static void boot_tick(void)
{
    unsigned char i, x, cell;

    x = phase ? phase - 1 : BAR_WIDTH - 1;
    textcolor(COLOR_GRAY2);
    chlinexy(BAR_X + x, BAR_Y, 1);
    revers(1);
    x = phase;
    gotoxy(BAR_X + x, BAR_Y);
    for (i = 0; i < sizeof(cmdos_colors); ++i) {
        textcolor(cmdos_colors[i]);
        for (cell = 0; cell < BAR_COLOR_WIDTH; ++cell) {
            cputc(' ');
            if (++x == BAR_WIDTH) {
                x = 0;
                gotoxy(BAR_X, BAR_Y);
            }
        }
    }
    revers(0);
    if (++phase == BAR_WIDTH) phase = 0;
}

static unsigned char load_image(const char* name, unsigned int address,
                                unsigned int size, const unsigned char* prefix,
                                unsigned char prefix_size)
{
    unsigned char header[2];
    unsigned int offset = 0, chunk;

    if (cbm_open(BOOT_LFN, 8, CBM_READ, name)) return 0;
    if (cbm_read(BOOT_LFN, header, prefix_size) == prefix_size &&
        !memcmp(header, prefix, prefix_size)) {
        while (offset < size) {
            chunk = size - offset;
            if (chunk > BOOT_CHUNK) chunk = BOOT_CHUNK;
            if (cbm_read(BOOT_LFN, (void*)(address + offset), chunk) != (int)chunk)
                break;
            offset += chunk;
            boot_tick();
        }
    }
    cbm_close(BOOT_LFN);
    return offset == size;
}

unsigned char boot_load_shell(void)
{
    static const unsigned char language = CMDOS_LANGUAGE_ID;
    return load_image("shell", CMDP_BANK0_START, SHELL_IMAGE_SIZE, &language, 1);
}

void __fastcall__ boot_status(unsigned char reu)
{
    unsigned char device, status;
    char capacity[5];

    for (device = 8; device <= 11; ++device) {
        cputc('A' + device - 8);
        cputc(':');
        KERNAL_IO_STATUS = 0;
        cbm_k_listen(device);
        cbm_k_second(0x6f);
        status = cbm_k_readst();
        cbm_k_unlsn();
        if (status) {
            cputs(TXT_BOOT_DRIVE_MISSING);
        } else {
            cputs(" IEC ");
            cputs(utoa(device, capacity, 10));
            cputs(".\r\n");
        }
    }
    KERNAL_IO_STATUS = 0;
    if (reu) {
        cputs(TXT_REU_DETECTED);
        if (reu >= 16) {
            cputs(utoa(reu == KRNL_REU_16MIB ? 16 : reu >> 4, capacity, 10));
            cputs(" MB.\r\n");
        } else {
            cputs(utoa((unsigned int)reu << 6, capacity, 10));
            cputs(" KB.\r\n");
        }
    }
    boot_bind_keys();
}

void main(void)
{
    static const unsigned char kernel_address[] = {
        (unsigned char)CMDOS_KERNEL_ADDRESS, CMDOS_KERNEL_ADDRESS >> 8
    };

    splash();
    boot_tick();
    while (!load_image("kernel", CMDOS_KERNEL_ADDRESS, KERNEL_IMAGE_SIZE,
                       kernel_address, sizeof(kernel_address))) {
        textcolor(COLOR_LIGHTRED);
        cputsxy(8, 23, TXT_BOOT_LOAD_ERROR);
        cgetc();
        splash();
        boot_tick();
    }
    ((void (*)(void))CMDOS_KERNEL_ADDRESS)();
}
