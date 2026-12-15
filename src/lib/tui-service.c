#include <cbm.h>
#include <conio.h>
#include "tui.h"

unsigned char tui_application_key(void)
{
    unsigned char key;

    KRNL_REQUEST.operation = KRNL_KEY_READ;
    ((void (*)(void))0x0E00)();
    key = KRNL_REQUEST.result;
    KRNL_REQUEST.result = 0;
    return key;
}

void tui_dialog(const char* title, const char* message, const char* keys, unsigned char input)
{
    krnl_tui_box(15, 8, 50, input ? 8 : 6, title, keys);
    krnl_tui_text_span(16, 10, 48, KRNL_TUI_POPUP, (const unsigned char*)message);
}
