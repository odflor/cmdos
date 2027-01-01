/* From the repository root:
 * cl65 -t sim6502 -O -I src/apps -o build/test-basic.bin tools/test-basic.c src/apps/basic-compile.c
 * sim65 build/test-basic.bin examples/basic/circuit.bas examples/basic/sky-arc.bas
 */
#include <stdio.h>
#include <string.h>
#include "basic-code.h"

static unsigned char program[BASIC_CODE_LIMIT], source[16384];
static unsigned int size, failures;

static unsigned int read_byte(unsigned int i)
{
    if (size==28160 && i<size) {
        if (i<4) return "rem "[i];
        if (i>=28156) return "\rend"[i-28156];
        return 'x';
    }
    return i<size ? source[i] : 256;
}

static void check(unsigned char success, const char* name)
{
    unsigned int n = basic_compile(read_byte,program,0);
    if (!!n != success || (n && memcmp(program,BASIC_HEADER,BASIC_HEADER_SIZE))) {
        printf("FAIL %s at %u: %s\n", name, basic_error_line, basic_error);
        ++failures;
    }
}

static void example(const char* input, unsigned char ok)
{
    strcpy((char*)source,input);
    size = strlen(input);
    check(ok,input);
}

int main(int argc, char** argv)
{
    unsigned int i;
    FILE* file;
    example("print \"[red][up*2][rvson][rvsoff][petscii:13][petscii:$a3][[\"",1);
    if (program[6]!=BC_STRING || program[7]!=8 ||
        memcmp(program+9,"\x1c\x91\x91\x12\x92\x0d\xa3[",8)) ++failures;
    example("dim len,asc,chr$:len=1:asc=len:chr$=\"a\":print asc(chr$)",1);
    example("print left$(\"abc\")",0);
    example("print right$(\"abc\",1,2)",0);
    example("print mid$(\"abc\",1,)",0);
    example("print val()",0);
    example("print str$(1,2)",0);
    example("print len()",0);
    example("print asc(\"a\",1)",0);
    example("print chr$(65",0);
    example("print \"[red*0]\"",0);
    example("print \"[petscii:256]\"",0);
    example("print \"[petscii:$ff]\"",1);
    example("print \"[down*8192]\"",1);
    example("#dialect cbm\r#target c128\r0 poke 53280,2\r10 a(1)=peek(1024):print a(1)",1);
    if (basic_target!=128) ++failures;
    example("#target cmdos\r#dialect cmdos\rdim a:a=1",1);
    example("#dialect cbm\r#target cmdos\r10 a=1",1);
    if (basic_target) ++failures;
    example("#target cmdos\r#dialect cbm\r10 a=1",1);
    if (basic_target) ++failures;
    example("#dialect cbm\r#target c64\r10 end",0);
    example("#dialect basic2\r10 end",0);
    example("#dialect basic7\r10 end",0);
    example("#dialect cbm\r10 stop",1);
    if (basic_target!=128) ++failures;
    example("#dialect cbm\r#target cmdos\r10 poke 1024,1",0);
    example("#target c128\rprint 1",0);
    example("#dialect cmdos\r#target c128\rprint 1",0);
    if (basic_error_line!=2 || basic_error_offset!=15) ++failures;
    example("#target c128\r#dialect cmdos\rprint 1",0);
    example("#target c128\r#dialect cbm\r10 print 1",1);
    example("run64 demo.prg",0);
    example("run128 demo.prg",0);
    example("#target c128\r#dialect cbm\r10 for i=1 to 10:next i",1);
    if (basic_target!=128) ++failures;
    example("#target c64\r#target c128\rprint 1",0);
    example("print 1\r#target c64",0);
    example("#target cmdos\rprint peek(1024)",0);
    example("poke 53280,1",0);
    example("#dialect cbm\r0 a=1:print a",1);
    example("print a",0);
    if (basic_target) ++failures;
    for (i=1; i<argc; ++i) {
        file=fopen(argv[i],"rb");
        if (!file) return 2;
        size=fread(source,1,sizeof(source),file);
        fclose(file);
        if (size==sizeof(source)) return 2;
        check(1,argv[i]);
    }
    example("dim a:for a!=0 to 2 step 0.5:print a:next a",1);
    example("dim b%,m&(2,3),d$(0):directory d$():print ubound(d$())",1);
    example("gosub hi:end\rhi:\rreturn",1);
    example("10 print 1",0);
    example("#dialect cmdos\r  10 print 1",0);
    if (basic_error_line!=2 || basic_error_offset!=15) ++failures;
    example("goto 10",0);
    example("gosub 10",0);
    example("if 1 then 10",0);
    example("#dialect cmdos\rstart:\rif 1 then start",1);
    example("#dialect cbm\r#target cmdos\r10 goto 65535\r20 goto 20\r65535 end",1);
    if (program[10]!=15 || program[11] || program[13]!=12 || program[14]) ++failures;
    example("#dialect cbm\r10 gosub 20:end\r20 return",1);
    example("#dialect cbm\r10 if 1 then 20\r20 end",1);
    example("#dialect cbm\r20 end\r10 end",0);
    example("#dialect cbm\r0 goto 20\r20 goto 0",1);
    example("#dialect cbm\rstart:\rend",0);
    if (basic_error_line!=2 || basic_error_offset!=13) ++failures;
    example("#dialect cbm\r#target c128\rstart:\rend",0);
    example("#dialect cbm\r#target cmdos\r10 goto start",0);
    if (strcmp(basic_error,"Expected a line number")) ++failures;
    example("#dialect cbm\r10 gosub start",0);
    if (strcmp(basic_error,"Expected a line number")) ++failures;
    example("#dialect cbm\r10 if 1 then start",0);
    if (strcmp(basic_error,"Expected a line number")) ++failures;
    example("#dialect cbm\r#target cmdos\rstart:\r10 end",0);
    example("#dialect cbm\r10 start=1:print start",1);
    example("#dialect cbm\rprint 1",0);
    example("#dialect cbm\r10 print 1\r  end",0);
    if (strcmp(basic_error,"Line number required") ||
        basic_error_line!=3 || basic_error_offset!=24) ++failures;
    example("#dialect cbm\r#target c128\r10 rem test\rrem missing",0);
    example("#dialect cbm\r#target cmdos\r10 a=1\rprint a",0);
    example("#dialect cbm\r#target cmdos\r10 a=1\rend",0);
    example("#dialect cbm\r#target c128\r10 print 1\r10 end",0);
    example("#dialect cbm\r\r#target cmdos\r  0 rem ok\r  \r10 print 1:end",1);
    example("#dialect cbm\r10 if 1 then\r20 begin\r30 print 1\r40 bend",1);
    example("#dialect cbm\r10 if 1 then\rbegin\r30 print 1\r40 bend",0);
    example("#dialect cbm\r#target c128\r10 if 1 then 20\r20 end",1);
    size=0;
    for (i=0;i<256;++i)
        size+=sprintf((char*)source+size,"l%u:\rgoto l%u\r",i+1,i+1);
    check(1,"256 labels and jumps");
    size+=sprintf((char*)source+size,"goto l1\r");
    check(0,"257 jumps");
    example("while 1\rif 1 then\rbegin\rexit\rbend\rwend",1);
    example("do:if 1 then exit:loop",1);
    example("window 1,1,20,10,1,1:reverse on:blink off:underline on",1);
    example("run b:\"my file.prg\"",1);
    example("run",0);
    example("run 10",0);
    example("run label",0);
    example("wait 1",0);
    example("stop",0);
    example("dim a as integer",0);
    example("dim a:print a%",0);
    example("dim a:print a(1)",0);
    example("print a",0);
    example("dim a:clear a:print a",1);
    example("label: print 1",0);
    example("a:\rA:\rend",0);
    example("print 1\rgoto nowhere",0);
    if (basic_error_offset!=8) ++failures;
    example("exit",0);
    example("if 1 then exit",0);
    example("do:break:loop",0);
    example("do:if 1 then break:loop",0);
    example("dim i%:for i%=1 to 5:exit:next i%",1);
    example("do:do:exit:loop:exit:loop",1);
    /* Each EXIT jumps past its own LOOP, not past both loops. */
    if (program[BASIC_HEADER_SIZE]!=BC_JUMP ||
        program[BASIC_HEADER_SIZE+1]!=BASIC_HEADER_SIZE+6 ||
        program[BASIC_HEADER_SIZE+2]!=0 ||
        program[BASIC_HEADER_SIZE+6]!=BC_JUMP ||
        program[BASIC_HEADER_SIZE+7]!=BASIC_HEADER_SIZE+12 ||
        program[BASIC_HEADER_SIZE+8]!=0) ++failures;
    example("if 1 then\rbegin\rend",0);
    strcpy((char*)source,"dim a(");
    for(i=1;i<255;++i) strcat((char*)source,"0,");
    strcat((char*)source,"0)");
    size=strlen((char*)source);
    check(1,"255 dimensions");
    strcpy((char*)source+size-1,",0)");
    size+=2;
    check(0,"256 dimensions");
    example("print \"[up*19700]\"",1);
    example("print \"[up*19701]\"",0);
    size=28160;
    check(1,"full source");
    printf("Compiler regression failures: %u\n",failures);
    return failures!=0;
}
