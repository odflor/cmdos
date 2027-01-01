/* Run tools/test-basic.ps1 to compile and execute this suite. */
#include <stdio.h>
#define BASIC_TEST
#define BASIC_NATIVE
#define _CONIO_H
#define _CBM_H
#include <time.h>
static unsigned char mock_key;
#define cbm_k_getin() mock_key
clock_t clock(void) { return 0; }
static unsigned char output[256];
static unsigned emitted;
static void capture(unsigned char c)
{
    if (emitted<256) output[emitted]=c;
    ++emitted;
}
#define cbm_k_bsout(x) capture(x)
#define gotoxy(x,y) ((void)0)
static unsigned char reference_vm;
#include "basic-vm.c"

static unsigned char program[BASIC_ARENA], expected[100];
static const char *source;
static unsigned length;
static unsigned read_source(unsigned i) { return i<length ? (unsigned char)source[i] : 256; }

static unsigned char check(const char *s)
{
    unsigned count;
    source=s;
    length=strlen(s);
    code=program;
    size=basic_compile(read_source,program,0);
    pool=program+size;
    if (!size) { printf("compile %s\n",basic_error); return 1; }
    for (reference_vm=1;;reference_vm=0) {
        emitted=0;
        fault=cancelled=sp=rp=0;
        reset_vars();
        if (!execute() || fault || available>sizeof(expected)) {
            printf("runtime %u %s\n",fault,s); return 1;
        }
        if (!reference_vm) break;
        count=available;
        memcpy(expected,pool,count);
    }
    if (count!=available || memcmp(expected,pool,count)) {
        printf("mismatch %s\n",s); return 1;
    }
    return 0;
}

static unsigned char rejects(const char *s)
{
    source=s;
    length=strlen(s);
    size=basic_compile(read_source,program,0);
    if (!size) return 1;
    pool=program+size;
    fault=cancelled=sp=rp=0;
    reset_vars();
    execute();
    return !fault;
}

#define CBM "#dialect cbm\r#target c128\r10 "
/* Run once or twice so the difference excludes startup and compilation. */
static int benchmark(char mode, char runs, char test)
{
    const char* answer;
    if (test=='1') {
        source="dim i%,a%:for i%=1 to 1000:a%=a%+1:next i%:print a%;";
        answer="1000";
    } else if (test=='2') {
        source=CBM "a=0:for i=1 to 1000:a=a+i:next i:print a;";
        answer="500500";
    } else {
        source="dim i%,a%:for i%=1 to 1000:a%=a%+len(str$(i%)):next i%:print a%;";
        answer="3893";
    }
    length=strlen(source);
    code=program;
    size=basic_compile(read_source,program,0);
    if (!size) return 1;
    reference_vm=mode=='r';
    while (runs-->'0') {
        emitted=fault=cancelled=sp=rp=0;
        reset_vars();
        if (!execute() || fault || emitted!=strlen(answer) ||
            memcmp(output,answer,emitted)) return 1;
    }
    return 0;
}

int main(int argc, char** argv)
{
    unsigned char errors=0;
    unsigned k=0;
    long n;
    if (argc==4) return benchmark(argv[1][0],argv[2][0],argv[3][0]);
    errors+=check("#dialect cbm\r#target c128\r10 for i=0 to 255:print chr$(asc(chr$(i)));:next i");
    if (emitted!=256) ++errors;
    for (k=0;k<256;++k) if (output[k]!=k) { ++errors; break; }
    errors+=check("dim a$(2):a$(1)=chr$(0):a$(2)=chr$(255):print len(a$(1));asc(a$(2));len(\"\");len(\"[petscii:0]ab\");");
    if (emitted!=6 || memcmp(output,"125503",6)) ++errors;
    errors+=check(CBM "print chr$(65)=chr$(66);chr$(65)=chr$(65);");
    if (emitted!=2 || memcmp(output,"01",2)) ++errors;
    errors+=rejects("print asc(\"\")");
    errors+=rejects("print len(7)");
    errors+=rejects("print asc(7)");
    errors+=rejects("print chr$(-1)");
    errors+=rejects("print chr$(256)");
    errors+=rejects("print chr$(\"a\")");
    errors+=check("dim a$,b$,c$(2):a$=left$(\"abcd\",3):b$=a$:c$(1)=mid$(a$,2):a$=right$(\"abcdef\",2):print b$;c$(1);a$;");
    if (emitted!=7 || memcmp(output,"abcbcef",7)) ++errors;
    errors+=check("print mid$(\"abcdef\",2,3);right$(left$(\"abc\",2),8);len(mid$(\"abc\",4));len(left$(\"abc\",0));");
    if (emitted!=7 || memcmp(output,"bcdab00",7)) ++errors;
    errors+=check(CBM "print str$(12);str$(-7);str$(0);val(\"-12.5kg\");val(\"1.2e2\");val(\"x\");");
    if (emitted!=16 || memcmp(output," 12-7 0-12.51200",16)) ++errors;
    errors+=check("#dialect cbm\r#target c128\r10 print asc(mid$(\"a[petscii:0]c\",2,1));val(str$(42));");
    if (emitted!=3 || memcmp(output,"042",3)) ++errors;
    errors+=check("dim i%,a$:for i%=1 to 300:a$=str$(i%):next i%:print a$;");
    if (emitted!=4 || memcmp(output," 300",4)) ++errors;
    errors+=check("print left$(\"abcd\",2)=right$(\"cdab\",2);mid$(\"abcd\",1,2)=left$(\"xy\",2);");
    if (emitted!=2 || memcmp(output,"10",2)) ++errors;
    errors+=check("dim i%,a$:for i%=1 to 255:a$=left$(\"[red*255]\",i%):next i%:print len(a$);");
    if (emitted!=3 || memcmp(output,"255",3)) ++errors;
    errors+=check("print val(\"-1.25E-1\");val(\"12x\");len(mid$(\"abc\",2,0));");
    if (emitted!=9 || memcmp(output,"-0.125120",9)) ++errors;
    errors+=rejects("print mid$(\"abc\",0)");
    errors+=rejects("print right$(\"a\",-1)");
    errors+=rejects("print left$(\"a\",256)");
    errors+=rejects("print str$(\"abc\")");
    errors+=rejects("print val(123)");
    k=0;
    do {
        if (!exact(single_int((int)k),&n) || n!=(int)k) {
            printf("conversion %u\n",k);
            return 1;
        }
    } while (++k);
    errors+=check(CBM "a=0:for i=1 to 1000:a=a+1:next i");
    errors+=check(CBM "a=0:for i=1 to 1000:a=a+i:next i");
    errors+=check(CBM "a=0:b=0:for i=100 to -5 step -3:a=a+2:b=b-a:next i");
    errors+=check(CBM "a=1.5:for i=1 to 5:a=a+1:next i");
    errors+=check(CBM "a=0:for i=1 to 10 step 0.5:a=a+i:next i");
    errors+=check(CBM "a=0:for i=1 to 33:a=a+1:a=a+a:next i");
    errors+=check(CBM "a=0:for i=1 to 7:for j=1 to 11:a=a+i:next j:next i");
    errors+=check(CBM "a=0:for i=1 to 10:i=i+1:a=a+i:next i");
    errors+=check(CBM "for i=2 to 100:next i");
    errors+=check(CBM "a=0:for i=1 to 100:a=a-2:next i");
    errors+=check("dim i%:dim a%:a%=32760:for i%=1 to 20:a%=a%+2:next i%");
    errors+=check("dim i%:dim a%:a%=0:for i%=32762 to 32767:a%=a%+1:next i%");
    errors+=check("dim a:dim i:for i=1 to 100:a=a+i:next i");
    errors+=check(CBM "a=2:for i=1 to 10:a=a*2:next i");
    errors+=check(CBM "a=0:for i=100 to 1:a=a+1:next i");
    printf("fast loop failures %u\n",errors);
    return errors;
}
