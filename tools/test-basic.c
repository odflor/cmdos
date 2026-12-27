/* From the repository root:
 * cl65 -t sim6502 -O -I src/apps -o build/test-basic.bin tools/test-basic.c src/apps/basic-compile.c
 * sim65 build/test-basic.bin examples/basic/circuit.bas examples/basic/sky-arc.bas
 */
#include <stdio.h>
#include <string.h>
#include "basic-code.h"

static unsigned char program[BASIC_CODE_LIMIT], source[28161];
static unsigned int size, failures;

static unsigned int read_byte(unsigned int i)
{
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
    example("10 gosub hi:end\rhi:\rreturn",1);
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
    memset(source,'x',28160);
    memcpy(source,"rem ",4);
    memcpy(source+28160-4,"\rend",4);
    size=28160;
    check(1,"full source");
    printf("Compiler regression failures: %u\n",failures);
    return failures!=0;
}
