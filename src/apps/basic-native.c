/* Standalone cc65 PRG. BASCOMP appends the size and p-code immediately
 * after the load image. The linker excludes this space from zerobss. */
#include <cbm.h>
#include <conio.h>
#include "basic-code.h"
#pragma bss-name(push,"PAYLOAD")
static unsigned char payload[BASIC_ARENA+2];
#pragma bss-name(pop)
int main(void)
{
    unsigned size=payload[0] | ((unsigned)payload[1]<<8);
#ifdef __C128__
    unsigned old=videomode(VIDEOMODE_40COL);
#endif
    cbm_k_bsout(147);
    if (size<=BASIC_CODE_LIMIT) basic_vm_run(payload+2,size);
#ifdef __C128__
    videomode(old);
#endif
    return 0;
}
