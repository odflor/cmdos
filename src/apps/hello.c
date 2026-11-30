#include "../locale/locale.h"
#include <conio.h>
#include "../kernel/cmdosk-abi.h"

/* First external CMD-OS application prototype. */
int main(void)
{
    cputs(TXT_HELLO_TITLE);
    cputs(TXT_HELLO_LOADED);
    cputs(TXT_HELLO_RETURN);
    KRNL_REQUEST.operation = KRNL_ARGS;
    ((void (*)(void))0x0E00)();
    if (KRNL_REQUEST.data[0]) {
        cputs(TXT_HELLO_ARGUMENTS);
        cputs((const char*)KRNL_REQUEST.data);
        cputs("\r\n");
    }
    cputs(TXT_HELLO_WAIT);
    KRNL_REQUEST.operation = KRNL_KEY_READ;
    ((void (*)(void))0x0E00)();
    return 0;
}
