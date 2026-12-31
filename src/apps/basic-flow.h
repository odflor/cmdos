#ifndef CMDOS_BASIC_FLOW_H
#define CMDOS_BASIC_FLOW_H

#include "../kernel/cmdosk-abi.h"
#include <string.h>

/* Private arguments for the EDIT -> BASCOMP -> BASRUN -> EDIT handoff.
 * All fields before the SEQ name are nonzero so KRNL_ARGS can copy them.
 * An offset below 28 KiB fits in two base-128 digits (high digit <= 220 before encoding). */
#define FLOW_IMPORT 240
#define FLOW_COMPILE 2
#define FLOW_RUN 5
#define FLOW_TAG 31
typedef struct {
    unsigned char tag, action, drive, low, high;
    char name[KRNL_FILENAME_MAX+1];
} BasicFlow;

#define FLOW_IN ((BasicFlow*)KRNL_REQUEST.data)
#define FLOW_OUT ((BasicFlow*)(KRNL_REQUEST.data + KRNL_SHELL_ARGUMENT_OFFSET))
#define FLOW_POSITION(f,n) do { (f)->low = ((n) & 127) + 1; (f)->high = ((n) >> 7) + 1; } while (0)
#define FLOW_OFFSET(f) ((((unsigned int)(f)->high - 1) << 7) + (f)->low - 1)

static void basic_next(const char* tool)
{
    strcpy((char*)KRNL_REQUEST.data, tool);
    KRNL_REQUEST.style = KRNL_RUN_SYSTEM;
    KRNL_REQUEST.y = SYSTEM_DEVICE;
    KRNL_REQUEST.operation = KRNL_CHAIN;
    ((void (*)(void))0x0e00)();
}
#endif
