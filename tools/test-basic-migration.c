/* A tokenized 10 PRINT 128 at either Commodore BASIC load address.
 * The fixed fixture expands to fewer than 80 bytes. */
#include <stdio.h>
#include <string.h>
#include "basic-import.h"
#include "basic-code.h"

static unsigned char prg[]={1,8,10,8,10,0,0x99,'1','2','8',0,0,0};
static unsigned pos;
static char text[128];
static unsigned char code[BASIC_CODE_LIMIT];
static unsigned read_prg(void) { return pos<sizeof(prg) ? prg[pos++] : 256; }
static unsigned read_text(unsigned i) { return i<import_size ? (unsigned char)text[i] : 256; }

int main(int argc, char** argv)
{
    unsigned i,j,n;
    char *target;
    FILE *file;
    for (i=0;i<2;++i) {
        pos=0;
        prg[1]=prg[3]=i ? 0x1c : 8;
        if (basic_import(read_prg,text,0) || import_size>=sizeof(text)) return 1;
        text[import_size]=0;
        if (strcmp(text,"#dialect cbm\r#target c128\r10 print 128\r")) return 1;
        target=strstr(text,"#target c128\r");
        if (!target) return 1;
        for (j=0;j<2;++j) {
            /* Compile the original import, then opt into BASRUN. */
            if (j) {
                memmove(target+13,target+12,strlen(target+12)+1);
                memcpy(target+8,"cmdos",5);
                ++import_size;
            }
            n=basic_compile(read_text,code,0);
            if (!n || basic_target!=(j?0:128)) return 1;
            if (!i && argc==3) {
                file=fopen(argv[j?1:2],"wb");
                if (!file || fwrite(code,1,n,file)!=n || fclose(file)) return 1;
            }
        }
    }
    puts("BASIC 2/7 -> CBM -> C128 by default, CMD-OS on request: OK");
    return 0;
}
