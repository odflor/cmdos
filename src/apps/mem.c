#include "../locale/locale.h"
#include <conio.h>
#include "../kernel/cmdosk-abi.h"
#include "../kernel/cmdosk-memory.h"

struct segment {
    const char* name;
    unsigned int start;
    unsigned int end;
    unsigned char is_free;
};

static const struct segment bank0[] = {
#include "cmdos-memory.inc"
};

static const struct segment bank1[] = {
    { TXT_MEM_CMDP, CMDP_BANK1_START, CMDP_BANK1_END - 1, 0 }
};

static void put_address(unsigned int address)
{
    static const char digits[] = "0123456789ABCDEF";
    char text[6];
    unsigned char count;

    text[0] = '$';
    for (count = 1; count < 5; ++count) {
        text[count] = digits[address >> 12];
        address <<= 4;
    }
    text[5] = '\0';
    cputs(text);
}

static void put_size(unsigned int bytes)
{
    unsigned int hundredths = (bytes >> 10) * 100
                            + ((bytes & 1023) * 25 + 128) / 256;
    unsigned char whole = (unsigned char)(hundredths / 100);
    unsigned char fraction = (unsigned char)(hundredths % 100);
    char text[] = " 0.00";

    if (whole >= 10) {
        text[0] = '0' + whole / 10;
    }
    text[1] = '0' + whole % 10;
    text[3] = '0' + fraction / 10;
    text[4] = '0' + fraction % 10;
    cputs(text);
}

static void show_bank(const char* title, const struct segment* segments,
                      unsigned char count)
{
    unsigned char index;
    unsigned int assigned = 0;
    unsigned int free = 0;

    cputs(TXT_MEM_COLUMNS);
    cputs(title);
    for (index = 0; index < count; ++index) {
        unsigned int bytes = segments[index].end - segments[index].start + 1;

        if (segments[index].is_free) {
            free += bytes;
        } else {
            assigned += bytes;
        }
        put_address(segments[index].start);
        cputs("    ");
        put_address(segments[index].end);
        cputs("    ");
        put_size(bytes);
        cputs("    ");
        cputs(segments[index].name);
        cputs("\r\n");
    }
    cputs(TXT_MEM_ASSIGNED);
    put_size(assigned);
    cputs(TXT_MEM_FREE_TOTAL);
    put_size(free);
    cputs(" KiB\r\n");
}

int main(void)
{
    unsigned char key;

    do {
        clrscr();
        show_bank(TXT_MEM_BANK0, bank0, sizeof(bank0) / sizeof(bank0[0]));
        cputs(TXT_MEM_COLOR);
        cputs(TXT_MEM_MORE);
        do {
            KRNL_REQUEST.operation = KRNL_KEY_READ;
            ((void (*)(void))0x0E00)();
            key = KRNL_REQUEST.result;
        } while (KRNL_REQUEST.count != KRNL_SESSION_RESUMED &&
                 key != CH_ENTER && key != CH_ESC);
    } while (KRNL_REQUEST.count == KRNL_SESSION_RESUMED);

    if (key == CH_ESC) {
        cputs("\r\n");
        return 0;
    }

    clrscr();
    show_bank(TXT_MEM_BANK1, bank1, sizeof(bank1) / sizeof(bank1[0]));
    cputs(TXT_MEM_COMMON);
    KRNL_REQUEST.operation = KRNL_REU_STATUS;
    ((void (*)(void))0x0E00)();
    if (KRNL_REQUEST.result > 1) {
        cprintf("%s: %u KiB\r\n",
                KRNL_REQUEST.style == KRNL_EXPANDED_GEO ? "GeoRAM/NeoRAM" : "REU",
                KRNL_REQUEST.result == KRNL_REU_16MIB ? 16384u :
                (unsigned int)KRNL_REQUEST.result << 6);
    } else {
        cputs(TXT_MEM_REU_ABSENT);
    }
    KRNL_REQUEST.operation = KRNL_ARGS;
    ((void (*)(void))0x0E00)();
    if (KRNL_REQUEST.style) {
        cputs(TXT_RETURN_KEY);
        KRNL_REQUEST.operation = KRNL_KEY_READ;
        ((void (*)(void))0x0E00)();
    }
    return 0;
}
