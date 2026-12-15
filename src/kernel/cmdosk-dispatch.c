#include "../locale/locale.h"
#include <conio.h>
#include <cbm.h>
#include <string.h>
#include "cmdosk-internal.h"
#include "cmdosk-context.h"

static void native_stage(void)
{
    static const unsigned int destination[] = {0x1300, 0x9000, 0x9080};
    unsigned char step = KRNL_REQUEST.x;

    if (step <= KRNL_NATIVE_64_SECOND && KRNL_REQUEST.count <= KRNL_BUFFER_SIZE) {
        memcpy((void*)destination[step], KRNL_REQUEST.data, KRNL_REQUEST.count);
    } else if (step == KRNL_NATIVE_128_ENTER) {
        ((void (*)(void))0x1300)();
    } else if (step == KRNL_NATIVE_64_ENTER) {
        memcpy((void*)0x8000, (const void*)0x9000, 9);
        ((void (*)(void))0xFF4D)();
    }
}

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
        case KRNL_CONSOLE_CLEAR:
            krnl_tui_reset();
            cursor(0);
            break;
        case KRNL_CONSOLE_DRAW:
            if (KRNL_REQUEST.y < 25 && KRNL_REQUEST.x < KRNL_TUI_WIDTH &&
                KRNL_REQUEST.count <= KRNL_TUI_WIDTH - KRNL_REQUEST.x) {
                krnl_tui_text_span(KRNL_REQUEST.x, KRNL_REQUEST.y, KRNL_REQUEST.count,
                                   KRNL_REQUEST.style, KRNL_REQUEST.data);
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
        case KRNL_NATIVE_STAGE:
            native_stage();
            break;
        case KRNL_KEY_READ:
        case KRNL_KEY_POLL:
        case KRNL_SESSION_KEY:
            KRNL_REQUEST.count = 0;
            KRNL_REQUEST.result = KRNL_REQUEST.operation == KRNL_KEY_POLL ?
                                  cbm_k_getin() : cgetc();
            if (!shell_active && krnl_session_hotkey(KRNL_REQUEST.result)) {
                krnl_session_suspend();
                KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
                KRNL_REQUEST.result = 0;
            }
            break;
        default:
            if (!krnl_shell_dispatch()) krnl_disk_dispatch();
            break;
    }
}
