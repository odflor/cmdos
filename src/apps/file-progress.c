#include "../lib/tui.h"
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
    krnl_tui_text_span(x, BAR_Y, width, style, (const unsigned char*)text);
}

unsigned char tui_next_drive(unsigned char device)
{
    KRNL_REQUEST.y = device;
    call(KRNL_NEXT_DRIVE);
    return KRNL_REQUEST.result;
}

static unsigned char folders;

const char* tui_file_keys(unsigned char drive)
{
    KRNL_REQUEST.y = drive;
    call(KRNL_CD_SUFFIX);
    folders = drive && !KRNL_REQUEST.x;
    return TXT_FILE_LIST_KEYS + (folders ? 0 : drive ? sizeof(" F2 Mkdir")-1 : sizeof(" F2 Mkdir Left Up")-1);
}

void tui_new_folder(unsigned char drive)
{
    char name[41];
    char* cmd = (char*)KRNL_REQUEST.data;
    if (!folders) return;
    name[0]=0;
    krnl_tui_text_span(16,11,48,KRNL_TUI_POPUP,(const unsigned char*)" New folder   Enter Create   Esc Cancel");
    if (file_name_input(name,0)==1) {
        strcpy(cmd,"md:");
        strcat(cmd,name);
        KRNL_REQUEST.device=drive;
        call(KRNL_MKDIR);
        if (KRNL_REQUEST.result) {
            draw_bar(17,41,KRNL_TUI_POPUP,"Cannot create folder");
            tui_application_key();
        }
    }
    krnl_tui_text_span(16,11,48,KRNL_TUI_POPUP,(const unsigned char*)"");
}

unsigned char file_name_input(char* name, unsigned char* device)
{
    char drive[] = "M:";
    char input[39];
    char* field = device ? input : name;
    unsigned char size = strlen(name), key;
    unsigned char suggested = device ? size : 0, limit = device ? 38 : 40;
    unsigned char left = device ? 21 : 17;

    if (device) strcpy(field, name);
refresh:
    if (device) krnl_tui_text_span(16,14,48,KRNL_TUI_POPUP,
        (const unsigned char*)tui_file_keys(*device));

    for (;;) {
        if (device) {
            drive[0] = *device ? 'A' + *device - 8 : 'M';
            draw_bar(17, 2, KRNL_TUI_POPUP | 0x80, drive);
        }
        draw_bar(left, limit + 1, KRNL_TUI_POPUP | 0x80, field);
        gotoxy(left + size, BAR_Y);
        call(KRNL_KEY_CURSOR);
        key = KRNL_REQUEST.result;
        if (key == CH_ESC) return 0;
        if (device && key == 9) return 2;
        if (key == CH_F2) {
            if (!device) return 2;
            tui_new_folder(*device);
            continue;
        }
        if (key == CH_ENTER || key == 10) {
            if (!device) return 1;
            strcpy((char*)KRNL_REQUEST.data, field);
            KRNL_REQUEST.y = *device;
            KRNL_REQUEST.style = KRNL_PATH_DIALOG | KRNL_PATH_EMPTY;
            call(KRNL_PATH);
            if (!KRNL_REQUEST.result) {
                krnl_tui_text_span(17, BAR_Y - 1, 42, KRNL_TUI_POPUP, (const unsigned char*)"Invalid path");
                continue;
            }
            *device = KRNL_REQUEST.y;
            strcpy(name, (char*)KRNL_REQUEST.data);
            return 1;
        }
        if (device && key == CH_F1) {
            *device = tui_next_drive(*device);
            goto refresh;
        } else if (key == CH_DEL && size) {
            field[--size] = 0;
            suggested = 0;
        } else if (((key >= 32 && key <= 127) || key >= 160) && (size < limit || suggested)) {
            if (suggested) size = 0;
            field[size++] = key;
            field[size] = 0;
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
    const char* title = saving ? TXT_FILE_SAVING : TXT_FILE_OPENING;
    unsigned char width = CMDOS_PROGRESS_WIDTH;

#ifdef CMDOS_BASIC_EDITOR
    if (saving == 2) title = " Compiling BASIC";
    if (saving == 3) title = " Writing PRG file";
#endif
    krnl_tui_box(BOX_X, BOX_Y, BOX_WIDTH, 6, title, "");
    krnl_tui_text_span(BAR_X + 1, BOX_Y + 2, strlen(name), KRNL_TUI_POPUP,
                      (const unsigned char*)name);
    gotoxy(BAR_X, BAR_Y);
    textcolor(COLOR_GRAY2);
    while (width--) cputc(0xC0);
    phase = 0;
    file_progress_tick();
}
