#include "../locale/locale.h"
#include <conio.h>

#if CMDOS_LANGUAGE_ID == 2
#include "../locale/help-es.h"
#else
#include "../locale/help-en.h"
#endif

static const char* const pages[] = {
    HELP_COMMANDS, HELP_FILES, HELP_PROGRAMS, HELP_EDIT,
    HELP_BASIC, HELP_MUSIC, HELP_MEMORY
};
#define PAGE_COUNT (sizeof(pages) / sizeof(pages[0]))

int main(void)
{
    unsigned char page, key;

    for (page = 0; page < PAGE_COUNT; ++page) {
        clrscr();
        cputs(pages[page]);
        cputs(page == PAGE_COUNT - 1 ? HELP_END : HELP_NEXT);
        do {
            key = cgetc();
        } while (key != CH_ENTER && key != CH_ESC);
        if (key == CH_ESC) break;
    }
    cputs("\r\n\r\n");
    return 0;
}
