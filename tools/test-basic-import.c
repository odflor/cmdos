/* cl65 -t sim6502 -O -I src/apps -o build/test-imp.bin tools/test-basic-import.c src/apps/basic-import.c
 * sim65 build/test-imp.bin */
#include <stdio.h>
#include <string.h>
#include "basic-import.h"

static unsigned char prg[512];
static char output[IMPORT_LIMIT];
static unsigned pos,size,failures;
static unsigned read_byte(void) { return pos<size ? prg[pos++] : 256; }
static void prepare(unsigned base,const char* body)
{
    unsigned link=base+5+strlen(body);
    prg[0]=base; prg[1]=base>>8;
    prg[2]=link; prg[3]=link>>8;
    prg[4]=10; prg[5]=0;
    strcpy((char*)prg+6,body);
    size=strlen(body)+9;
    prg[size-2]=prg[size-1]=0;
}
static void check(unsigned char dialect,const char* expected)
{
    const char* error;
    pos=0;
    error=basic_import(read_byte,output,dialect);
    if (expected ? error || strlen(expected)!=import_size ||
                  memcmp(output,expected,import_size) : !error) {
        printf("FAIL %s\n",error ? error : "bad import");
        if (expected) printf("Expected %s, got %.*s\n",expected,import_size,output);
        ++failures;
    }
}
int main(void)
{
    prepare(0x0801,"\x99\"\x93\x1c[[x]\x99\"");
    check(0,"#dialect cbm\r#target c128\r10 print\"[clear][red][[[[x][lightgreen]\"\r");
    prepare(0x0801,"\x99\xc8(\"abc\",2);\xc9(\"abc\",1);\xca(\"abc\",2);\xc5(\xc4(12))");
    check(0,"#dialect cbm\r#target c128\r10 print left$(\"abc\",2);right$(\"abc\",1);mid$(\"abc\",2);val(str$(12))\r");
    prepare(0x0801,"\x99\xc3(\xc7(0));\xc6(\xc7(255))");
    check(0,"#dialect cbm\r#target c128\r10 print len(chr$(0));asc(chr$(255))\r");
    prepare(0x1c01,"\xfe\x02 0:\x99\xce\x02(1):\xfe\x25");
    check(0,"#dialect cbm\r#target c128\r10 bank 0:print pot(1):fast\r");
    prepare(0x0801,"\x83\"X:Y\",12:\x8f\x99");
    check(0,"#dialect cbm\r#target c128\r10 data\"X:Y\",12:rem[lightgreen]\r");
    prepare(0x1c01,"\xfe\x20");
    check(0,"#dialect cbm\r#target c128\r10 [token:254,32]\r");
    prepare(0x4001,"\x89" "10");
    check(0,0);
    check(2,"#dialect cbm\r#target c128\r10 goto 10\r");
    prg[size++]=1;
    check(2,"#dialect cbm\r#target c128\r10 goto 10\r");
    if (!import_tail) ++failures;
    prg[2]++;
    check(2,0);
    prepare(0x0801,"\x99\"ABC");
    check(0,"#dialect cbm\r#target c128\r10 print\"ABC\"\r");
    --size;
    check(0,0);
    prepare(0x1c01,"\xfe");
    check(7,0);
    printf("Import failures: %u\n",failures);
    return failures!=0;
}
