#include "../locale/locale.h"
#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "tui.h"

#define PICK_ROWS 9

unsigned char __fastcall__ krnl_picker_matches(const char* name);

static void disk_call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

#ifdef CMDOS_BASIMP
/* CBM PRG is also the container for the system files. BASIC files
 * frequently have no extension, so do not require a .prg suffix. */
static unsigned char system_file(const char* name)
{
    const char* ext=strrchr(name,'.');
    if (ext) return !stricmp(ext,".cmd") || !stricmp(ext,".drv");
    return !stricmp(name,"boot") || !stricmp(name,"kernel") ||
           !stricmp(name,"navi") || !stricmp(name,"shell") || !stricmp(name,"ramprobe");
}
#endif

static unsigned char read_page(unsigned char device, unsigned char filter,
                               unsigned int skip, char names[][18])
{
    unsigned char count = 0, type, status;
    char* entry = names[0];

    KRNL_REQUEST.y = device;
    disk_call(KRNL_DIR_OPEN);
    if (KRNL_REQUEST.result) return 255;
    for (;;) {
        disk_call(KRNL_DIR_NEXT);
        status = KRNL_REQUEST.result;
        if (status) break;
        type = KRNL_REQUEST.style;
        KRNL_REQUEST.style = filter;
        if (KRNL_REQUEST.x == ' ' && (type != (filter & 0x7f) ||
            !krnl_picker_matches((const char*)KRNL_REQUEST.data))) continue;
#ifdef CMDOS_BASIMP
        if (KRNL_REQUEST.x==' ' && system_file((const char*)KRNL_REQUEST.data)) continue;
#endif
        if (skip) --skip;
        else if (count == PICK_ROWS) {
            ++count;
            break;
        } else {
            *entry = KRNL_REQUEST.x;
            strcpy(entry + 1, (const char*)KRNL_REQUEST.data);
            entry += 18;
            ++count;
        }
    }
    disk_call(KRNL_DIR_CLOSE);
    return status == 0 || status == KRNL_DIR_END ? count : 255;
}

unsigned char krnl_tui_pick_file(unsigned char* drive)
{
    char names[PICK_ROWS][18];
#ifdef CMDOS_BASIMP
    static char title[] = " A: Import BASIC PRG";
#else
    static char title[] = TXT_PICK_TITLE;
#endif
    char* command = (char*)KRNL_REQUEST.data;
    static unsigned int skip;
    static unsigned char count, row, selected, key;
    unsigned char filter = KRNL_REQUEST.style;
    const char* text;

restart:
    skip = selected = 0;
    title[1] = *drive ? 'A' + *drive - 8 : 'M';
    krnl_tui_box(15, 4, 50, 14, title, tui_file_keys(*drive));
reload:
    count = read_page(*drive, filter, skip, names);
    if (count == 255) {
        count = 0;
        strcpy(names[0], TXT_PICK_READ_ERROR);
    } else if (!count) strcpy(names[0], TXT_PICK_EMPTY);
    else if (selected >= count) selected = count - 1;

    for (;;) {
        for (row = 0; row < PICK_ROWS; ++row) {
            text = row < count || !row ? names[row] : "";
            krnl_tui_text_span(16, 6 + row, 48,
                KRNL_TUI_POPUP | (count && row == selected ? 0x80 : 0),
                (const unsigned char*)text);
        }
        key = tui_application_key();
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED || key == CH_ESC) return 0;
        if (key == CH_F1) {
            *drive = tui_next_drive(*drive);
            goto restart;
        }
        if (key == 9) return 1;
        if (key == CH_F2) {
            tui_new_folder(*drive);
            goto reload;
        }
        if (key == CH_CURS_LEFT && *drive) {
            strcpy(command, "cd:\x5f");
        } else if (count && (key == CH_ENTER || key == 10)) {
            if (names[selected][0] == ' ') {
                strcpy(command, names[selected] + 1);
                return 2;
            }
            strcpy(command, "cd:");
            strcat(command, names[selected] + 1);
        } else {
            if (key == CH_CURS_DOWN && selected + 1 < count) {
                if (++selected == PICK_ROWS) {
                    skip += PICK_ROWS;
                    selected = 0;
                    goto reload;
                }
            } else if (key == CH_CURS_UP) {
                if (selected) --selected;
                else if (skip) {
                    skip -= PICK_ROWS;
                    selected = PICK_ROWS - 1;
                    goto reload;
                }
            }
            continue;
        }
        KRNL_REQUEST.device = *drive;
        disk_call(KRNL_DISK_COMMAND);
        if (!KRNL_REQUEST.result) goto restart;
        krnl_tui_text_span(16, 15, 48, KRNL_TUI_POPUP, (const unsigned char*)TXT_PICK_READ_ERROR);
    }
}
