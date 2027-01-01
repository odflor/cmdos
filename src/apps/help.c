#include "../kernel/cmdosk-abi.h"

int main(void)
{
    KRNL_REQUEST.operation=KRNL_ARGS;
    ((void (*)(void))0x0e00)();
    KRNL_REQUEST.style=3;
    KRNL_REQUEST.operation=KRNL_VIEW;
    ((void (*)(void))0x0e00)();
    return !KRNL_REQUEST.result;
}
