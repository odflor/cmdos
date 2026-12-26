#include <cbm.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>
#include "../lib/tui.h"
#include "../kernel/filename.h"
#include "basic-code.h"

#define R KRNL_REQUEST
#define DATA ((char*)R.data)
#define ROWS 17
#define MAX_ITEMS 1024
#define INK COLOR_CYAN
#define GOLD COLOR_YELLOW
#define BAR (COLOR_CYAN | 128)
#define HOT (COLOR_YELLOW | 128)

typedef struct {
    char name[17];
    unsigned char type, image;
    unsigned size;
} Entry;

/* Files grow from the bottom of the array, directories from the top. */
static Entry entries[MAX_ITEMS];
static unsigned files, folders;
static struct {
    unsigned file, folder;
    unsigned char drive, tree, depth;
    char path[7][17];
} pos;
static char line[81], number[8], input[17];
static const char* status;
static unsigned char failed, disk_image;

static unsigned char call(unsigned char op)
{
    R.operation = op;
    ((void (*)(void))0x0e00)();
    return R.result;
}

static void paint(unsigned char x, unsigned char y, unsigned char w,
                  unsigned char style, const char* s)
{
    krnl_tui_text_span(x,y,w,style,(const unsigned char*)s);
}

static char letter(unsigned char dev)
{
    return dev ? 'A' + dev - 8 : 'M';
}

static unsigned char key(void)
{
    return tui_application_key();
}

static unsigned char next(unsigned char dev)
{
    R.y = dev;
    return call(KRNL_NEXT_DRIVE);
}

static Entry* folder(unsigned index)
{
    return &entries[MAX_ITEMS-1-index];
}

static Entry* selected(void)
{
    if (pos.tree) return folders ? folder(pos.folder) : 0;
    return files ? &entries[pos.file] : 0;
}

static const char* kind(unsigned char t)
{
    switch (t) {
        case CBM_T_PRG: return "PRG";
        case CBM_T_SEQ: return "SEQ";
        case CBM_T_USR: return "USR";
        case CBM_T_REL: return "REL";
        case CBM_T_DIR: return "DIR";
    }
    return "---";
}

static void scan(void)
{
    unsigned char rc;
    Entry* e;
    paint(0,23,80,GOLD," Reading directory...");
    files = folders = 0;
    disk_image = 0;
    if (pos.drive) {
        R.y = pos.drive;
        call(KRNL_CD_SUFFIX);
        disk_image = R.x;
    }
    R.y = pos.drive;
    failed = call(KRNL_DIR_OPEN);
    if (!failed) {
        while (!(rc = call(KRNL_DIR_NEXT))) {
            if (R.style == CBM_T_HEADER || !DATA[0]) continue;
            if ((!pos.drive || disk_image) && R.style == CBM_T_DIR) continue;
            if (files+folders == MAX_ITEMS) {
                status = " First 1024 entries shown";
                break;
            }
            e = R.style == CBM_T_DIR ? folder(folders++) : &entries[files++];
            strcpy(e->name,DATA);
            e->type = R.style;
            e->image = R.x == '@';
            e->size = R.data[17] | ((unsigned)R.data[18]<<8);
        }
        call(KRNL_DIR_CLOSE);
        failed = rc && rc != KRNL_DIR_END;
    }
    if (failed) status = " Directory read error. F1 Drive   R Retry";
    if (pos.folder >= folders) pos.folder = folders ? folders-1 : 0;
    if (pos.file >= files) pos.file = files ? files-1 : 0;
    if (!files && folders) pos.tree = 1;
    if (!folders) pos.tree = 0;
}

static void frame(void)
{
    krnl_tui_clear();
    paint(0,0,80,BAR," CMD-OS    NAVI                                      File Manager     F7 Menu");
    krnl_tui_box(0,1,30,21,!pos.drive ? "Expanded Memory" : disk_image ? "Mounted image" : pos.tree ? "Folders  *" : "Folders","");
    krnl_tui_box(30,1,50,21,pos.tree ? "Files" : "Files  *","");
    paint(32,3,46,INK,pos.drive ? "Name                    Type       Blocks" :
                                   "Name                    Type        Bytes");
}

static void draw(void)
{
    unsigned i, start;
    unsigned char y, style;
    Entry* e;
    strcpy(line," A:  ");
    line[1] = letter(pos.drive);
    strcat(line,!pos.drive ? "Single directory" : disk_image ? "Disk contents" : pos.depth ? "Folder tree" : "Current folder");
    paint(1,3,28,INK,line);
    if (!pos.drive) {
        paint(1,5,28,GOLD," Files and sessions");
    } else if (disk_image) {
        paint(1,5,28,GOLD," Left  Leave image");
    } else {
        for (y=0;y<pos.depth;++y) {
            memset(line,' ',y);
            strcpy(line+y,"+- ");
            strcat(line,pos.path[y]);
            paint(1,4+y,28,INK,line);
        }
        start = pos.folder / (ROWS-pos.depth) * (ROWS-pos.depth);
        for (y=pos.depth;y<ROWS;++y) {
            i = start+y-pos.depth;
            line[0]=0;
            if (i<folders) {
                memset(line,' ',pos.depth);
                strcpy(line+pos.depth,"+- ");
                strcat(line,folder(i)->name);
            }
            paint(1,4+y,28,i<folders && i==pos.folder && pos.tree ? HOT : GOLD,line);
        }
    }
    start = pos.file / ROWS * ROWS;
    for (y=0;y<ROWS;++y) {
        i = start+y;
        style = i<files && i==pos.file && !pos.tree ? HOT : INK;
        memset(line,' ',46);
        line[46]=0;
        if (i<files) {
            e=&entries[i];
            memcpy(line,e->name,strlen(e->name));
            memcpy(line+24,e->image ? "IMG" : kind(e->type),3);
            utoa(e->size,number,10);
            memcpy(line+41-strlen(number),number,strlen(number));
        }
        paint(32,4+y,46,style,line);
    }
    if (!files) paint(32,4,46,INK,failed ? "Unavailable" : "(No files)");
    strcpy(line," ");
    strcat(line,utoa(folders,number,10));
    strcat(line," folders   ");
    strcat(line,utoa(files,number,10));
    strcat(line," files    Tab Switch pane   Left Parent   Enter Open   Esc Exit");
    if (!pos.drive) {
        strcpy(line," M:  ");
        strcat(line,utoa(files,number,10));
        strcat(line," files    Up/Down Select    Enter Open    Esc Exit");
    } else if (disk_image) {
        strcpy(line," Disk image    Up/Down Select    Enter Open    Esc Exit");
    }
    paint(0,22,80,INK,line);
    paint(0,23,80,GOLD,status ? status : " Up/Down Select    Ctrl+U/D Page    R Refresh");
    if (!pos.drive || disk_image) paint(0,24,79,BAR," F1 Drive    F3 View    F4 Edit    F5 Copy    F6 Delete    F7 Menu");
    else paint(0,24,79,BAR," F1 Drive   F2 New folder   F3 View   F4 Edit   F5 Copy   F6 Delete   F7 Menu");
}

static unsigned char valid(const char* name)
{
    return krnl_valid_filename(name) && !strchr(name,'/') &&
        strcmp(name,".") && strcmp(name,"..");
}

static unsigned char prompt(unsigned char* dest)
{
    unsigned char n,k;
    for (;;) {
        krnl_tui_box(14,8,52,8,dest ? "Copy to" : "New folder",
            dest ? " F1 Drive    Enter Copy    Esc Cancel" : " Enter Create    Esc Cancel");
        strcpy(line," A: ");
        line[1]=letter(dest ? *dest : pos.drive);
        strcat(line,input);
        paint(16,11,47,INK,line);
        n=strlen(input);
        gotoxy(20+n,11);
        k=call(KRNL_KEY_CURSOR);
        if (!k || k==CH_ESC) return 0;
        if (k==CH_F1 && dest) *dest=next(*dest);
        else if (k==CH_ENTER) {
            if (valid(input)) return 1;
            paint(16,12,47,GOLD,"Invalid name");
            key();
        } else if (k==CH_DEL && n) input[n-1]=0;
        else if (n<16 && ((k>=32 && k<128) || k>=160)) {
            input[n]=k;
            input[n+1]=0;
        }
    }
}

static unsigned char command(const char* prefix,const char* name)
{
    unsigned char rc;
    strcpy(DATA,prefix);
    strcat(DATA,name);
    R.device=pos.drive;
    rc=call(KRNL_DISK_COMMAND);
    if (!rc || (rc==1 && *prefix=='s')) return 1;
    status=" Drive rejected command. Check disk, directory and write protection.";
    return 0;
}

static void navigate(Entry* e)
{
    unsigned char i;
    if (!pos.drive) return;
    if (e) {
        if (!command("cd:",e->name)) return;
        if (pos.depth==7) {
            for (i=1;i<7;++i) strcpy(pos.path[i-1],pos.path[i]);
            --pos.depth;
        }
        strcpy(pos.path[pos.depth++],e->name);
    } else {
        if (!command("cd:","\x5f")) return;
        if (pos.depth) --pos.depth;
    }
    pos.file=pos.folder=0;
    pos.tree=0;
    scan();
}

static void copy_file(Entry* e)
{
    unsigned char dest=pos.drive;
    strcpy(input,e->name);
    if (!prompt(&dest)) return;
    if (dest==pos.drive && !strcmp(input,e->name)) {
        status=" Choose a different name or drive.";
        return;
    }
    paint(0,23,80,GOLD," Copying...");
    R.x=pos.drive;
    R.y=dest;
    strcpy(DATA,e->name);
    strcpy(DATA+KRNL_COPY_DESTINATION,input);
    switch (call(KRNL_COPY)) {
        case KRNL_COPY_OK: status=" File copied."; break;
        case KRNL_COPY_DEST: status=" Cannot create destination. Check name and free space."; break;
        case KRNL_COPY_PARTIAL: status=" Copy incomplete. Check destination."; break;
        default: status=" Copy failed. Check file type and drives.";
    }
    scan();
}

static void remove_item(Entry* e)
{
    unsigned char dir=e->type==CBM_T_DIR;
    krnl_tui_box(14,8,52,7,dir ? "Remove empty folder?" : "Delete file?",
                 " Y Confirm    Any other key cancels");
    paint(16,11,47,INK,e->name);
    if (key()!='y') return;
    if (command(dir ? "rd:" : "s0:",e->name)) {
        status=" Removed.";
        scan();
    }
}

static void view(Entry* e)
{
    unsigned char buf[128],h,n,i,ch,k,x=0,y=2,cr=0;
    R.y=pos.drive;
    R.style=CBM_T_SEQ;
    strcpy(DATA,e->name);
    call(KRNL_DISK_READ_OPEN);
    h=R.x;
    if (!h) { status=" Cannot open SEQ file."; return; }
    krnl_tui_clear();
    paint(0,0,80,BAR,e->name);
    paint(0,24,79,BAR," SEQ Viewer    Space Next page    Esc Close");
    do {
        R.x=h;
        R.count=128;
        n=call(KRNL_DISK_READ);
        if (n>128) { status=" Read error."; goto close; }
        memcpy(buf,DATA,n);
        for (i=0;i<n;++i) {
            ch=buf[i];
            if (ch==10 && cr) {cr=0; continue;}
            cr=ch==13;
            if (y==23) {
                do k=key(); while(k && k!=CH_ESC && k!=' ' && k!=CH_ENTER);
                if (!k || k==CH_ESC) goto close;
                for (y=2;y<23;++y) paint(0,y,80,INK,"");
                y=2;
            }
            if (cr || ch==10) {x=0;++y;}
            else {
                cputcxy(x,y,(ch<32 || (ch>=128 && ch<160)) ? ' ' : ch);
                if (++x==80) {x=0;++y;}
            }
        }
    } while(n==128);
    paint(0,24,79,BAR," End of file    Press any key to close");
    key();
close:
    R.x=h;
    R.count=0;
    call(KRNL_DISK_CLOSE);
}

enum { AS_CANCEL, AS_CMDP, AS_BASIC, AS_C64, AS_C128, AS_EDIT, AS_SOURCE, AS_PLAY };

static unsigned char run_as(Entry* e)
{
    static const char* const items[]={" CMDP"," BASIC"," C64"," C128"};
    unsigned char h,n,i,k,s=0,known;
    if (e->type!=CBM_T_PRG) {
        status=" Select a PRG to run.";
        return AS_CANCEL;
    }
    R.y=pos.drive;
    R.style=CBM_T_PRG;
    strcpy(DATA,e->name);
    call(KRNL_DISK_READ_OPEN);
    h=R.x;
    if (!h) { status=" Cannot open PRG."; return AS_CANCEL; }
    R.x=h;
    R.count=16;
    n=call(KRNL_DISK_READ);
    known=(n==16 && !memcmp(DATA,"\x43\x4d\x44\x50\x01",5)) ||
          (n>=BASIC_HEADER_SIZE && !memcmp(DATA,BASIC_HEADER,BASIC_HEADER_SIZE));
    R.x=h;
    R.count=0;
    if (call(KRNL_DISK_CLOSE) || n>16) {
        status=" Cannot read PRG.";
        return AS_CANCEL;
    }
    /* The kernel dispatches both recognized headers, including p-code. */
    if (known) return AS_CMDP;
    krnl_tui_box(25,7,30,10,"Run as"," Up/Down   Enter   Esc");
    paint(27,9,26,GOLD,e->name);
    for (;;) {
        for (i=0;i<4;++i) paint(27,11+i,26,i==s ? HOT : GOLD,items[i]);
        k=key();
        if (!k || k==CH_ESC) return AS_CANCEL;
        if (k==CH_ENTER) return AS_CMDP+s;
        if (k==CH_CURS_DOWN) s=(s+1)&3;
        if (k==CH_CURS_UP) s=(s+3)&3;
    }
}

/* The kernel reloads NAVI after the child releases Bank 1. */
static unsigned char launch(Entry* e,unsigned char mode)
{
    static const char* const tools[]={"basrun.cmd","run64.cmd","run128.cmd","edit.cmd","basic.cmd","play.cmd"};
    char* arg=DATA+KRNL_SHELL_ARGUMENT_OFFSET;
    const char* ext=strrchr(e->name,'.');
    if (!mode) {
        if (ext && !stricmp(ext,".mus") && (e->type==CBM_T_SEQ || e->type==CBM_T_PRG))
            mode=AS_PLAY;
        else if (e->type==CBM_T_SEQ)
            mode=ext && !stricmp(ext,".bas") ? AS_SOURCE : AS_EDIT;
        else mode=run_as(e);
    }
    if (!mode) return 0;
    if (mode==AS_CMDP && !stricmp(e->name,"navi.cmd")) {
        status=" NAVI is already running.";
        return 0;
    }
    if (!pos.drive && (mode==AS_C64 || mode==AS_C128)) {
        status=" Native programs require an IEC drive.";
        return 0;
    }
    memset(DATA,0,128);
    memcpy(DATA,&pos,sizeof(pos));
    call(KRNL_CHAIN_SAVE);
    *arg=0;
    if (mode==AS_CMDP) {
        R.y=pos.drive;
        R.style=KRNL_RUN_EXPLICIT|KRNL_RUN_EXACT;
        strcpy(DATA,e->name);
    } else {
        R.y=SYSTEM_DEVICE;
        R.style=KRNL_RUN_SYSTEM;
        strcpy(DATA,tools[mode-AS_BASIC]);
        if (mode==AS_BASIC) { strcpy(arg,"/exact "); arg+=7; }
        strcpy(arg,"A:\"");
        arg[0]=letter(pos.drive);
        strcat(arg,e->name);
        strcat(arg,"\"");
    }
    call(KRNL_CHAIN);
    return 1;
}

static unsigned char menu(void)
{
    static const char* const items[]={
        " Open / Run             Enter"," Change drive              F1",
        " New folder                F2"," View SEQ                  F3",
        " Edit SEQ                  F4"," Copy file                 F5",
        " Delete file or folder     F6"," Parent                  Left",
        " Refresh                    R"," Exit                     Esc"
    };
    static const unsigned char keys[]={CH_ENTER,CH_F1,CH_F2,CH_F3,CH_F4,CH_F5,CH_F6,
                                       CH_CURS_LEFT,'r',CH_ESC};
    unsigned char i,k,s=0,item;
    unsigned char rows[10],count=0;
    for (i=0;i<10;++i) {
        if (i==2 && (!pos.drive || disk_image)) continue;
        if (i==7 && !pos.drive) continue;
        rows[count++]=i;
    }
    krnl_tui_box(1,1,34,count+5,"NAVI"," Up/Down   Enter   Esc");
    for (;;) {
        for(i=0;i<count;++i) {
            item=rows[i];
            paint(2,4+i,32,i==s ? HOT : GOLD,
                  (!pos.drive || disk_image) && item==6 ? " Delete file               F6" :
                  disk_image && item==7 ? " Leave image             Left" : items[item]);
        }
        k=key();
        if (!k || k==CH_ESC) return 0;
        if (k==CH_ENTER) return keys[rows[s]];
        if (k==CH_CURS_DOWN) s=s+1==count ? 0 : s+1;
        if (k==CH_CURS_UP) s=s ? s-1 : count-1;
    }
}

int main(void)
{
    unsigned char k,step;
    unsigned *index,total;
    Entry* e;
    krnl_tui_clear();
    call(KRNL_ARGS);
    pos.drive=R.y;
    if (!strcmp(DATA,"@resume")) {
        if (!call(KRNL_CHAIN_RESTORE)) return 1;
        if (R.x) status=" Program returned an error.";
        memcpy(&pos,DATA,sizeof(pos));
        for (k=0;k<7;++k) pos.path[k][16]=0;
        if (pos.depth>7 || (pos.drive && (pos.drive<8 || pos.drive>11))) return 1;
    } else if (*DATA) {
        R.style=KRNL_PATH_EMPTY;
        if (!call(KRNL_PATH) || *DATA) {
            cputs("Usage: NAVI [drive:.] or NAVI [drive:]folder/\r\n");
            return 1;
        }
        pos.drive=R.y;
    }
    scan();
    frame();
    for (;;) {
        draw();
        k=key();
        status=0;
        if (k==CH_F7) k=menu();
        if (k==CH_ESC) return 0;
        index=pos.tree ? &pos.folder : &pos.file;
        total=pos.tree ? folders : files;
        e=selected();
        step=(k==21 || k==4) ? ROWS-(pos.tree ? pos.depth : 0) : 1;
        if (k==CH_CURS_UP || k==21) {
            *index=*index>step ? *index-step : 0;
            continue;
        }
        if (k==CH_CURS_DOWN || k==4) {
            if (total) *index=*index+step<total ? *index+step : total-1;
            continue;
        }
        if (k==CH_F1) {
            pos.drive=next(pos.drive);
            pos.tree=pos.depth=0;
            pos.folder=pos.file=0;
            scan();
        } else if (k==9 || k==CH_CURS_RIGHT) {
            if (folders && files) pos.tree=!pos.tree;
        } else if (k==CH_CURS_LEFT) navigate(0);
        else if (k=='r' || !k) scan();
        else if (k==CH_F2) {
            input[0]=0;
            if (disk_image) status=" Disk images have no folders. Left leaves the image.";
            else if (!pos.drive) status=" M: has no folders.";
            else if (prompt(0) && command("md:",input)) scan();
        } else if (!e || failed) status=" Select an item first.";
        else if (!valid(e->name)) status=" Unsupported name.";
        else if (k==CH_F6) remove_item(e);
        else if (k==CH_ENTER && (pos.tree || e->image)) navigate(e);
        else if (pos.tree) status=" Enter opens a folder. F6 removes an empty folder.";
        else if (k==CH_F5) copy_file(e);
        else if (k==CH_F3 && e->type==CBM_T_SEQ) view(e);
        else if (k==CH_F4 && e->type==CBM_T_SEQ) {
            if (launch(e,AS_EDIT)) return 0;
        } else if (k==CH_ENTER) {
            if (launch(e,0)) return 0;
        } else status=" Select a SEQ file to view or edit.";
        frame();
    }
}
