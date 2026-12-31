/* Commodore token stream -> editable PETSCII SEQ. No ROM calls or execution. */
#include <string.h>
#include <stdlib.h>
#include "basic-petscii.h"
#include "basic-import.h"

static const char* const tokens[]={
    "end","for","next","data","input#","input","dim","read","let","goto","run","if","restore","gosub","return","rem",
    "stop","on","wait","load","save","verify","def","poke","print#","print","cont","list","clr","cmd","sys","open",
    "close","get","new","tab(","to","fn","spc(","then","not","step","+","-","*","/","^","and",
    "or",">","=","<","sgn","int","abs","usr","fre","pos","sqr","rnd","log","exp","cos","sin",
    "tan","atn","peek","len","str$","val","asc","chr$","left$","right$","mid$","go","rgr","rclr",0,"joy",
    "rdot","dec","hex$","err$","instr","else","resume","trap","tron","troff","sound","vol","auto","pudef","graphic","paint",
    "char","box","circle","gshape","sshape","draw","locate","color","scnclr","scale","help","do","loop","exit","directory","dsave",
    "dload","header","scratch","collect","copy","rename","backup","delete","renumber","key","monitor","using","until","while"
};
static const char* const ce[]={"pot","bump","pen","rsppos","rsprite","rspcolor","xor","rwindow","pointer"};
static const char* const fe[]={
    "bank","filter","play","tempo","movspr","sprite","sprcolor","rreg","envelope","sleep","catalog","dopen","append","dclose",
    "bsave","bload","record","concat","dverify","dclear","sprsav","collision","begin","bend","window","boot","width","sprdef",
    "quit","stash",0,"fetch",0,"swap","off","fast","slow"
};

static char* dst;
static unsigned used;
static unsigned (*reader)(void);
static unsigned char overflow;
unsigned import_size;
unsigned char import_tail;

static void put(unsigned char c)
{
    if (used<IMPORT_LIMIT) dst[used++]=c;
    else overflow=1;
}
static void text(const char* p) { while (*p) put(*p++); }
static void decimal(unsigned value)
{
    char n[6];
    text(utoa(value,n,10));
}
static void special(unsigned char c)
{
    unsigned char i;
    put('[');
    for (i=0;controls[i].name;++i)
        if (controls[i].value==c) { text(controls[i].name); break; }
    if (!controls[i].name) { text("petscii:"); decimal(c); }
    put(']');
}
static unsigned word(void)
{
    unsigned lo=reader(),hi=reader();
    if (lo>255 || hi>255) { overflow=2; return 0; }
    return lo|(hi<<8);
}
static unsigned char alnum(unsigned char c)
{
    return (c>=65 && c<=90) || (c>=97 && c<=122) || (c>=193 && c<=218) ||
           (c>='0' && c<='9') || c=='$' || c=='%';
}

/* A zero dialect selects the conventional load address. The caller may
 * explicitly choose 2 or 7 for relocated programs. Check every link. */
const char* basic_import(unsigned (*read_next)(void),char* buffer,unsigned char dialect)
{
    unsigned addr,link,num,c,ext,prev=0;
    unsigned char quote,data,rem,gap,seen=0;
    const char* name;
    dst=buffer; reader=read_next;
    used=import_size=overflow=import_tail=0;
    addr=word();
    if (!dialect) dialect=addr==0x0801 ? 2 : addr==0x1c01 ? 7 : 0;
    if (!dialect) return "Select BASIC 2 or BASIC 7 for this PRG";
    text(dialect==2 ? "#dialect basic2\r#target c64\r" : "#dialect basic7\r#target c128\r");
    for (;;) {
        link=word();
        if (overflow) return "Truncated BASIC file";
        if (!link) break;
        num=word();
        if (overflow || link<=addr || link-addr<5 || num>63999u || (seen && num<=prev))
            return "Invalid BASIC line or link";
        seen=1; prev=num;
        addr+=4;
        decimal(num); put(' ');
        quote=data=rem=gap=0;
        for (;;) {
            c=reader();
            if (c>255 || addr>=link) return "Truncated or invalid BASIC line";
            ++addr;
            if (!c) break;
            if (overflow) return "Source exceeds EDIT limit (27.5 KiB)";
            if (!rem && !quote && !data && c>=128) {
                ext=0; name=0;
                if (dialect==7 && (c==0xce || c==0xfe)) {
                    ext=reader();
                    if (!ext || ext>255 || ++addr>=link) return "Truncated extended token";
                    if (c==0xce && ext>=2 && ext<=10) name=ce[ext-2];
                    if (c==0xfe && ext>=2 && ext<=38) name=fe[ext-2];
                } else if (c<=(dialect==2 ? 0xcb : 0xfd)) name=tokens[c-128];
                if (!name) {
                    text("[token:"); decimal(c);
                    if (ext) { put(','); decimal(ext); }
                    put(']'); gap=0;
                } else {
                    if (alnum(*name) && alnum(dst[used-1])) put(' ');
                    text(name);
                    rem=c==0x8f; data=c==0x83;
                    gap=!rem && !data && alnum(name[strlen(name)-1]);
                }
            } else {
                if (gap && alnum(c)) put(' ');
                gap=0;
                if (c=='"' && !rem) quote=!quote;
                if (!quote && c==':') data=0;
                if (c=='[' && quote) put('[');
                if (c<32 || c>=127) special(c);
                else put(c);
            }
        }
        if (addr!=link) return "Invalid BASIC line link";
        if (quote) put('"'); /* Commodore permits an implicit end quote. */
        put(13);
        if (overflow) return "Source exceeds EDIT limit (27.5 KiB)";
    }
    if (!seen) return "No tokenized BASIC program found";
    import_tail=reader()<=255;
    import_size=used;
    return 0;
}
