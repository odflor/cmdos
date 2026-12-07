#include "../locale/locale.h"
#include <conio.h>
#include <cbm.h>
#include <string.h>
#include "cmdosk-internal.h"
#include "cmdosk-context.h"

void krnl_service_dispatch(void)
{
    unsigned char i;

    KRNL_REQUEST.result = 0;
    switch (KRNL_REQUEST.operation) {
        case KRNL_CONSOLE_WRITE:
            if (KRNL_REQUEST.count > KRNL_BUFFER_SIZE) break;
            for (i = 0; i < KRNL_REQUEST.count; ++i) {
                if (KRNL_REQUEST.style) cbm_k_bsout(KRNL_REQUEST.data[i]);
                else cputc(KRNL_REQUEST.data[i]);
            }
            break;
        case KRNL_CONSOLE_POSITION:
            if (!KRNL_REQUEST.style) {
                KRNL_REQUEST.x = wherex();
                KRNL_REQUEST.y = wherey();
            } else if (KRNL_REQUEST.style == 2) {
                cursor(KRNL_REQUEST.x);
            } else {
                gotoxy(KRNL_REQUEST.x, KRNL_REQUEST.y);
            }
            break;
        case KRNL_DIR_OPEN:
        case KRNL_DIR_NEXT:
        case KRNL_DIR_CLOSE:
            krnl_directory_dispatch();
            break;
        case KRNL_ARGS:
            strcpy((char*)KRNL_REQUEST.data, cmdp_arguments);
            KRNL_REQUEST.y = current_drive;
            KRNL_REQUEST.x = cmdp_basic_drive;
            break;
        case KRNL_NATIVE_EXIT:
            if (krnl_disk_busy()) cputs(TXT_SESSION_CLOSE_FILES "\r\n");
            else KRNL_REQUEST.result = krnl_session_confirm_exit(TXT_SESSION_ASK_NATIVE);
            break;
        case KRNL_TUI_CLEAR:
            krnl_tui_reset();
            cursor(0);
            break;
        case KRNL_TUI_DRAW:
            if (KRNL_REQUEST.y < 25 && KRNL_REQUEST.x < KRNL_TUI_WIDTH &&
                KRNL_REQUEST.count <= KRNL_TUI_WIDTH - KRNL_REQUEST.x) {
                krnl_tui_text_span(KRNL_REQUEST.x, KRNL_REQUEST.y, KRNL_REQUEST.count,
                          KRNL_REQUEST.style, KRNL_REQUEST.data);
            }
            break;
        case KRNL_TUI_DIALOG:
            krnl_tui_box(15, 8, 50, 6 + (KRNL_REQUEST.x & 2), (const char*)KRNL_REQUEST.data,
                         (const char*)KRNL_REQUEST.data + 100);
            krnl_tui_text_span(16, 10, 48, KRNL_TUI_POPUP, KRNL_REQUEST.data + 50);
            break;
        case KRNL_TUI_BOX:
            if (KRNL_REQUEST.count >= 3 && KRNL_REQUEST.data[0] >= 6 &&
                KRNL_REQUEST.x + KRNL_REQUEST.count <= KRNL_TUI_WIDTH &&
                KRNL_REQUEST.y + KRNL_REQUEST.data[0] <= 24) {
                krnl_tui_box(KRNL_REQUEST.x, KRNL_REQUEST.y, KRNL_REQUEST.count,
                    KRNL_REQUEST.data[0], (const char*)KRNL_REQUEST.data + 1,
                    (const char*)KRNL_REQUEST.data + 61);
            }
            break;
        case KRNL_KEY_READ:
            KRNL_REQUEST.result = cgetc();
            break;
        case KRNL_KEY_POLL:
            KRNL_REQUEST.result = cbm_k_getin();
            break;
        case KRNL_SESSION_KEY:
            KRNL_REQUEST.count = 0;
            KRNL_REQUEST.result = cgetc();
            if (krnl_session_hotkey(KRNL_REQUEST.result)) {
                krnl_session_suspend();
                KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
            }
            break;
        case KRNL_TUI_MENU_CHUNK:
            krnl_tui_menu_chunk();
            break;
        case KRNL_TUI_MENU:
            if (KRNL_REQUEST.style & KRNL_MENU_TITLED) {
                KRNL_REQUEST.style &= ~KRNL_MENU_TITLED;
                KRNL_REQUEST.data[KRNL_BUFFER_SIZE - 1] = 0;
                krnl_tui_menu((const char*)KRNL_REQUEST.data + KRNL_MENU_TITLE_OFFSET);
            } else krnl_tui_menu(0);
            break;
        case KRNL_TUI_CURSOR:
            gotoxy(KRNL_REQUEST.x, KRNL_REQUEST.y);
            cursor(1);
            break;
        default:
            if (!krnl_shell_dispatch()) krnl_disk_dispatch();
            break;
    }
}
