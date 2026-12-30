#include <cbm.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>
#include "../kernel/cmdosk-internal.h"
#include "../locale/locale.h"
#include "../kernel/filename.h"
#include "basic-code.h"

#define R KRNL_REQUEST
#define DATA ((char*)R.data)
#define ROWS 19
#define MAX_ITEMS 1024
#define INK COLOR_CYAN
#define GOLD COLOR_YELLOW
#define BAR (COLOR_CYAN | 128)
#define HOT (COLOR_YELLOW | 128)

typedef struct {
    char name[17];
    unsigned size;
    unsigned char type, image;
} Entry;

/* Files grow from the bottom of the array, directories from the top. */
/* Only the current record needs a stable pointer in Bank 0. The scratch
 * table in Bank 1 is rebuilt after each application or session switch. */
static Entry record;
static Entry* entry(unsigned index)
{
    R.count=sizeof(Entry);
    krnl_bank1_fetch(CMDP_BANK1_START+index*sizeof(Entry));
    memcpy(&record,DATA,sizeof(Entry));
    return &record;
}

static void store_entry(unsigned index)
{
    R.data[19]=R.style;
    R.data[20]=R.x=='@';
    R.count=sizeof(Entry);
    krnl_bank1_store(CMDP_BANK1_START+index*sizeof(Entry));
}
static unsigned files, folders;
typedef struct {
    unsigned file, folder;
    unsigned char drive, tree, depth;
    char path[7][17];
} Position;
typedef char PositionFits[(sizeof(Position)<128) ? 1 : -1];
#define pos (*(Position*)0x0714)
static char line[81], number[8], input[17];
/* DATA survives CMDP calls. Only the visible files get a mark index. */
static char mask[17]="*";
static unsigned char matches(const char* name, unsigned char prefix);
static const char* status;
static unsigned char failed;
unsigned char disk_image, subdir, can_mkdir;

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
    return entry(MAX_ITEMS-1-index);
}

static Entry* selected(void)
{
    if (pos.tree) return folders ? folder(pos.folder) : 0;
    return files ? entry(pos.file) : 0;
}

static const char* kind(unsigned char t)
{
    switch (t) {
        case KRNL_CACHE_TYPE: return "CCH";
        case KRNL_SWAP_TYPE: return "SWP";
        case CBM_T_PRG: return "PRG";
        case CBM_T_SEQ: return "SEQ";
        case CBM_T_USR: return "USR";
        case CBM_T_REL: return "REL";
        case CBM_T_DIR: return "DIR";
    }
    return "---";
}

#define LEVELS 32
typedef struct {
    unsigned offset;
    unsigned char count, cursor;
} Level;
/* Folder traversal always ends with scan(), which resets the marks. */
static union {
    unsigned char bits[MAX_ITEMS/8];
    Level stack[LEVELS];
} scratch;
#define marks scratch.bits
#define levels scratch.stack
static unsigned marked;

static unsigned char is_marked(unsigned i)
{
    return marks[i>>3] & (1u<<(i&7));
}

static void toggle(unsigned i)
{
    if (is_marked(i)) --marked;
    else ++marked;
    marks[i>>3]^=1u<<(i&7);
}

static void clear_marks(void)
{
    marked=0;
    memset(marks,0,sizeof(marks));
}

static void scan(void)
{
    unsigned char rc;
    strcpy(input,mask);
    paint(0,24,79,GOLD," Reading directory...");
    clear_marks();
    files = folders = 0;
    subdir = disk_image = 0;
    if (pos.drive) {
        R.y = pos.drive;
        call(KRNL_CD_SUFFIX);
        disk_image = R.x;
        call(KRNL_CWD);
        subdir = DATA[0] != 0;
    }
    R.y = pos.drive;
    failed = call(KRNL_DIR_OPEN);
    can_mkdir = 0;
    if (!failed) {
        /* Pi1541 browser header: reverse, quote, PI1541 V..., quote, space, PI. */
        can_mkdir = R.count >= 22 && !strnicmp(DATA+2,"pi1541 v",8)
                    && !strnicmp(DATA+20,"pi",2);
        while (!(rc = call(KRNL_DIR_NEXT))) {
            if (!DATA[0]) continue; /* Kernel already excludes headers and image folders. */
            if (R.style!=CBM_T_DIR && strcmp(mask,"*") && !matches(DATA,0)) continue;
            if (files+folders == MAX_ITEMS) {
                status = " First 1024 entries";
                break;
            }
            store_entry(R.style == CBM_T_DIR ? MAX_ITEMS-1-folders++ : files++);
        }
        call(KRNL_DIR_CLOSE);
        failed = rc && rc != KRNL_DIR_END;
    }
    if (failed || !pos.drive || disk_image) can_mkdir = 0;
    else if (subdir || folders) can_mkdir = 1;
    else if (!can_mkdir) {
        /* Query SD2IEC only after closing the directory. G-P returns binary
           type 1 for a native partition. Ignore the ASCII DOS result code. */
        R.device = pos.drive;
        strcpy(DATA,"g-p");
        call(KRNL_IEC_COMMAND);
        can_mkdir = R.data[0]==1 && R.data[1]==0xe2;
    }
    if (failed) status = " Directory read error.";
    if (pos.folder >= folders) pos.folder = folders ? folders-1 : 0;
    if (pos.file >= files) pos.file = files ? files-1 : 0;
    if (!files && folders) pos.tree = 1;
    if (!folders) pos.tree = 0;
}

/* Restore the edges without blanking the directory underneath them. */
static void border(unsigned char x,unsigned char width,const char* title)
{
    textcolor(KRNL_TUI_POPUP);
    cputcxy(x,1,CH_ULCORNER);
    chline(width-2);
    cputc(CH_URCORNER);
    cvlinexy(x,2,21);
    cvlinexy(x+width-1,2,21);
    cputcxy(x,23,CH_LLCORNER);
    chline(width-2);
    cputc(CH_LRCORNER);
    paint(x+1,2,width-2,KRNL_TUI_POPUP|128,title);
}

static void frame(void)
{
    unsigned char y;
    paint(0,0,80,BAR,TXT_NAVI_BAR);
    border(0,30,!pos.drive ? " Expanded Memory" : disk_image ? " Mounted image" :
           pos.tree ? " Folders  *" : " Folders");
    border(30,50,pos.tree ? " Files" : " Files  *");
    for (y=3;y<23;++y) {
        cputcxy(31,y,' ');
        cputcxy(78,y,' ');
    }
    paint(32,3,46,INK,pos.drive ? "  Name                  Type       Blocks" :
                                   "  Name                  Type        Bytes");
}

/* Only repaint the old and new selection unless the visible page changes. */
static void pane(unsigned char tree, unsigned old, unsigned char page)
{
    unsigned i, start;
    unsigned char y, style;
    Entry* e;
    if (tree) {
        start = pos.folder / (ROWS-pos.depth) * (ROWS-pos.depth);
        for (y=pos.depth;y<ROWS;++y) {
            i = start+y-pos.depth;
            if (!page && i!=old && i!=pos.folder) continue;
            line[0]=0;
            if (i<folders) {
                memset(line,' ',pos.depth);
                strcpy(line+pos.depth,"+- ");
                strcat(line,folder(i)->name);
            }
            paint(1,4+y,28,i<folders && i==pos.folder && pos.tree ? HOT : GOLD,line);
        }
        return;
    }
    start = pos.file / ROWS * ROWS;
    for (y=0;y<ROWS;++y) {
        i = start+y;
        if (!page && i!=old && i!=pos.file) continue;
        style = i<files && i==pos.file && !pos.tree ? HOT : INK;
        memset(line,' ',46);
        line[46]=0;
        if (i<files) {
            e=entry(i);
            if (is_marked(i)) line[0]='*';
            memcpy(line+2,e->name,strlen(e->name));
            memcpy(line+24,e->image ? "IMG" : kind(e->type),3);
            ultoa(e->size,number,10);
            memcpy(line+41-strlen(number),number,strlen(number));
        }
        paint(32,4+y,46,style,line);
    }
}

static void footer(void)
{
    strcpy(line," ");
    strcat(line,ultoa(folders,number,10));
    strcat(line," folders   ");
    strcat(line,ultoa(files,number,10));
    strcat(line," files");
    if (marked) {
        strcat(line,"   ");
        strcat(line,ultoa(marked,number,10));
        strcat(line," marked");
    }
    if (strcmp(mask,"*")) {
        strcat(line,"   Filter: ");
        strcat(line,mask);
    }
    paint(0,24,79,status ? GOLD : BAR,status ? status : line);
}

static void draw(void)
{
    unsigned char y;
    strcpy(line," A:  ");
    line[1] = letter(pos.drive);
    strcat(line,!pos.drive ? "Single directory" : disk_image ? "Disk contents" : pos.depth ? "Folder tree" : "Current folder");
    paint(1,3,28,INK,line);
    if (!pos.drive || disk_image) {
        for (y=4;y<23;++y)
            paint(1,y,28,GOLD,y!=5 ? "" : !pos.drive ? " Files and sessions" : " Mounted image");
    } else {
        for (y=0;y<pos.depth;++y) {
            memset(line,' ',y);
            strcpy(line+y,"+- ");
            strcat(line,pos.path[y]);
            paint(1,4+y,28,INK,line);
        }
        pane(1,0,1);
    }
    pane(0,0,1);
    if (!files) paint(32,4,46,INK,failed ? "Unavailable" : "(No files)");
    footer();
}

static unsigned char valid(const char* name)
{
    return krnl_valid_filename(name) && !strchr(name,'/') &&
        strcmp(name,".") && strcmp(name,"..");
}

/* Both fields edit only at the end. Write exactly the changed VDC cell. */
static unsigned char ninput,field_x;
static unsigned char edit_tail(unsigned char k, unsigned char dialog)
{
    unsigned char col=ninput;
    if (k==CH_DEL) {
        if (!col) return 0;
        col=--ninput;
    } else {
        if (col==16 || k<32 || (k>=128 && k<160)) return 0;
        input[ninput++]=k;
    }
    input[ninput]=0;
    if (dialog) paint(field_x+col,11,1,GOLD|128,input+col);
    else paint(7+col,24,1,GOLD,input+col);
    return 1;
}

static unsigned char prompt(unsigned char* dest, unsigned char filter)
{
    unsigned char k;
    krnl_tui_box(14,8,52,8,filter ? "Filter (* ?)" : dest ? "Copy to" : "New folder",
        filter ? " Enter Apply   Empty Clear   Esc Cancel" :
        dest ? " F1 Drive    Enter Copy    Esc Cancel" : " Enter Create    Esc Cancel");
    field_x=dest ? 21 : 17;
    paint(field_x,11,17,GOLD|128,input);
    ninput=strlen(input);
drive:
    if (dest) {
        strcpy(line,"A:");
        line[0]=letter(*dest);
        paint(17,11,2,GOLD|128,line);
    }
    for (;;) {
        gotoxy(field_x+ninput,11);
        k=call(KRNL_KEY_CURSOR);
        if (!k || k==CH_ESC) return 0;
        if (k==CH_F1 && dest) { *dest=next(*dest); goto drive; }
        else if (k==CH_ENTER) {
            if (filter || valid(input)) return 1;
            paint(16,12,47,GOLD,"Invalid name");
            key();
            paint(16,12,47,GOLD,"");
        } else edit_tail(k,1);
    }
}

static unsigned char drive_command(unsigned char drive,const char* prefix,const char* name)
{
    unsigned char rc;
    strcpy(DATA,prefix);
    strcat(DATA,name);
    R.device=drive;
    rc=call(*prefix=='m' ? KRNL_MKDIR : KRNL_DISK_COMMAND);
    if (!rc || (rc==1 && *prefix=='s')) return 1;
    status=" Check disk protection.";
    return 0;
}

#define command(prefix,name) drive_command(pos.drive,prefix,name)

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

static unsigned char transfer(const char* name,unsigned char dest,const char* target)
{
    R.x=pos.drive;
    R.y=dest;
    strcpy(DATA,name);
    strcpy(DATA+KRNL_COPY_DESTINATION,target);
    switch (call(KRNL_COPY)) {
        case KRNL_COPY_OK: return 1;
        case KRNL_COPY_DEST: status=" Check name/free space."; break;
        case KRNL_COPY_PARTIAL: status=" Copy incomplete."; break;
        case KRNL_COPY_TYPE: status=" Unsupported file type."; break;
        default: status=" Copy failed.";
    }
    return 0;
}

static void copy_file(Entry* e)
{
    unsigned char dest=pos.drive;
    strcpy(input,e->name);
    if (!prompt(&dest,0)) return;
    if (dest==pos.drive && !strcmp(input,e->name)) {
        status=" Change name or drive.";
        return;
    }
    paint(0,24,79,GOLD," Copying...");
    if (transfer(e->name,dest,input)) status=" File copied.";
    scan();
}

static unsigned char choose_drive(unsigned char* dest,const char* title,const char* what)
{
    unsigned char k;
    *dest=next(pos.drive);
    if (*dest==pos.drive) {
        status=" No other drive available.";
        return 0;
    }
    krnl_tui_box(14,8,52,8,title," F1 Drive    Enter Copy    Esc Cancel");
    paint(16,10,47,INK,what);
    for (;;) {
        strcpy(line," To A: current folder");
        line[4]=letter(*dest);
        paint(16,12,47,GOLD,line);
        k=key();
        if (!k || k==CH_ESC) return 0;
        if (k==CH_ENTER) return 1;
        if (k==CH_F1) {
            *dest=next(*dest);
            if (*dest==pos.drive) *dest=next(*dest);
            if (*dest==pos.drive) return 0;
        }
    }
}

static unsigned completed;
#define OTHER_MENUS "\0Exit              Ctrl+W\0" \
    "\x0a\x10" "Filter (* ?)      Ctrl+F\0" \
    "Open / Run         Enter\0View SEQ              F3\0Edit SEQ              F4\0" \
    "Mark / Unmark      Space\0Mark all          Ctrl+A\0Clear marks       Ctrl+L\0\0" \
    "Copy                  F5\0Delete                F6\0\0" \
    "Switch pane          Tab\0Page up           Ctrl+U\0Page down         Ctrl+D\0" \
    "Previous              Up\0Next                Down\0" \
    "\x14\x02" TXT_EDIT_MENU_HELP

/* navi-ultimate.s builds Disk backwards in the 111 bytes before File. */
struct {
    unsigned char prefix[111];
    unsigned char items[sizeof(OTHER_MENUS)];
} definition={{0},OTHER_MENUS};
const unsigned menu_bytes=sizeof(definition);
extern unsigned char disk_menu(void);

/* The Disk menu prefix is rebuilt on every F7. Its bytes are available
   for the batch report and filename while file operations run. */
typedef char ReportFits[(sizeof(definition.prefix)>=80+17) ? 1 : -1];
#define report ((char*)definition.prefix)
#define current_name (report+80)

static unsigned char progress(const char* name)
{
    strcpy(current_name,name);
    paint(16,11,47,GOLD,name);
    if (call(KRNL_KEY_POLL)==CH_ESC) {
        status=" Cancelled.";
        return 0;
    }
    if (valid(name)) return 1;
    status=" Unsupported name.";
    return 0;
}

static void finish(unsigned char deleting)
{
    strcpy(report," ");
    strcat(report,ultoa(completed,number,10));
    strcat(report,deleting ? " deleted." : " copied.");
    if (status) {
        strcat(report," ");
        strcat(report,current_name);
        /* Count, verb and name use at most 32 bytes. */
        strncpy(report+strlen(report),status,47);
        report[79]=0;
    }
    status=report;
}

static void batch(unsigned char deleting)
{
    unsigned i;
    unsigned char dest=0;
    strcpy(report,ultoa(marked,number,10));
    strcat(report," marked files");
    if (deleting) {
        krnl_tui_box(14,8,52,7,"Delete marked files?"," Y Confirm    Any other key cancels");
        paint(16,11,47,INK,report);
        if (key()!='y') return;
    } else if (!choose_drive(&dest,"Copy marked files",report)) return;
    krnl_tui_box(14,8,52,7,deleting ? "Deleting" : "Copying"," Esc Stop after current file");
    completed=0;
    for (i=0;i<files;++i) {
        if (!is_marked(i)) continue;
        if (!progress(entry(i)->name)) break;
        if (deleting) {
            if (!command("s0:",record.name)) break;
        } else if (!transfer(record.name,dest,record.name)) break;
        ++completed;
        toggle(i);
    }
    finish(deleting);
    if (deleting) scan();
}

/* Reuse the directory cache as a stack of blocks. The IEC directory
   must be closed before KRNL_COPY can use its logical file number. */
#define BLOCK_ITEMS (MAX_ITEMS/LEVELS)

static unsigned char read_block(unsigned char depth)
{
    Level* level=&levels[depth];
    unsigned skip=level->offset;
    unsigned index=depth*BLOCK_ITEMS;
    unsigned char rc;
    level->cursor=level->count=0;
    R.y=pos.drive;
    rc=call(KRNL_DIR_OPEN);
    if (!rc) {
        while (level->count<BLOCK_ITEMS && !(rc=call(KRNL_DIR_NEXT))) {
            if (R.style==CBM_T_HEADER || !DATA[0]) continue;
            if (skip) { --skip; continue; }
            store_entry(index++);
            ++level->count;
        }
        call(KRNL_DIR_CLOSE);
        if ((!rc || rc==KRNL_DIR_END) && !skip) return 1;
    }
    status=" Cannot read folder.";
    return 0;
}

static unsigned char can_enter(unsigned char drive,const char* name)
{
    R.y=drive;
    call(KRNL_CWD);
    return strlen(DATA)+strlen(name)<63 && strcmp(name,"\x5f");
}

static unsigned char parent(unsigned char drive)
{
    return drive_command(drive,"cd:","\x5f");
}

static void copy_folder(Entry* root)
{
    unsigned char dest,depth=0,src_depth=0,dst_depth=0;
    unsigned char restore_error=0;
    Entry* item=root;
    Level* level;
    if (!choose_drive(&dest,"Copy folder and contents",root->name)) return;
    if (!dest) { status=" M: has no folders."; return; }
    R.y=dest;
    call(KRNL_CD_SUFFIX);
    if (R.x) { status=" No folders in images."; return; }
    krnl_tui_box(14,8,52,7,"Copying folder"," Esc Stop after current file");
    completed=0;
    for (;;) {
        if (item) {
            if (!progress(item->name)) break;
            if (item->type!=CBM_T_DIR) {
                if (!transfer(item->name,dest,item->name)) break;
                ++completed;
            } else {
                if (depth==LEVELS || !can_enter(pos.drive,item->name) ||
                    !can_enter(dest,item->name)) {
                    status=" Folder path too long or invalid.";
                    break;
                }
                if (!drive_command(pos.drive,"cd:",item->name)) break;
                ++src_depth;
                if (!drive_command(dest,"md:",item->name) ||
                    !drive_command(dest,"cd:",item->name)) break;
                ++dst_depth;
                levels[depth].offset=0;
                if (!read_block(depth++)) break;
            }
        }
        item=0;
        level=&levels[depth-1];
        if (level->cursor<level->count) {
            item=entry((depth-1)*BLOCK_ITEMS+level->cursor++);
        } else if (level->count==BLOCK_ITEMS) {
            if (level->offset>65535u-BLOCK_ITEMS) { status=" Too many files."; break; }
            level->offset+=BLOCK_ITEMS;
            if (!read_block(depth-1)) break;
        } else {
            if (!parent(pos.drive)) break;
            --src_depth;
            if (!parent(dest)) break;
            --dst_depth;
            if (!--depth) break;
        }
    }
    while (src_depth) {
        if (!parent(pos.drive)) { restore_error=1; pos.depth=0; break; }
        --src_depth;
    }
    while (dst_depth) {
        if (!parent(dest)) { restore_error=1; break; }
        --dst_depth;
    }
    if (restore_error) status=" Could not restore folder.";
    else if (!status) status=" Folder copied.";
    else finish(0);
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

#define VIEW_WIDTH 80
#define VIEW_ROWS 21
#define VIEW_BYTES (VIEW_WIDTH * VIEW_ROWS)
/* Two viewer pages at $E000..$ED1F under ROM. SHELL only uses this
 * window for wildcard matches while it is the resident interface. */
static void viewer_row(unsigned address, unsigned char write)
{
    R.style=0;
    R.count=VIEW_WIDTH;
    if (write) {
        memcpy(DATA,line,VIEW_WIDTH);
        krnl_aux_store(address);
        memset(line,' ',VIEW_WIDTH);
    } else krnl_aux_fetch(address);
}

static void view(Entry* e)
{
    unsigned char buf[128],h,n,i,ch,k,y,cr,eof;
    unsigned used;
    unsigned long page,latest,target=0;
    unsigned content;
    krnl_tui_clear();
    paint(0,0,80,BAR,e->name);
reopen:
    /* IEC SEQ streams have no seek. Replay older pages without drawing them. */
    paint(0,24,79,BAR," Reading...");
    R.y=pos.drive;
    R.style=CBM_T_SEQ;
    strcpy(DATA,e->name);
    call(KRNL_DISK_READ_OPEN);
    h=R.x;
    if (!h) { status=" Cannot open SEQ file."; return; }
    latest=0;
    cr=0;
    n=128;
    i=n;
    eof=0;
    for (;;) {
        content=0xe000u+((unsigned char)latest&1)*VIEW_BYTES;
        memset(line,' ',VIEW_WIDTH);
        used=0;
        for (;;) {
            if (i==n) {
                if (n<128) { eof=1; break; }
                R.x=h;
                R.count=128;
                n=call(KRNL_DISK_READ);
                if (n>128) { status=" Read error."; goto close; }
                if (!n) { eof=1; break; }
                memcpy(buf,DATA,n);
                i=0;
            }
            ch=buf[i];
            if (ch==10 && cr) { cr=0; ++i; continue; }
            if (used==VIEW_BYTES) break;
            ++i;
            cr=ch==13;
            if (cr || ch==10) used+=VIEW_WIDTH-used%VIEW_WIDTH;
            else { line[used%VIEW_WIDTH]=(ch<32 || (ch>=128 && ch<160)) ? ' ' : ch; ++used; }
            if (!(used%VIEW_WIDTH)) viewer_row(content+used-VIEW_WIDTH,1);
        }
        for (y=used/VIEW_WIDTH;y<VIEW_ROWS;++y) viewer_row(content+y*VIEW_WIDTH,1);
        if (latest>=target || eof) {
            page=latest;
            for (;;) {
                content=0xe000u+((unsigned char)page&1)*VIEW_BYTES;
                for (y=0;y<VIEW_ROWS;++y) {
                    viewer_row(content,0);
                    paint(0,y+2,VIEW_WIDTH,INK,DATA);
                    content+=VIEW_WIDTH;
                }
                paint(0,24,79,BAR,eof && page==latest ?
                    " End of file    Ctrl+U Previous    Enter/Esc Close" :
                    " Ctrl+U Previous    Ctrl+D / Space / Enter Next    Esc Close");
                do k=key(); while(k && k!=CH_ESC && k!=21 && k!=4 && k!=' ' && k!=CH_ENTER);
                if (!k || k==CH_ESC) goto close;
                if (k==21) {
                    if (!page) continue;
                    if (page==latest) { --page; continue; }
                    target=page-1;
                    R.x=h;
                    R.count=0;
                    call(KRNL_DISK_CLOSE);
                    goto reopen;
                }
                if (page<latest) { ++page; continue; }
                if (!eof) break;
                if (k!=4) goto close;
            }
        }
        ++latest;
    }
close:
    R.x=h;
    R.count=0;
    call(KRNL_DISK_CLOSE);
}

enum { AS_CANCEL, AS_CMDP, AS_BASIC, AS_C64, AS_C128, AS_EDIT, AS_PLAY };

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

/* Return to the kernel before lending the directory workspace to a CMDP. */
static unsigned char launch(Entry* e,unsigned char mode)
{
    static const char* const tools[]={"basrun.cmd","run64.cmd","run128.cmd","edit.cmd","play.cmd"};
    char* arg=DATA+KRNL_SHELL_ARGUMENT_OFFSET;
    const char* ext=strrchr(e->name,'.');
    if (!mode) {
        if (e->type==CBM_T_SEQ && ext && !strnicmp(ext,".bat",5)) {
            /* Push the exact leaf and unit. No command-line quoting or lookup. */
            struct cmdosk_batch_frame* frame=(struct cmdosk_batch_frame*)DATA;
            memset(frame,0,sizeof(*frame));
            frame->device=pos.drive;
            frame->echo=1;
            strcpy(frame->name,e->name);
            R.x=KRNL_BATCH_PUSH;
            return call(KRNL_SHELL_BATCH);
        }
        if (ext && !strnicmp(ext,".mus",5) && (e->type==CBM_T_SEQ || e->type==CBM_T_PRG))
            mode=AS_PLAY;
        else if (e->type==CBM_T_SEQ)
            mode=AS_EDIT;
        else mode=run_as(e);
    }
    if (!mode) return 0;
    if (!pos.drive && (mode==AS_C64 || mode==AS_C128)) {
        status=" Native PRG needs IEC.";
        return 0;
    }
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
    krnl_tui_reset();
    R.x=KRNL_SHELL_RUN;
    call(KRNL_SHELL_ACTION);
    return 1;
}

extern unsigned char ultimate(void);
#define NAV_HELP 0x84
#define NAV_ABOUT 0xf0
static unsigned char menu(void)
{
    static const unsigned char actions[]={0,CH_F1,18,CH_CURS_LEFT,CH_F2,0,TUI_KEY_EXIT,
        6,CH_ENTER,CH_F3,CH_F4,' ',1,12,0,CH_F5,CH_F6,0,
        9,21,4,CH_CURS_UP,CH_CURS_DOWN,NAV_HELP,NAV_ABOUT};
    unsigned char action=disk_menu();
    if (action==255) {
        unsigned char rc=ultimate();
        if (rc==254) return TUI_KEY_EXIT; /* Session selected in driver. */
        scan();
        if (rc==255) status=" Check 1541u2.drv";
        return 0;
    }
    return actions[action];
}

static void help(unsigned char about)
{
    static const char* const tips[]={
        " F1 Drive  Ctrl+R Refresh",
        "",
        " Up/Down Move  Ctrl+U/D Page  Enter Open",
        " F3 View  F4 Edit",
        " Space Mark  Ctrl+A All  Ctrl+L Clear",
        " F5 Copy  F1 Destination",
        " F6 Delete",
        " Type to find  Ctrl+F Filter",
        " Esc Cancel  Ctrl+W Exit"
    };
    unsigned char i;
    if (about) tui_dialog(" NAVI - Command-OS",TXT_ABOUT_CREDIT,TXT_RETURN_KEY,0);
    else {
        krnl_tui_box(10,5,60,14," NAVI Help",TXT_RETURN_KEY);
        for (i=0;i<sizeof(tips)/sizeof(tips[0]);++i) paint(11,7+i,58,GOLD,tips[i]);
        if (disk_image || can_mkdir) paint(11,8,58,GOLD,disk_image ? " Left Leave image" : subdir ? " Tab Pane  F2 Mkdir  Left Parent" : " Tab Pane  F2 Mkdir");
    }
    key();
}

/* Keep both panes on a real entry, even on a short final page. */
static void move_selection(unsigned char k, unsigned char full)
{
    unsigned total = pos.tree ? folders : files;
    unsigned old = pos.tree ? pos.folder : pos.file;
    unsigned target, last;
    unsigned char rows = ROWS - (pos.tree ? pos.depth : 0);
    unsigned char step = (k==21 || k==4) ? rows : 1;

    if (!total) return;
    last = total - 1;
    if (old > last) {
        target = last;
    } else if (k==CH_CURS_UP || k==21) {
        if (!old) return;
        target = step >= old ? 0 : old - step;
    } else {
        if (old == last) return;
        target = step >= last - old ? last : old + step;
    }
    if (pos.tree) pos.folder = target;
    else pos.file = target;
    if (!full) pane(pos.tree,old,old >= total || old/rows != target/rows);
}

/* Scan the in-memory file pane only. Literal input is a prefix. Once a
 * wildcard is present the pattern describes the complete file name. */
static unsigned char matches(const char* name, unsigned char prefix)
{
    static unsigned char i,j,star,retry;
    i=j=star=retry=0;
    while (name[j]) {
        if (input[i]=='*') {
            star=++i;
            retry=j;
        } else if (input[i]=='?' || !strnicmp(input+i,name+j,1)) {
            ++i;
            ++j;
        } else if (star) {
            i=star;
            j=++retry;
        } else return prefix && !input[i] && !strchr(input,'?');
    }
    while (input[i]=='*') ++i;
    return !input[i];
}

static void select_match(unsigned index)
{
    unsigned old=pos.file;
    if (old==index) return;
    pos.file=index;
    pane(0,old,old/ROWS!=index/ROWS);
}

static unsigned char find_file(unsigned char k)
{
    static unsigned original,i,left;
    static unsigned char found;
    original=pos.file;
    ninput=0;
    input[0]=0;
    found=1;
    paint(0,24,79,BAR," Find:                     Up/Down Match   Tab Select   Enter Open   Esc Cancel");
    paint(7,24,17,GOLD,"");
    for (;;) {
        i=0;
        if (k==CH_CURS_DOWN || k==CH_CURS_UP) i=pos.file;
        else if (!edit_tail(k,0)) goto wait_key;
        for (left=files;left;--left) {
            if (k==CH_CURS_DOWN && ++i==files) i=0;
            if (k==CH_CURS_UP) { if (!i) i=files; --i; }
            if (!strcmp(input,"*.*") || matches(entry(i)->name,1)) {
                select_match(i);
                break;
            }
            if (k!=CH_CURS_DOWN && k!=CH_CURS_UP) ++i;
        }
        if (found!=!!left) {
            found=!found;
            paint(27,24,13,found ? BAR : GOLD,found ? "Up/Down Match" : "No match");
        }
wait_key:
        gotoxy(7+ninput,24);
        cursor(1);
        k=call(KRNL_SHELL_KEY);
        cursor(0);
        if (R.count) return 0;
        if (k==CH_ESC) {
            select_match(original);
            /* Repainting reads Bank 1 through the same mailbox as SHELL_KEY. */
            R.count=0;
            return 0;
        }
        if (k==CH_DEL || k==CH_CURS_DOWN || k==CH_CURS_UP ||
            (k>=32 && k<128) || (k>=0xc1 && k<=0xda)) continue;
        if (found || k==TUI_KEY_EXIT || k==CH_F7 || k==6) return k==9 ? 0 : k;
    }
}

int main(void)
{
    /* DATA survives re-entry. BSS and Bank 1 are scratch on every pass. */
    static unsigned char first_entry=1;
    unsigned char k,full=1;
    Entry* e;
    krnl_tui_clear();
    call(KRNL_ARGS);
    if (NAVI_BATCH_RETURN) {
        NAVI_BATCH_RETURN=0;
        first_entry=0;
    }
    if (first_entry) {
        memset(&pos,0,sizeof(pos));
        pos.drive=R.y;
    }
    if (first_entry && *DATA) {
        R.style=KRNL_PATH_EMPTY;
        if (!call(KRNL_PATH) || *DATA) {
            cputs("NAVI [drive:. | drive:folder/]\r\n");
            return 1;
        }
        pos.drive=R.y;
    }
    first_entry=0;
    scan();
    for (;;) {
        if (full) { frame(); draw(); }
        full=0;
        k=call(KRNL_SHELL_KEY);
dispatch:
        if (R.count) {
            if (R.count==2) {
                R.x=KRNL_SHELL_SESSIONS;
                call(KRNL_SHELL_ACTION);
                return 0;
            }
            full=1;
            continue;
        }
        if (status) { status=0; footer(); }
        if (k==CH_F7) {
            k=menu();
            full=1;
            if (!k) continue;
        }
        if (k==6) {
            input[0]=0;
            if (prompt(0,1)) {
                strcpy(mask,*input && strcmp(input,"*.*") ? input : "*");
                pos.file=pos.tree=0;
                scan();
            }
            full=1;
            continue;
        }
        if (files && !failed && !pos.tree &&
            ((k>32 && k<128) || (k>=0xc1 && k<=0xda))) {
            k=find_file(k);
            if (R.count || k==CH_F7 || k==6) goto dispatch;
            footer();
            if (!k) continue;
        }
        if (k==NAV_HELP || k==NAV_ABOUT) {
            help(k==NAV_ABOUT);
            full=1;
            continue;
        }
        if (k==TUI_KEY_EXIT) return 0;
        if (k==CH_ESC) continue;
        if (k==CH_CURS_UP || k==21 || k==CH_CURS_DOWN || k==4) {
            move_selection(k,full);
            continue;
        }
        if (!failed && !pos.tree && files && (k==' ' || k==1 || k==12)) {
            if (k==' ') toggle(pos.file);
            else if (k==1) { memset(marks,255,sizeof(marks)); marked=files; }
            else clear_marks();
            if (!full) {
                pane(0,pos.file,k!=' ');
                footer();
            }
            continue;
        }
        e=selected();
        full=1;
        if (k==CH_F1) {
            pos.drive=next(pos.drive);
            pos.tree=pos.depth=0;
            pos.folder=pos.file=0;
            scan();
        } else if (k==9 || k==CH_CURS_RIGHT) {
            if (folders && files) pos.tree=!pos.tree;
        } else if (k==CH_CURS_LEFT) { if (subdir || disk_image) navigate(0); }
        else if (k==18 || !k) scan();
        else if (k==CH_F2) {
            if (!can_mkdir) continue;
            input[0]=0;
            if (prompt(0,0) && command("md:",input)) scan();
        } else if (!e || failed) status=" Select an item.";
        else if (!pos.tree && marked && (k==CH_F5 || k==CH_F6)) batch(k==CH_F6);
        else if (!valid(e->name)) status=" Unsupported name.";
        else if (k==CH_F6) remove_item(e);
        else if (k==CH_ENTER && (pos.tree || e->image)) navigate(e);
        else if (pos.tree && k==CH_F5) copy_folder(e);
        else if (pos.tree) status=" Enter Open  F6 Remove empty folder";
        else if (k==CH_F5) copy_file(e);
        else if (k==CH_F3 && e->type==CBM_T_SEQ) view(e);
        else if (k==CH_F4 && e->type==CBM_T_SEQ) {
            if (launch(e,AS_EDIT)) return 0;
        } else if (k==CH_ENTER) {
            if (launch(e,0)) return 0;
        } else status=" Select a SEQ file.";
    }
}
