/* Private Bank 0 overlay. No pointer into the suspended caller is used. */
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/cmdosk-internal.h"
#include "dos-path.h"

#define R KRNL_REQUEST
#define DATA ((char*)R.data)
#define HEIGHT 22
#define WIDTH 80
#define BAR (COLOR_CYAN|128)
#define GOLD COLOR_YELLOW
#define BACK 0x9d
#define CACHE 50
#define LAST 65535u

typedef struct { char name[17]; unsigned char drive; unsigned row; } Place;
static Place file, history[5];
static unsigned char depth,hlp,handle,n,i,cr,wrap,ended,failed,selected,mode;
static unsigned top,end,match;
static char line[WIDTH+1], buf[128], query[41], text[81], location[12];
static const char* notice;
/* Bank 0 RAM behind I/O holds 50 complete display rows, including
 * terminators. The common transfer routines restore ROM/I/O before IRQs. */
static void cache_row(unsigned row, unsigned char write)
{
    unsigned address=0xd000u+(row%CACHE)*(WIDTH+1);
    R.style=0;
    R.count=WIDTH+1;
    if (write) {
        memcpy(DATA,line,WIDTH+1);
        krnl_aux_store(address);
    } else {
        krnl_aux_fetch(address);
        memcpy(line,DATA,WIDTH+1);
    }
}

static unsigned char call(unsigned char op)
{
    R.operation=op;
    ((void (*)(void))0x0e00)();
    return R.result;
}

/* A session switch would invalidate the manager currently backed up. */
unsigned char tui_application_key(void) { return cgetc(); }

#define print(x,y,w,c,s) krnl_tui_text_span(x,y,w,c,(const unsigned char*)(s))

static void close_file(void)
{
    if (handle) {
        R.x=handle;
        R.count=0;
        call(KRNL_DISK_CLOSE);
        handle=0;
    }
}

static unsigned char open_file(void)
{
    close_file();
    strcpy(DATA,file.name);
    R.y=file.drive;
    R.style=CBM_T_SEQ;
    call(KRNL_DISK_READ_OPEN);
    handle=R.x;
    end=0;
    ended=cr=wrap=failed=0;
    n=i=128;
    return handle;
}

static void reading(void)
{
    print(0,24,79,BAR," Reading...");
}

/* Keep a rolling viewport. Reopen and replay only for older rows. */
static unsigned char more(void)
{
    unsigned char len=0,ch;
    if (end==LAST) ended=1;
    if (ended) return 0;
    for (;;) {
        if (i==n) {
            if (n<128) goto eof;
            R.x=handle;
            R.count=128;
            n=call(KRNL_DISK_READ);
            if (n>128) { failed=1; goto eof; }
            if (!n) goto eof;
            memcpy(buf,DATA,n);
            i=0;
        }
        ch=buf[i++];
        if (cr && ch==10) { cr=0; continue; }
        cr=ch==13;
        if (cr || ch==10) {
            if (wrap) { wrap=0; continue; }
            break;
        }
        wrap=0;
        line[len++]=(ch<32 || (ch>=128 && ch<160)) ? ' ' : ch;
        if (len==WIDTH) { wrap=1; break; }
    }
    goto done;
eof:
    ended=1;
    close_file();
    if (!len) return 0;
done:
    line[len]=0;
    cache_row(end,1);
    ++end;
    return 1;
}

static unsigned char seek_row(unsigned row)
{
    if (row<end && end-row>CACHE) {
        reading();
        if (!open_file()) { failed=ended=1; return 0; }
    }
    if (row>=end) {
        while (row>=end) if (!more()) return 0;
        return 1;
    }
    cache_row(row,0);
    return 1;
}

static unsigned char link(char* s)
{
    char* p;
    if (!hlp || *s!='[' || !(p=strstr(s,"]("))) return 0;
    return strchr(p+2,')')!=0;
}

static void show(void)
{
    unsigned char y,c;
    unsigned row;
    char* s;
    if (top==LAST) {
        reading();
        while (more()) {}
        top=end>HEIGHT ? end-HEIGHT : 0;
    }
    if (top && !seek_row(top)) top=end ? end-1 : 0;
    print(0,0,79,BAR," File   Search   Go to   Help                                      F7 Menu");
    print(39,0,17,BAR,file.name);
    for (y=0;y<HEIGHT;++y) {
        row=top+y;
        c=COLOR_CYAN;
        s="";
        if (row>=top && row!=LAST && seek_row(row)) {
            s=line;
            if (hlp) {
                if (*s=='#') {
                    c=GOLD;
                    while (*s=='#' || *s==' ') ++s;
                } else if (link(s)) {
                    c=COLOR_LIGHTGREEN;
                    if (y==selected) c|=128;
                    strcpy(text,s+1);
                    *strstr(text,"](")=0;
                    s=text;
                } else if (!strncmp(s,"    ",4)) c=COLOR_WHITE;
                else if (strstr(s,"**")) {
                    char *p;
                    strcpy(text,s);
                    while ((p=strstr(text,"**"))!=0) memmove(p,p+2,strlen(p+2)+1);
                    s=text;
                    c=COLOR_WHITE;
                }
            }
            if (row==match) c=GOLD|128;
        }
        print(0,y+1,80,c,s);
    }
    print(0,23,80,COLOR_CYAN," Line");
    print(6,23,5,GOLD,utoa(top+1,location,10));
    print(12,23,9,COLOR_CYAN,"");
    if (ended && end) {
        print(12,23,1,COLOR_CYAN,"/");
        print(14,23,5,GOLD,utoa(end,location,10));
    }
    if (failed) notice="Read error";
    else if (!notice && hlp && (!ended || end-top>HEIGHT)) notice="Tab Link   F6 Index   Left Back";
    print(21,23,58,GOLD,notice ? notice : ended && end-top<=HEIGHT ? "End of file" : "");
    notice=0;
    print(0,24,79,BAR," Ctrl+U/D Page   Ctrl+F Find   Ctrl+G Next   Ctrl+L Line   F7 Menu   Esc Close");
}

static unsigned char prompt(const char* label)
{
    unsigned char k,l=0;
    text[0]=0;
    krnl_tui_box(14,8,52,7,label," Enter OK   Esc Cancel");
    for (;;) {
        print(18,11,42,BAR,text);
        gotoxy(18+l,11);
        cursor(1);
        k=cgetc();
        cursor(0);
        if (k==CH_ESC) return 0;
        if (k==CH_ENTER) return l;
        if (k==CH_DEL) { if (l) --l; }
        else if ((k>=32 && k<128 || k>=160) && l<40) text[l++]=k;
        text[l]=0;
    }
}

/* Prefer a whole keyword in a heading over incidental words in examples. */
static unsigned char letter(unsigned char c)
{
    c&=127;
    return c>=65 && c<=90;
}

static void topic(void)
{
    unsigned char len=strlen(query);
    unsigned first=LAST;
    char *p;
    while (more()) {
        if (mode==4 && *line!='#') continue;
        for (p=line;*p;++p) {
            if (strnicmp(p,query,len)) continue;
            if (*line=='#' && (p==line || !letter(p[-1])) && !letter(p[len])) {
                top=match=end-1;
                return;
            }
            if (first==LAST) first=end-1;
        }
    }
    if (mode==4) query[0]=0;
    else if (first!=LAST) top=match=first;
    else notice="Topic not found";
}

static void find(unsigned start)
{
    unsigned char len=strlen(query);
    char* p;
    reading();
    for (;start!=LAST && seek_row(start);++start)
        for (p=line;*p;++p)
            if (!strnicmp(p,query,len)) { top=match=start; return; }
    notice="Not found";
}

/* Collect headings on demand. Pages of headings are read sequentially. */
static void index_page(void)
{
    unsigned list[20];
    unsigned char j,k,count;
    reading();
    if (!open_file()) { failed=ended=1; return; }
    do {
        count=0;
        krnl_tui_clear();
        print(0,0,79,BAR," Index");
        while (count<20 && more()) if (*line=='#') {
            list[count++]=end-1;
            print(2,count+1,76,GOLD,line);
        }
        if (!count) return;
        j=0;
        print(0,24,79,BAR," Up/Down   Enter Open    Space More    Esc Cancel");
        for (;;) {
            cputcxy(0,j+2,'>');
            k=cgetc();
            cputcxy(0,j+2,' ');
            if (k==CH_ESC) return;
            if (k==CH_ENTER) { top=list[j]; return; }
            if (k==' ') break;
            if (k==CH_CURS_DOWN && j+1<count) ++j;
            if (k==CH_CURS_UP && j) --j;
        }
    } while (!ended);
}

static void follow(unsigned char manual)
{
    char *s,*p;
    if (depth==5) { notice="Back list full"; return; }
    file.row=top;
    history[depth]=file;
    if (manual) {
        strcpy(file.name,"viewer.hlp");
        file.drive=255;
    } else {
        cache_row(top+selected,0);
        s=strstr(line,"](");
        if (!s) return;
        s+=2;
        p=strchr(s,')');
        if (!p || p==s || p-s>12) { notice="Invalid link"; return; }
        memcpy(file.name,s,p-s);
        file.name[p-s]=0;
        strcat(file.name,".hlp");
    }
    ++depth;
    if (open_file()) { top=0; hlp=1; }
    else {
        file=history[--depth];
        if (!open_file()) failed=ended=1;
        notice="Cannot open link";
    }
}

static unsigned char menu(void)
{
    static const unsigned char def[]=
        "\x04\x00\x01" "Exit          Ctrl+W\0"
        "\x07\x02" "Find          Ctrl+F\0Find next     Ctrl+G\0"
        "\x10\x09" "Beginning         F2\0End               F4\0\0"
        "Page up       Ctrl+U\0Page down     Ctrl+D\0\0"
        "Line          Ctrl+L\0Index (HLP)       F6\0Back          Left\0"
        "\x18\x02" "Help\0About\0";
    static const unsigned char plain[]=
        "\x04\x00\x01" "Exit          Ctrl+W\0"
        "\x07\x02" "Find          Ctrl+F\0Find next     Ctrl+G\0"
        "\x10\x07" "Beginning         F2\0End               F4\0\0"
        "Page up       Ctrl+U\0Page down     Ctrl+D\0\0Line          Ctrl+L\0"
        "\x18\x02" "Help\0About\0";
    static const unsigned char keys[]={0,23,6,7,CH_F2,CH_F4,0,21,4,0,12,CH_F6,BACK,0x84,1};
    R.y=1;
    R.style=26;
    if (hlp) tui_menu(def,sizeof(def),0);
    else {
        tui_menu(plain,sizeof(plain),0);
        if (R.result>10) R.result+=2;
    }
    return keys[R.result];
}

static unsigned char start(void)
{
    Path path;
    char args[128],*p=args,*word;
    unsigned char fallback,drive=R.y;
    mode=R.style;
    hlp=mode!=0;
    strcpy(args,DATA);
    if (mode==4) {
        strcpy(file.name,"basic.hlp");
        file.drive=255;
        args[16]=0;
        strcpy(query,args);
    } else if (mode==3) {
        word=dos_next_word(&p);
        if (!*word) { strcpy(file.name,"cmd-os.hlp"); file.drive=255; }
        else {
            fallback=!strpbrk(word,":/");
            if (!dos_path(word,drive,0,&path)) return 0;
            strcpy(file.name,path.name);
            file.drive=path.device;
            if (!strrchr(file.name,'.')) {
                if (strlen(file.name)>12) return 0;
                strcat(file.name,".hlp");
            }
            p+=strspn(p," ");
            if (strlen(p)>40) return 0;
            strcpy(query,p);
            if (open_file()) return 1;
            if (!fallback) return 0;
            file.drive=255;
        }
    } else {
        if (strlen(args)>16) return 0;
        strcpy(file.name,args);
        file.drive=mode==2 ? 255 : drive;
    }
    return open_file();
}

int main(void)
{
    unsigned char k,j;
    unsigned value;
    krnl_tui_clear();
    reading();
    if (!start()) {
        print(0,24,79,BAR," Cannot open SEQ file. Check the drive and filename. Press any key.");
        cgetc();
        R.result=0;
        return 1;
    }
    selected=255;
    match=LAST;
    if (*query) topic();
    for (;;) {
        show();
        k=cgetc();
        if (k==CH_F7) {
            k=menu();
            if (!k) continue;
        }
        if (k==CH_ESC || k==23 || (k==CH_ENTER && selected==255 && ended && end-top<=HEIGHT)) break;
        if (hlp && (k==9 || k==0x18)) {
            j=selected==255 ? (k==9 ? HEIGHT-1 : 0) : selected;
            do {
                j=(j+(k==9 ? 1 : HEIGHT-1))%HEIGHT;
                if (top+j>=top && top+j<end) {
                    cache_row(top+j,0);
                    if (link(line)) { selected=j; break; }
                }
            } while (j!=(selected==255 ? (k==9 ? HEIGHT-1 : 0) : selected));
            continue;
        }
        match=LAST;
        if (k==CH_ENTER && selected!=255) follow(0);
        else if (k==CH_F2 || k==CH_HOME) top=0;
        else if (k==CH_F4) top=LAST;
        else if (k==CH_CURS_UP && top) --top;
        else if (k==CH_CURS_DOWN && end>top+1) ++top;
        else if (k==21) top=top>=HEIGHT ? top-HEIGHT : 0;
        else if (k==4 || k==' ' || k==CH_ENTER) {
            if (end-top>HEIGHT) top+=HEIGHT;
            else if (!ended && end< LAST && seek_row(end)) top=end-1;
        } else if (k==12 && prompt("Line number")) {
            if (strlen(text)>5 || text[strspn(text,"0123456789")] ||
                (strlen(text)==5 && strcmp(text,"65535")>0) || !(value=atoi(text)))
                notice="Use a row from 1 to 65535";
            else top=value-1;
        } else if (k==6 && prompt("Find")) {
            strcpy(query,text);
            find(top);
        } else if (k==7 && *query) find(top+1);
        else if (k==CH_F6 && hlp) index_page();
        else if (k==BACK && depth) {
            file=history[--depth];
            hlp=depth || mode;
            top=file.row;
            if (!open_file()) {
                print(0,24,79,BAR," Cannot reopen file. Press a key.");
                cgetc();
                failed=1;
                break;
            }
        } else if (k==0x84) follow(1);
        else if (k==1) {
            krnl_tui_box(10,8,60,7," Viewer - Command-OS"," Press any key");
            print(12,11,55,GOLD,"Made by Crazy Retro Boy");
            cgetc();
        }
        selected=255;
    }
    close_file();
    R.result=!failed;
    return failed;
}
