/* Private NAVI overlay. No IEC handles are open while accessing UCI.
 * UCI names are ASCII byte strings; convert only the VDC display copy.
 * Protocol: 1541u-documentation.readthedocs.io/en/master/uci/ */
#include <stdlib.h>
#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "../kernel/cmdosk-abi.h"

typedef unsigned char byte;
#define R KRNL_REQUEST
#define IO(a) (*(volatile byte*)(a))
#define STATE IO(0xdf1c)
#define COMMAND IO(0xdf1d)
#define REPLY IO(0xdf1e)
#define STATUS IO(0xdf1f)
#define ROWS 13
#define MAXFILES 512
#define YELLOW COLOR_YELLOW
#define REV (YELLOW|128)
static char reply[897], error[76], path[897], line[80], search[41];
static unsigned length, used, count, selected;
static byte more, drive, available, truncated, typed, switching;
/* GET_DRVINFO exposes IEC addresses and power, not mounted filenames.
 * Only report operations confirmed during this visit. */
static char last_action[4][73];
static char* files[MAXFILES];
static char names[26000];

static void service(byte op)
{
    R.operation=op;
    ((void (*)(void))0x0e00)();
}
static byte key(void)
{
    service(KRNL_SHELL_KEY);
    if (R.count) {
        if (R.count==2) {
            R.x=KRNL_SHELL_SESSIONS;
            service(KRNL_SHELL_ACTION);
            switching=1;
        }
        return CH_ESC;
    }
    return R.result;
}
static void draw(byte x,byte y,byte width,byte color,const char* s)
{
    R.x=x; R.y=y; R.count=width; R.style=color;
    strncpy((char*)R.data,s,width);
    service(KRNL_CONSOLE_DRAW);
}
static byte fail(const char* s)
{
    strcpy(error,s);
    return 0;
}
static byte pets(byte c)
{
    if (c>=65 && c<=90) return c+128;
    if (c>=97 && c<=122) return c-32;
    return c<32 || c>126 ? '?' : c;
}
static void display(char* dest,const char* s,byte n)
{
    while (*s && n--) *dest++=pets(*s++);
    *dest=0;
}

/* The 8502 has IRQs masked in Bank 1. Bound polling by iterations,
 * including FIFO drains, rather than relying on the jiffy clock. */
static byte timeout(void)
{
    STATE=12; /* abort our transfer and clear protocol error */
    return fail(" UCI timeout. Check cartridge.");
}
static byte idle(void)
{
    unsigned n=0;
    do { if (!(STATE&0x3f)) return 1; } while (--n);
    return fail(" UCI busy. Try again.");
}
static byte packet(void)
{
    unsigned n=0;
    byte state,c,i=0,retries=8;
    do {
        state=STATE;
        if ((state&0x20) && !(state&3)) break;
    } while (--n || --retries);
    if (!(state&0x20) || (state&3)) return timeout();
    more=state&0x10;
    length=0;
    while (STATE&128) {
        if (length>=896) return timeout();
        reply[length++]=REPLY;
    }
    reply[length]=0;
    n=256;
    while (STATE&64) {
        if (!n--) return timeout();
        c=STATUS;
        if (i<sizeof(error)-1) error[i++]=pets(c);
    }
    error[i]=0;
    STATE=2;
    if (i && (error[0]!='0' || error[1]!='0')) {
        if (more) STATE=4;
        return 0;
    }
    if (!i && !more) return fail(" Missing UCI status.");
    error[0]=0;
    return 1;
}
static byte send(byte cmd,const char* name)
{
    if ((COMMAND&127)!=0x49) return fail(" Enable Command Interface.");
    if (!idle()) return 0;
    if (name && strlen(name)>893) return fail(" Name too long.");
    COMMAND=cmd==0x29 ? 4 : 1;
    COMMAND=cmd;
    if (cmd==0x29) COMMAND=1; /* effective IEC addresses */
    if (cmd==0x23 || cmd==0x24) COMMAND=drive;
    if (name) while (*name) COMMAND=*name++;
    STATE=1;
    return packet();
}

static byte drives(void)
{
    byte i,id,bit,seen=0;
    byte* p=(byte*)reply+1;
    available=0;
    if (!send(0x29,0)) return 0;
    if (!length || length<1+3*(unsigned)(byte)reply[0])
        return fail(" Invalid drive information.");
    for (i=0;i<(byte)reply[0];++i,p+=3) {
        id=p[1];
        if (p[2]!=1 || id<8 || id>11) continue;
        bit=1u<<(id-8);
        if ((seen&bit) || p[0]>2) available&=~bit;
        else available|=bit;
        seen|=bit;
    }
    return available || fail(" No active Ultimate drive on IEC 8-11.");
}
static byte enabled(void)
{
    return available & (1u<<(drive-8));
}
static void next_drive(void)
{
    if (available) do { drive=drive==11 ? 8 : drive+1; } while (!enabled());
}
static byte lower(byte c)
{
    return c>=65 && c<=90 ? c+32 : c;
}
static byte image(const char* s)
{
    unsigned n=strlen(s);
    byte c;
    if (n<5 || s[n-4]!='.') return 0;
    s+=n-3;
    c=lower(*s);
    return ((c==100 || c==103) && ((s[1]=='6' && s[2]=='4') ||
            (s[1]=='7' && s[2]=='1'))) ||
           (c==100 && s[1]=='8' && s[2]=='1');
}
static void read_dir(void)
{
    byte attr;
    char* s=reply+1;
    path[0]=0;
    count=used=selected=typed=truncated=0;
    if (!send(0x12,0)) return;
    strcpy(path,reply);
    if (!send(0x13,0)) {
        if (error[0]=='0' && error[1]=='1') error[0]=0;
        return;
    }
    if (!send(0x14,0)) return;
    for (;;) {
        attr=reply[0];
        if (length>1 && !(attr&8) && strlen(s)==length-1 &&
            strcmp(s,".") && strcmp(s,"..") && ((attr&16) || image(s))) {
            if (count==MAXFILES || used+length+1>sizeof(names)) truncated=1;
            else {
                files[count++]=names+used;
                memcpy(names+used,reply,length+1);
                used+=length+1;
            }
        }
        if (!more) break;
        if (!packet()) { count=0; break; }
    }
}
static void row(unsigned i)
{
    char* p;
    line[0]=0;
    if (i<count) {
        p=files[i];
        strcpy(line,(*p&16) ? " DIR  " : "      ");
        display(line+6,p+1,66);
    }
    draw(4,6+i%ROWS,72,i==selected && i<count ? REV : YELLOW,line);
}
static void info(void)
{
    byte i;
    char* end;
    strcpy(line," Target A:   IEC ");
    line[8]='A'+drive-8;
    utoa(drive,line+17,10);
    strcat(line,"     Available:");
    end=line+strlen(line);
    for (i=0;i<4;++i) if (available & (1u<<i)) {
        *end++=' ';
        *end++='A'+i;
        *end++=':';
    }
    *end=0;
    draw(4,3,72,YELLOW,line);
    draw(4,5,72,YELLOW,last_action[drive-8]);
    if (typed && !error[0]) {
        strcpy(line," Find: ");
        strcpy(line+7,search);
    } else strcpy(line,error[0] ? error : truncated ? " List full. Some entries omitted." :
                  !count ? " Empty directory" : " Type to find an image or folder.");
    draw(4,19,72,YELLOW,line);
}
static void page(void)
{
    unsigned start=selected/ROWS*ROWS;
    byte i;
    for (i=0;i<ROWS;++i) row(start+i);
}
static void window(void)
{
    byte i;
    memset(line,CH_HLINE,74);
    line[74]=0;
    for (i=1;i<=22;++i) {
        byte edge=i==1 || i==22;
        draw(3,i,74,YELLOW,edge ? line : "");
        draw(2,i,1,YELLOW,i==1 ? "\xb0" : i==22 ? "\xad" : "\xdd");
        draw(77,i,1,YELLOW,i==1 ? "\xae" : i==22 ? "\xbd" : "\xdd");
    }
    draw(3,2,74,REV," 1541 Ultimate II+");
    draw(3,21,74,YELLOW," F1 Drive  Enter Open/Mount  F3 Eject  Left Parent  Esc Close");
}
static void location(const char* s,byte color)
{
    unsigned n=strlen(s);
    display(line,s+(n>71 ? n-71 : 0),71);
    draw(4,4,72,color,line);
}
static void refresh(void)
{
    read_dir();
    location(path,YELLOW);
    page();
}
static void act(byte eject)
{
    char* name=eject ? 0 : files[selected]+1;
    byte k;
    typed=0;
    if (name) {
        location(name,REV);
    }
    strcpy(line,eject ? " Eject A:?" : " Mount on A:?");
    line[eject ? 7 : 10]='A'+drive-8;
    if (drive==SYSTEM_DEVICE) strcat(line," System disk! Restore before leaving NAVI.");
    strcat(line," Y/N");
    draw(4,19,72,REV,line);
    draw(3,21,74,YELLOW," Y Confirm   N / Esc Cancel");
    k=key();
    draw(3,21,74,YELLOW," F1 Drive  Enter Open/Mount  F3 Eject  Left Parent  Esc Close");
    location(path,YELLOW);
    if (k!='y' && k!='Y') return;
    if (!drives()) return;
    if (!enabled()) {
        last_action[drive-8][0]=0;
        next_drive();
        fail(" Drive changed. Operation cancelled.");
        return;
    }
    if (send(eject ? 0x24 : 0x23,name)) {
        char* note=last_action[drive-8];
        if (eject) strcpy(note," Last action: disk ejected");
        else {
            strcpy(note," Last mount: ");
            display(note+13,name,59);
        }
        fail(eject ? " Disk ejected." : " Image mounted.");
    }
}
static void find(void)
{
    unsigned i;
    byte j;
    for (i=0;i<count;++i) {
        for (j=0;j<typed;++j)
            if (lower(files[i][1+j])!=lower(search[j]&127)) break;
        if (j==typed) { selected=i; return; }
    }
}
int main(void)
{
    byte k;
    unsigned old;
    drive=8;
    window();
    if (!drives()) {
        draw(4,4,72,YELLOW,error);
        draw(3,21,74,YELLOW," Esc Close");
        while (key()!=CH_ESC) {}
        return switching ? 254 : 0;
    }
    if (!enabled()) next_drive();
    refresh();
    for (;;) {
        if (switching) break;
        info();
        k=key();
        old=selected;
        error[0]=0;
        if (k==CH_ESC) {
            if (!typed) break;
            typed=0;
        } else if (k==CH_F1) next_drive();
        else if (k==CH_F3) act(1);
        else if (k==CH_CURS_LEFT) {
            if (send(0x11,"..")) refresh();
        } else if (k==CH_ENTER && count) {
            if (*files[selected]&16) {
                if (send(0x11,files[selected]+1)) refresh();
            } else act(0);
        } else if (k==CH_CURS_UP && selected) { --selected; typed=0; }
        else if (k==CH_CURS_DOWN && selected+1<count) { ++selected; typed=0; }
        else if (k==CH_DEL && typed) { search[--typed]=0; find(); }
        else if (((k>=32 && k<127) || (k>=193 && k<=218)) && typed<40) {
            search[typed++]=k;
            search[typed]=0;
            find();
        }
        if (old!=selected) {
            if (old/ROWS!=selected/ROWS) page();
            else { row(old); row(selected); }
        }
    }
    return switching ? 254 : 0;
}
