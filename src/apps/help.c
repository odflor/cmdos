#include "../locale/locale.h"
#include <conio.h>

static const char* const pages[] = {
    TXT_HELP_01
    TXT_HELP_02
    TXT_HELP_03
    TXT_HELP_04
    TXT_HELP_05
    TXT_HELP_06
    TXT_HELP_07
    TXT_HELP_08
    TXT_HELP_09
    TXT_HELP_10
    TXT_HELP_11
    TXT_HELP_12
    TXT_HELP_13
    TXT_HELP_14
    TXT_HELP_15
    TXT_HELP_16,

    "Command-OS - EDIT\r\n\r\n"
    TXT_HELP_18
    TXT_HELP_19
    TXT_HELP_20
    TXT_HELP_21
    TXT_HELP_22
    "\r\n"
    TXT_HELP_24
    TXT_HELP_25
    TXT_HELP_26
    TXT_HELP_27
    TXT_HELP_28
    TXT_HELP_29
    TXT_HELP_30
    TXT_HELP_31
    "\r\n"
    TXT_HELP_33
    TXT_HELP_34,

    TXT_HELP_35
    TXT_HELP_36
    TXT_HELP_37
    TXT_HELP_38
    TXT_HELP_39
    TXT_HELP_40
    TXT_HELP_CLS
    TXT_HELP_41
    TXT_HELP_42
    "\r\n"
    TXT_HELP_44
    TXT_HELP_45
    TXT_HELP_46
    TXT_HELP_47
    TXT_HELP_48
    TXT_HELP_49
    TXT_HELP_50
    TXT_HELP_51
    TXT_HELP_52
};

int main(void)
{
    unsigned char page, key;

    for (page = 0; page < sizeof(pages) / sizeof(pages[0]); ++page) {
        clrscr();
        cputs(pages[page]);
        cputs(page == 2 ? TXT_HELP_53 : TXT_HELP_54);
        do {
            key = cgetc();
        } while (key != CH_ENTER && key != CH_ESC);
        if (key == CH_ESC) break;
    }
    cputs("\r\n\r\n");
    return 0;
}
