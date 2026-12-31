/* cl65 -t sim6502 -O -I src/apps -o build/test-fast.bin tools/test-basic-fast.c src/apps/basic-compile.c src/apps/basic-fast.s
 * sim65 build/test-fast.bin */
#include <stdio.h>
#define BASIC_TEST
#define BASIC_NATIVE
#define _CONIO_H
#define _CBM_H
#include <time.h>
static unsigned char mock_key;
#define cbm_k_getin() mock_key
clock_t clock(void) { return 0; }
#define cbm_k_bsout(x) ((void)(x))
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

#define LEG "#dialect basic7\r#target c128\r"
int main(void)
{
    unsigned char errors=0;
    unsigned k=0;
    long n;
    do {
        if (!exact(single_int((int)k),&n) || n!=(int)k) {
            printf("conversion %u\n",k);
            return 1;
        }
    } while (++k);
    errors+=check(LEG "a=0:for i=1 to 1000:a=a+1:next i");
    errors+=check(LEG "a=0:for i=1 to 1000:a=a+i:next i");
    errors+=check(LEG "a=0:b=0:for i=100 to -5 step -3:a=a+2:b=b-a:next i");
    errors+=check(LEG "a=1.5:for i=1 to 5:a=a+1:next i");
    errors+=check(LEG "a=0:for i=1 to 10 step 0.5:a=a+i:next i");
    errors+=check(LEG "a=0:for i=1 to 33:a=a+1:a=a+a:next i");
    errors+=check(LEG "a=0:for i=1 to 7:for j=1 to 11:a=a+i:next j:next i");
    errors+=check(LEG "a=0:for i=1 to 10:i=i+1:a=a+i:next i");
    errors+=check(LEG "for i=2 to 100:next i");
    errors+=check(LEG "a=0:for i=1 to 100:a=a-2:next i");
    errors+=check("dim i%:dim a%:a%=32760:for i%=1 to 20:a%=a%+2:next i%");
    errors+=check("dim i%:dim a%:a%=0:for i%=32762 to 32767:a%=a%+1:next i%");
    errors+=check("dim a:dim i:for i=1 to 100:a=a+i:next i");
    errors+=check(LEG "a=2:for i=1 to 10:a=a*2:next i");
    errors+=check(LEG "a=0:for i=100 to 1:a=a+1:next i");
    printf("fast loop failures %u\n",errors);
    return errors;
}
