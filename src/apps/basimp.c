#include <cbm.h>
#include <stdlib.h>
#include "../lib/tui.h"
#include "../locale/locale.h"
#include "basic-flow.h"
#include "basic-import.h"
#include "file-progress.h"

#define R KRNL_REQUEST
#define DATA ((char*)R.data)
static BasicFlow back;
static char previous_path[64];
static unsigned char imported,device,handle,bytes[128],pos,n,bad;
static char source[17],dest[17],program[17],buffer[IMPORT_LIMIT];

static unsigned char call(unsigned char op)
{
    R.operation=op;
    ((void (*)(void))0x0e00)();
    return R.result;
}
static unsigned next(void)
{
    if (pos==n) {
        R.x=handle; R.count=128;
        n=call(KRNL_DISK_READ); pos=0;
        if (n>128) bad=1;
        if (!n || bad) return 256;
        memcpy(bytes,DATA,n);
        file_progress_tick();
    }
    return bytes[pos++];
}
static unsigned char close_file(unsigned char abort)
{
    R.x=handle; R.count=abort;
    return call(KRNL_DISK_CLOSE);
}
/* Reserve a different stem for compiled output. Check both filenames
 * before creating the new source, including case-folded collisions. */
static unsigned char suggest(void)
{
    unsigned char taken[10],i,len,rc;
    char *dot=strrchr(source,'.');
    len=dot && dot!=source ? dot-source : strlen(source);
    if (len>10) len=10;
    memset(taken,0,sizeof(taken));
    memcpy(dest,source,len);
    strcpy(dest+len,"-0.bas");
    R.y=device;
    if (call(KRNL_DIR_OPEN)) return 0;
    while (!(rc=call(KRNL_DIR_NEXT))) {
        if (strnicmp(DATA,dest,len+1) || DATA[len+1]<'0' || DATA[len+1]>'9') continue;
        if (!stricmp(DATA+len+2,".bas") || !stricmp(DATA+len+2,".prg"))
            taken[DATA[len+1]-'0']=1;
    }
    call(KRNL_DIR_CLOSE);
    if (rc!=KRNL_DIR_END) return 0;
    for (i=0;i<10;++i) if (!taken[i]) {
        dest[len+1]='0'+i;
        return 1;
    }
    return 0;
}
static const char* save(void)
{
    unsigned offset=0;
    unsigned char amount;
    file_progress_start(dest,3);
    R.y=device; R.style=CBM_T_SEQ;
    strcpy(DATA,dest);
    call(KRNL_DISK_WRITE_OPEN);
    handle=R.x;
    if (!handle) return "Cannot create source";
    while (offset<import_size) {
        amount=import_size-offset>128 ? 128 : import_size-offset;
        memcpy(DATA,buffer+offset,amount);
        R.count=amount; R.x=handle;
        if (call(KRNL_DISK_WRITE)) break;
        offset+=amount;
        file_progress_tick();
    }
    if (close_file(offset!=import_size) || offset!=import_size) {
        if (device) {
            strcpy(DATA,"s0:"); strcat(DATA,dest);
            R.device=device; call(KRNL_DISK_COMMAND);
        }
        return "Cannot write source";
    }
    return 0;
}
static void row(unsigned char y,const char* s)
{
    krnl_tui_text_span(16,y,48,KRNL_TUI_POPUP,(const unsigned char*)s);
}
static const char* convert(void)
{
    unsigned char format=0,k;
    const char* error;
    krnl_tui_clear();
    krnl_tui_box(15,7,50,9,"Import BASIC PRG"," Enter Auto  2 BASIC 2  7 BASIC 7  Esc Cancel");
    row(10,source);
    row(11," Source: $0801 BASIC 2 / $1C01 BASIC 7");
    do { k=tui_application_key(); } while (k!=13 && k!='2' && k!='7' && k!=27);
    if (k==27) return 0;
    if (k!=13) format=k-'0';
    strcpy(DATA,source); R.y=device; R.style=CBM_T_PRG;
    call(KRNL_DISK_READ_OPEN); handle=R.x;
    if (!handle) return "Cannot open PRG";
    file_progress_start(source,2);
    error=basic_import(next,buffer,format);
    if (close_file(0) || bad) return "PRG read error";
    if (error) return error;
    for (;;) {
        if (!suggest()) return "Cannot find a free BAS and PRG name";
        krnl_tui_clear();
        krnl_tui_box(15,6,50,11,"Save imported BASIC"," F1 Drive   Enter Save and edit   Esc Cancel");
        strcpy(program,"A:");
        program[0]=device ? 'A'+device-8 : 'M';
        row(9,program); row(10,dest);
        row(12,import_tail ? " Extra data after BASIC will be omitted." : " Original PRG will be kept.");
        do { k=tui_application_key(); } while (k!=13 && k!=CH_F1 && k!=27);
        if (k==27) return 0;
        if (k==13) break;
        device=tui_next_drive(device);
    }
    error=save();
    if (!error) {
        imported=1;
        back.tag=FLOW_TAG; back.action=FLOW_IMPORT;
        back.drive=device+1;
        FLOW_POSITION(&back,0);
        strcpy(back.name,dest);
    }
    return error;
}
int main(void)
{
    const char* error=0;
    krnl_tui_clear();
    call(KRNL_ARGS);
    device=R.y;
    if (FLOW_IN->tag==FLOW_TAG) {
        back=*FLOW_IN;
        device=back.drive-1;
        if (device) {
            R.y=device;
            call(KRNL_CWD);
            strcpy(previous_path,DATA);
        }
        DATA[0]=0;
    }
    if (*DATA) {
        R.style=0;
        if (!call(KRNL_PATH)) error="Usage: BASIMP [drive:]file.prg";
        device=R.y;
    } else {
        R.style=CBM_T_PRG;
        if (krnl_tui_pick_file(&device)!=2) goto done;
    }
    if (!error) {
        strcpy(source,DATA);
        error=convert();
    }
done:
    /* A picker CD changes the drive globally. Cancel must reopen the
       previous source in its original directory, even on the same drive. */
    if (back.tag && back.drive>1 && !imported) {
        R.y=back.drive-1;
        call(KRNL_CWD);
        if (strcmp(previous_path,DATA)) {
            strcpy(DATA,"cd//");
            strcat(DATA,previous_path);
            R.device=back.drive-1;
            if (previous_path[0]=='?' || call(KRNL_DISK_COMMAND)) {
                error="Reopen original source in its folder";
                back.tag=0;
            }
        }
    }
    if (error) {
        krnl_tui_clear();
        tui_dialog("BASIMP",error,TXT_RETURN_KEY,0);
        tui_application_key();
    }
    if (back.tag) { *FLOW_OUT=back; basic_next("edit.cmd"); }
    return error!=0;
}
