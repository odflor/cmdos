#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "tui.h"

/* Only the open pull-down needs an index. All definitions are local to the app. */
static const unsigned char* labels[22];
static unsigned char x, y, width, inset;

static void draw(unsigned char row, unsigned char active)
{
    unsigned char line = y + row + 1 + inset;
    if (*labels[row]) {
        krnl_tui_text_span(x+1,line,width-2,active ? KRNL_TUI_POPUP|128 : KRNL_TUI_POPUP,labels[row]);
    } else {
        gotoxy(x,line);
        textcolor(KRNL_TUI_POPUP);
        cputc(0xab);
        chline(width-2);
        cputc(0xb3);
    }
}

void tui_menu(const unsigned char* definition, unsigned int size, const char* title)
{
    static unsigned char group, groups, first, count, height, row, selected, key, i;
    register const unsigned char* p;
    const unsigned char* end = definition+size;
    KRNL_REQUEST.result = 0;
    width = KRNL_REQUEST.style;
    y = KRNL_REQUEST.y;
    inset = title ? 2 : 0;
    if (!size || y>=24 || width<3 || width>80) return;
    groups=*definition++;
    if (!groups || groups>8) return;
    group=0;
    for (;;) {
        p=definition;
        first=1;
        for (i=0;;) {
            if (p+2>=end) return;
            x=*p++;
            count=*p++;
            if (!count || count>22 || !*p) return;
            for (row=0;row<count;++row) {
                labels[row]=p;
                while (p<end && *p) ++p;
                if (p==end) return;
                ++p;
            }
            /* Column 255 hides a group but reserves its action numbers. */
            if (x!=255 && i++==group) break;
            first+=count;
        }
        height=count+(title ? 6 : 2);
        if (x>80-width || height>24-y) return;
        krnl_tui_box(x,y,width,height,title,title ? TXT_PICK_KEYS : "");
        for (row=0;row<count;++row) draw(row,!row);
        selected=0;
        for (;;) {
            key=tui_application_key();
            if (KRNL_REQUEST.count==KRNL_SESSION_RESUMED) return;
            /* The last action in the first group is Exit in every main menu. */
            if (!title && key==TUI_KEY_EXIT) {
                KRNL_REQUEST.result=definition[1];
                return;
            }
            if (key==CH_ENTER || key==10 || key==CH_ESC ||
                (groups>1 && (key==CH_CURS_LEFT || key==CH_CURS_RIGHT))) break;
            if (key!=CH_CURS_UP && key!=CH_CURS_DOWN) continue;
            draw(selected,0);
            do {
                if (key==CH_CURS_UP) selected=selected ? selected-1 : count-1;
                else if (++selected==count) selected=0;
            } while (!*labels[selected]);
            draw(selected,1);
        }
        textcolor(KRNL_TUI_TEXT);
        for (row=0;row<height;++row) cclearxy(x,y+row,width);
        if (key==CH_CURS_LEFT) group=group ? group-1 : groups-1;
        else if (key==CH_CURS_RIGHT) {
            if (++group==groups) group=0;
        } else {
            if (key!=CH_ESC) KRNL_REQUEST.result=first+selected;
            return;
        }
    }
}
